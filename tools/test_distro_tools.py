#!/usr/bin/env python3
"""Unit tests for tools/install_deps.py and tools/install_desktop.py."""

from __future__ import annotations

import platform
import tempfile
import unittest
from pathlib import Path

import bootstrap_deps
import install_deps
import install_desktop
import merge_xml
import update_desktop_cache


class TestInstallDeps(unittest.TestCase):
    def test_detect_distro_all_targets(self) -> None:
        cases = {
            "ID=debian\nVERSION_ID=\"13\"\n": "debian",
            "ID=devuan\nID_LIKE=debian\n": "devuan",
            "ID=ubuntu\nID_LIKE=debian\n": "debian",
            "ID=fedora\nVERSION_ID=42\n": "fedora",
            "ID=rocky\nID_LIKE=\"rhel centos fedora\"\n": "fedora",
            "ID=arch\n": "arch",
            "ID=artix\nID_LIKE=arch\n": "arch",
            "ID=\"void\"\n": "void",
            "ID=alpine\nVERSION_ID=3.25.1\n": "alpine",
            "ID=mysteryos\n": None,
        }
        with tempfile.TemporaryDirectory() as tmp:
            for content, expected in cases.items():
                os_release = Path(tmp) / "os-release"
                os_release.write_text(content, encoding="utf-8")
                self.assertEqual(install_deps.detect_distro(os_release), expected, content)

    def test_load_packages_all_manifests_nonempty_and_unique(self) -> None:
        for distro in install_deps.DISTRO_MANIFESTS:
            pkgs = install_deps.load_packages(distro)
            self.assertGreater(len(pkgs), 50, distro)
            self.assertEqual(len(pkgs), len(set(pkgs)), f"Duplicate package in {distro}")
            for pkg in pkgs:
                self.assertFalse(pkg.startswith("#"))
                self.assertNotIn(" ", pkg)

    def test_arch_non_systemd_drops_systemd_libs(self) -> None:
        default_pkgs = install_deps.load_packages("arch", non_systemd=False)
        artix_pkgs = install_deps.load_packages("arch", non_systemd=True)
        self.assertIn("systemd-libs", default_pkgs)
        self.assertNotIn("systemd-libs", artix_pkgs)

    def test_void_musl_drops_glibc_locales(self) -> None:
        glibc_pkgs = install_deps.load_packages("void", musl=False)
        musl_pkgs = install_deps.load_packages("void", musl=True)
        self.assertIn("glibc-locales", glibc_pkgs)
        self.assertNotIn("glibc-locales", musl_pkgs)

    def test_build_install_commands(self) -> None:
        cmds = install_deps.build_install_commands("devuan", ["clang", "meson"], assume_yes=True, use_sudo=False)
        self.assertEqual(cmds[0], ["apt-get", "update"])
        self.assertEqual(cmds[1], ["apt-get", "install", "--no-install-recommends", "-y", "clang", "meson"])

        cmds = install_deps.build_install_commands("fedora", ["clang"], assume_yes=True, use_sudo=False)
        self.assertEqual(cmds, [["dnf", "install", "-y", "clang"]])

        cmds = install_deps.build_install_commands("void", ["clang"], assume_yes=True, use_sudo=False)
        self.assertEqual(cmds, [["xbps-install", "-S", "-y", "clang"]])

        cmds = install_deps.build_install_commands("alpine", ["clang"], assume_yes=False, use_sudo=False)
        self.assertEqual(cmds, [["apk", "add", "clang"]])


