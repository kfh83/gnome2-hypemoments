#!/usr/bin/env python3
"""Unit and PTY TUI tests for tools/menuconfig.py."""

import os
import pathlib
import pty
import select
import subprocess
import sys
import tempfile
import time
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import menuconfig  # noqa: E402


class MenuconfigTests(unittest.TestCase):
    def test_repo_sync(self) -> None:
        errors = menuconfig.check_repo_sync(menuconfig.REPO_ROOT)
        self.assertEqual(errors, [])

    def test_presets_resolve_and_order(self) -> None:
        order_idx = {name: i for i, name in enumerate(menuconfig.COMPONENT_ORDER)}
        for preset in menuconfig.PRESETS:
            cfg = menuconfig.BuildConfig()
            cfg.apply_preset(preset.name)
            resolved = cfg.resolved_list()
            resolved_set = set(resolved)
            self.assertGreater(len(resolved), 0, preset.name)
            # Every component's dependencies must be present and earlier in order.
            for name in resolved:
                for dep in menuconfig.COMPONENT_MAP[name].deps:
                    self.assertIn(dep, resolved_set, f"{preset.name}: {name} missing {dep}")
                    self.assertLess(order_idx[dep], order_idx[name])

        cfg_full = menuconfig.BuildConfig()
        cfg_full.apply_preset("full")
        self.assertEqual(tuple(cfg_full.resolved_list()), menuconfig.COMPONENT_ORDER)

    def test_dependency_autoselect_and_cascade_disable(self) -> None:
        cfg = menuconfig.BuildConfig()
        cfg.explicit = set()
        cfg.enable("epiphany")
        resolved = cfg.resolved_set()
        self.assertIn("mozilla", resolved)
        self.assertIn("libgnomeui", resolved)
        self.assertIn("ORBit2", resolved)
        self.assertEqual(cfg.state_symbol("epiphany"), "[*]")
        self.assertEqual(cfg.state_symbol("mozilla"), "-*-")

        # Cannot disable mozilla alone while epiphany needs it.
        ok, blocking = cfg.disable("mozilla", cascade=False)
        self.assertFalse(ok)
        self.assertEqual(blocking, ["epiphany"])

        # Cascade disable removes both epiphany and mozilla.
        ok, blocking = cfg.disable("mozilla", cascade=True)
        self.assertTrue(ok)
        self.assertNotIn("mozilla", cfg.resolved_set())
        self.assertNotIn("epiphany", cfg.resolved_set())

    def test_defaults(self) -> None:
        cfg = menuconfig.BuildConfig()
        self.assertEqual(cfg.prefix, "/usr/local")
        self.assertEqual(cfg.buildtype, "release")

    def test_config_roundtrip_and_backup(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            cfg_path = pathlib.Path(tmp) / ".config"
            cfg = menuconfig.BuildConfig()
            cfg.apply_preset("minimal")
            cfg.prefix = "/usr/local"
            cfg.build_dir = "build-min"
            cfg.buildtype = "debugoptimized"
            cfg.sanitize = "address,undefined"
            cfg.werror = False
            cfg.save(cfg_path)
            self.assertTrue(cfg_path.exists())

            # Second save creates .config.old backup.
            cfg.enable("gedit")
            cfg.save(cfg_path)
            self.assertTrue((pathlib.Path(tmp) / ".config.old").exists())

            loaded = menuconfig.BuildConfig()
            self.assertTrue(loaded.load(cfg_path))
            self.assertEqual(loaded.prefix, "/usr/local")
            self.assertEqual(loaded.build_dir, "build-min")
            self.assertEqual(loaded.buildtype, "debugoptimized")
            self.assertEqual(loaded.sanitize, "address,undefined")
            self.assertFalse(loaded.werror)
            self.assertIn("gedit", loaded.explicit)
            self.assertIn("gtksourceview", loaded.auto_selected_set())
            self.assertEqual(loaded.resolved_list(), cfg.resolved_list())

    def test_meson_command_generation(self) -> None:
        cfg = menuconfig.BuildConfig()
        cfg.apply_preset("platform")
        cfg.prefix = "/usr/local"
        cfg.sanitize = "address,undefined"
        cmd = cfg.build_meson_command(pathlib.Path("/nonexistent"))
        self.assertIn("--prefix=/usr/local", cmd)
        self.assertIn("-Db_sanitize=address,undefined", cmd)
        self.assertIn("-Db_lundef=false", cmd)
        self.assertTrue(any(arg.startswith("-Dcomponents=") and "ORBit2" in arg for arg in cmd))

        cfg.apply_preset("full")
        cfg.sanitize = "none"
        cmd_full = cfg.build_meson_command(pathlib.Path("/nonexistent"))
        self.assertIn("-Dcomponents=all", cmd_full)

    def test_curses_tui_pty_session(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            cfg_path = pathlib.Path(tmp) / ".config"
            master, slave = pty.openpty()
            env = os.environ.copy()
            env["TERM"] = "xterm-256color"
            env["LINES"] = "30"
            env["COLUMNS"] = "100"
            proc = subprocess.Popen(
                [sys.executable, str(menuconfig.REPO_ROOT / "tools" / "menuconfig.py"), "--config", str(cfg_path)],
                stdin=slave,
                stdout=slave,
                stderr=slave,
                env=env,
                close_fds=True,
            )
            os.close(slave)

            def drain(delay: float = 0.15) -> bytes:
                out = bytearray()
                deadline = time.monotonic() + delay
                while time.monotonic() < deadline:
                    r, _, _ = select.select([master], [], [], 0.05)
                    if r:
                        try:
                            chunk = os.read(master, 4096)
                            if not chunk:
                                break
                            out.extend(chunk)
                        except OSError:
                            break
                return bytes(out)

            try:
                drain(0.35)
                # Open presets (p), select minimal (Enter), open search (/), search epiphany, toggle (Space), close (Esc), help (?), close (Enter), save (s), exit (q).
                for key, wait in [
                    (b"p", 0.15),
                    (b"\n", 0.15),
                    (b"/", 0.15),
                    (b"epiphany\n", 0.2),
                    (b" ", 0.15),
                    (b"\x1b", 0.15),
                    (b"?", 0.15),
                    (b"\n", 0.15),
                    (b"s", 0.15),
                    (b"q", 0.2),
                ]:
                    os.write(master, key)
                    drain(wait)
                ret = proc.wait(timeout=5)
            finally:
                os.close(master)

            self.assertEqual(ret, 0)
            self.assertTrue(cfg_path.exists())
            loaded = menuconfig.BuildConfig()
            loaded.load(cfg_path)
            self.assertIn("epiphany", loaded.explicit)
            self.assertIn("mozilla", loaded.auto_selected_set())
            self.assertNotIn("evolution", loaded.resolved_set())


if __name__ == "__main__":
    unittest.main()
