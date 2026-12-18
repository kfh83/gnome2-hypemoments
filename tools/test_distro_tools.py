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
import uninstall_desktop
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

    def test_optional_packages_are_listed_without_their_mark(self) -> None:
        optional = install_deps.optional_packages("debian")
        self.assertIn("libidl-dev", optional)
        self.assertNotIn("clang", optional)
        self.assertIn("libidl-dev", install_deps.load_packages("debian"))

    def test_only_apt_manifests_mark_optional_packages(self) -> None:
        for distro in install_deps.DISTRO_MANIFESTS:
            if distro not in ("debian", "devuan"):
                self.assertEqual(install_deps.optional_packages(distro), set(), distro)

    def test_apt_policy_has_candidate(self) -> None:
        self.assertTrue(install_deps.apt_policy_has_candidate("clang:\n  Installed: (none)\n  Candidate: 1:19.0-63\n"))
        self.assertFalse(install_deps.apt_policy_has_candidate("libidl-dev:\n  Installed: (none)\n  Candidate: (none)\n"))
        self.assertFalse(install_deps.apt_policy_has_candidate(""))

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

    def test_select_deps_excludes_in_tree_vte(self) -> None:
        all_names = [d.name for d in bootstrap_deps.select_deps(components=["all"])]
        self.assertEqual(all_names, ["libIDL", "libart_lgpl", "gtk2", "libgnomecanvas"])
        self.assertNotIn("vte", all_names)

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