class TestInstallDesktop(unittest.TestCase):
    def test_detect_init_system(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.assertEqual(install_desktop.detect_init_system(root), "none")

            (root / "etc/init.d").mkdir(parents=True)
            self.assertEqual(install_desktop.detect_init_system(root), "sysvinit")

            (root / "etc/runit").mkdir(parents=True)
            self.assertEqual(install_desktop.detect_init_system(root), "runit")

            (root / "run/openrc").mkdir(parents=True)
            self.assertEqual(install_desktop.detect_init_system(root), "openrc")

            (root / "run/systemd/system").mkdir(parents=True)
            self.assertEqual(install_desktop.detect_init_system(root), "systemd")

    def test_configure_dynamic_linker_glibc_and_musl(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            install_desktop.configure_dynamic_linker(
                Path("/opt/gnome-2.10"),
                Path("/opt/gnome-2.10/lib"),
                musl=False,
                dry_run=False,
                root=root,
            )
            conf = root / "etc/ld.so.conf.d/gnome-2.10.conf"
            self.assertEqual(conf.read_text(encoding="utf-8"), "/opt/gnome-2.10/lib\n")

            install_desktop.configure_dynamic_linker(
                Path("/opt/gnome-2.10"),
                Path("/opt/gnome-2.10/lib"),
                musl=True,
                dry_run=False,
                root=root,
            )
            musl_path = root / "etc" / f"ld-musl-{platform.machine()}.path"
            lines = musl_path.read_text(encoding="utf-8").splitlines()
            self.assertEqual(lines[0], "/opt/gnome-2.10/lib")
            self.assertIn("/usr/lib", lines)

    def test_install_gdm_service_runit_void_and_devuan(self) -> None:
        for service_dir_name in ("var/service", "etc/service"):
            with tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                prefix = root / "opt/gnome-2.10"
                sysconfdir = prefix / "etc"
                (sysconfdir / "pam.d").mkdir(parents=True)
                (sysconfdir / "pam.d/gdm").write_text("#%PAM-1.0\n", encoding="utf-8")
                (sysconfdir / "pam.d/gdm-autologin").write_text("#%PAM-1.0\n", encoding="utf-8")
                (sysconfdir / "sv/gdm").mkdir(parents=True)
                (sysconfdir / "sv/gdm/run").write_text("#!/bin/sh\n", encoding="utf-8")
                (sysconfdir / "sv/gdm/finish").write_text("#!/bin/sh\n", encoding="utf-8")
                (root / service_dir_name).mkdir(parents=True)

                install_desktop.install_gdm_service("runit", prefix, sysconfdir, dry_run=False, root=root)

                self.assertTrue((root / "etc/pam.d/gdm").is_file())
                self.assertTrue((root / "etc/sv/gdm/run").is_file())
                link = root / service_dir_name / "gdm"
                self.assertTrue(link.is_symlink())
                self.assertEqual(link.resolve(), (root / "etc/sv/gdm").resolve())

    def test_install_gdm_service_sysvinit_and_openrc(self) -> None:
        for init_name in ("sysvinit", "openrc"):
            with tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                prefix = root / "opt/gnome-2.10"
                sysconfdir = prefix / "etc"
                (sysconfdir / "init.d").mkdir(parents=True)
                (sysconfdir / "init.d/gdm").write_text("#!/bin/sh\n", encoding="utf-8")

                install_desktop.install_gdm_service(init_name, prefix, sysconfdir, dry_run=False, root=root)
                self.assertTrue((root / "etc/init.d/gdm").is_file())


class TestBootstrapDeps(unittest.TestCase):
    def test_manifests_exist_and_valid(self) -> None:
        for dep in bootstrap_deps.FALLBACK_DEPS:
            manifest = bootstrap_deps.FALLBACK_MANIFEST_DIR / dep.manifest
            self.assertTrue(manifest.is_file(), f"Missing manifest {manifest}")
            lines = [
                ln.strip()
                for ln in manifest.read_text(encoding="utf-8").splitlines()
                if ln.strip() and not ln.strip().startswith("#")
            ]
            self.assertEqual(len(lines), 1, manifest)
            sha256, folder, url = lines[0].split()
            self.assertEqual(len(sha256), 64)
            self.assertEqual(folder, "deps")
            self.assertTrue(url.startswith("https://download.gnome.org/sources/"))

    def test_select_deps_skips_vte_when_terminal_disabled(self) -> None:
        all_names = [d.name for d in bootstrap_deps.select_deps(components=["all"])]
        self.assertEqual(all_names, ["libIDL", "libart_lgpl", "gtk2", "libgnomecanvas", "vte"])
        no_term = [d.name for d in bootstrap_deps.select_deps(components=["ORBit2", "gnome-panel"])]
        self.assertNotIn("vte", no_term)
        self.assertIn("libgnomecanvas", no_term)

    def test_pkg_config_env_prepends_prefix(self) -> None:
        env = bootstrap_deps.build_pkg_config_env("/opt/gnome-2.10", {"PKG_CONFIG_PATH": "/usr/lib/pkgconfig"})
        parts = env["PKG_CONFIG_PATH"].split(":")
        self.assertEqual(parts[0], "/opt/gnome-2.10/lib/pkgconfig")
        self.assertEqual(parts[1], "/opt/gnome-2.10/lib64/pkgconfig")
        self.assertEqual(parts[-1], "/usr/lib/pkgconfig")


class TestUpdateDesktopCache(unittest.TestCase):
    def test_fallback_generates_mimeinfo_cache(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            apps = Path(tmp) / "applications"
            apps.mkdir()
            (apps / "gedit.desktop").write_text(
                "[Desktop Entry]\nName=Text Editor\nExec=gedit %U\nMimeType=text/plain;\n",
                encoding="utf-8",
            )
            (apps / "eog.desktop").write_text(
                "[Desktop Entry]\nName=Image Viewer\nExec=eog %U\nMimeType=image/png;image/jpeg;\n",
                encoding="utf-8",
            )
            (apps / "hidden.desktop").write_text(
                "[Desktop Entry]\nName=Hidden\nHidden=true\nMimeType=text/plain;\n",
                encoding="utf-8",
            )
            cache = update_desktop_cache.write_mimeinfo_cache(apps)
            text = cache.read_text(encoding="utf-8")
            self.assertIn("[MIME Cache]\n", text)
            self.assertIn("text/plain=gedit.desktop;\n", text)
            self.assertIn("image/png=eog.desktop;\n", text)
            self.assertIn("image/jpeg=eog.desktop;\n", text)
            self.assertNotIn("hidden.desktop", text)


class TestMergeXml(unittest.TestCase):
    def test_merges_bonobo_server_underscore_value(self) -> None:
        import xml.etree.ElementTree as ET

        class FakeCatalog:
            def gettext(self, msg: str) -> str | None:
                return {"Network Monitor": "Moniteur reseau"}.get(msg)

        root = ET.fromstring(
            '<oaf_info><oaf_server iid="OAFIID:Test">'
            '<oaf_attribute name="name" type="string" _value="Network Monitor"/>'
            "</oaf_server></oaf_info>"
        )
        merge_xml.merge(root, {"fr": FakeCatalog()})
        attrs = [(el.get("name"), el.get("value"), "_value" in el.attrib) for el in root.findall(".//oaf_attribute")]
        self.assertEqual(
            attrs,
            [
                ("name", "Network Monitor", False),
                ("name-fr", "Moniteur reseau", False),
            ],
        )


if __name__ == "__main__":
    unittest.main()