class TestUninstallDesktop(unittest.TestCase):
    def test_uninstall_already_installed_environment_without_build_dir(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            manifest = root / "installed-paths.txt"
            manifest.write_text(
                "\n".join(
                    [
                        "dir:etc/gconf/gconf.xml.defaults",
                        "dir:{libdir}/mozilla-1.7.13",
                        "dir:{localstatedir}/lib/scrollkeeper",
                        "abs:/etc/dbus-1/system.d/org.gnome.CPUFreqSelector.conf",
                        "bin/metacity",
                        "etc/pam.d/gdm",
                        "{libdir}/libgnome-2.so.0",
                        "share/pixmaps/gnome-logo.png",
                        "share/applications/gedit.desktop",
                        "{localstatedir}/log/scrollkeeper.log",
                    ]
                )
                + "\n",
                encoding="utf-8",
            )

            # Simulate an already-installed /usr/local environment with multiarch libdir,
            # unrelated user files in /usr/local, and our GDM systemd unit + PAM file.
            def touch(rel: str, content: str = "x") -> Path:
                p = root / rel.lstrip("/")
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_text(content, encoding="utf-8")
                return p

            touch("/usr/local/bin/metacity")
            touch("/usr/local/bin/my-custom-tool")
            touch("/usr/local/lib/x86_64-linux-gnu/libgnome-2.so.0")
            touch("/usr/local/lib/x86_64-linux-gnu/mozilla-1.7.13/libxpcom.so")
            touch("/usr/local/etc/gconf/gconf.xml.defaults/%gconf-tree.xml")
            touch("/usr/local/etc/pam.d/gdm", "auth required pam_unix.so\n")
            touch("/usr/local/share/pixmaps/gnome-logo.png")
            touch("/usr/local/share/pixmaps/custom-app.png")
            touch("/usr/local/share/applications/gedit.desktop", "[Desktop Entry]\nName=gedit\n")
            touch("/usr/local/share/applications/mimeinfo.cache", "[MIME Cache]\n")
            touch("/var/local/lib/scrollkeeper/scrollkeeper_docs")
            touch("/var/local/log/scrollkeeper.log")
            touch("/etc/dbus-1/system.d/org.gnome.CPUFreqSelector.conf")
            touch("/etc/ld.so.conf.d/gnome-2.10.conf", "/usr/local/lib/x86_64-linux-gnu\n")
            touch(
                "/etc/systemd/system/gdm.service",
                "[Service]\nExecStart=/usr/local/sbin/gdm-binary --nodaemon\n",
            )
            touch("/etc/pam.d/gdm", "auth required pam_unix.so\n")

            # Dry-run must not modify anything.
            dry = uninstall_desktop.uninstall_gnome(
                prefix=Path("/usr/local"),
                build_dir=None,
                manifest_path=manifest,
                init_system="systemd",
                dry_run=True,
                root=root,
            )
            self.assertGreater(dry["files"], 0)
            self.assertTrue((root / "usr/local/bin/metacity").exists())

            # Real uninstall against fake root.
            counts = uninstall_desktop.uninstall_gnome(
                prefix=Path("/usr/local"),
                build_dir=None,
                manifest_path=manifest,
                init_system="systemd",
                dry_run=False,
                root=root,
            )
            self.assertGreaterEqual(counts["files"], 7)
            self.assertFalse((root / "usr/local/bin/metacity").exists())
            self.assertFalse((root / "usr/local/lib/x86_64-linux-gnu/libgnome-2.so.0").exists())
            self.assertFalse((root / "usr/local/lib/x86_64-linux-gnu/mozilla-1.7.13").exists())
            self.assertFalse((root / "usr/local/etc/gconf/gconf.xml.defaults").exists())
            self.assertFalse((root / "var/local/lib/scrollkeeper").exists())
            self.assertFalse((root / "var/local/log/scrollkeeper.log").exists())
            self.assertFalse((root / "etc/dbus-1/system.d/org.gnome.CPUFreqSelector.conf").exists())
            self.assertFalse((root / "etc/ld.so.conf.d/gnome-2.10.conf").exists())
            self.assertFalse((root / "etc/systemd/system/gdm.service").exists())
            self.assertFalse((root / "etc/pam.d/gdm").exists())
            self.assertFalse((root / "usr/local/share/applications/mimeinfo.cache").exists())

            # Unrelated user files and shared FHS roots must be preserved.
            self.assertTrue((root / "usr/local/bin/my-custom-tool").exists())
            self.assertTrue((root / "usr/local/share/pixmaps/custom-app.png").exists())
            self.assertTrue((root / "usr/local/bin").is_dir())

    def test_uninstall_preserves_distro_gdm3_and_cleans_musl_and_runit(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            manifest = root / "installed-paths.txt"
            manifest.write_text("bin/gnome-session\n", encoding="utf-8")

            # Distro GDM3 service (no gdm-binary) must NOT be deleted.
            sys_gdm = root / "etc/systemd/system/gdm.service"
            sys_gdm.parent.mkdir(parents=True, exist_ok=True)
            sys_gdm.write_text("[Service]\nExecStart=/usr/sbin/gdm3\n", encoding="utf-8")
            distro_pam = root / "etc/pam.d/gdm"
            distro_pam.parent.mkdir(parents=True, exist_ok=True)
            distro_pam.write_text("# distro gdm3 pam\n", encoding="utf-8")

            # Isolated prefix /opt/gnome-2.10 + musl path + xsession symlink + runit service.
            (root / "lib").mkdir(parents=True, exist_ok=True)
            (root / "lib/ld-musl-x86_64.so.1").write_text("", encoding="utf-8")
            arch = platform.machine()
            musl_path = root / "etc" / f"ld-musl-{arch}.path"
            musl_path.write_text("/opt/gnome-2.10/lib\n/lib\n/usr/local/lib\n/usr/lib\n", encoding="utf-8")

            xsess = root / "usr/local/share/xsessions/gnome-2.10.desktop"
            xsess.parent.mkdir(parents=True, exist_ok=True)
            xsess.symlink_to("/opt/gnome-2.10/share/xsessions/gnome-2.10.desktop")

            runit_run = root / "etc/sv/gdm/run"
            runit_run.parent.mkdir(parents=True, exist_ok=True)
            runit_run.write_text("#!/bin/sh\nexec /opt/gnome-2.10/sbin/gdm-binary --nodaemon\n", encoding="utf-8")
            runit_link = root / "var/service/gdm"
            runit_link.parent.mkdir(parents=True, exist_ok=True)
            runit_link.symlink_to("/etc/sv/gdm")

            gs = root / "opt/gnome-2.10/bin/gnome-session"
            gs.parent.mkdir(parents=True, exist_ok=True)
            gs.write_text("x", encoding="utf-8")

            uninstall_desktop.uninstall_gnome(
                prefix=Path("/opt/gnome-2.10"),
                build_dir=None,
                manifest_path=manifest,
                init_system="runit",
                dry_run=False,
                root=root,
            )

            self.assertTrue(sys_gdm.exists())
            self.assertFalse((root / "etc/sv/gdm").exists())
            self.assertFalse(runit_link.is_symlink())
            self.assertFalse(xsess.is_symlink())
            self.assertEqual(
                musl_path.read_text(encoding="utf-8").splitlines(),
                ["/lib", "/usr/local/lib", "/usr/lib"],
            )
            self.assertFalse((root / "opt/gnome-2.10").exists())


if __name__ == "__main__":
    unittest.main()
