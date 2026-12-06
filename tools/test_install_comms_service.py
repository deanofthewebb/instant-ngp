"""Offline launchd installer checks. Never contacts or modifies launchd."""
from contextlib import redirect_stderr
import io
import os
from pathlib import Path
import plistlib
import sys
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import install_comms_service as service


class InstallerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.repo = self.root / 'repo with spaces & "quotes"'
        self.repo.mkdir()
        self.state = self.root / "private state"
        self.config = service.make_config(self.repo, self.state, sys.executable)

    def test_plist_round_trip_preserves_argv_without_shell(self):
        output = self.root / "test.plist"
        service.write_plist(output, service.build_plist(self.config))
        with output.open("rb") as handle:
            decoded = plistlib.load(handle)
        self.assertEqual(decoded["ProgramArguments"], [str(self.config.python), str(self.repo / "tools" / "comms_watch.py"),
                         "--role", "local", "--repo", str(self.repo), "--branch", "master",
                         "--watch", "--interval", "60", "--state-dir", str(self.state)])
        self.assertNotIn("Program", decoded)
        self.assertEqual(decoded["Umask"], 0o077)
        self.assertTrue(decoded["RunAtLoad"])
        self.assertTrue(decoded["KeepAlive"])
        self.assertEqual(output.stat().st_mode & 0o777, 0o600)
        self.assertEqual(set(decoded["EnvironmentVariables"]), {"PATH", "PYTHONUNBUFFERED"})

    def test_repeatable_managed_update_and_unique_checkout_label(self):
        output = self.root / "managed.plist"
        service.write_plist(output, service.build_plist(self.config), self.config)
        second = service.make_config(self.repo, self.state, sys.executable, branch="codex/updates", interval=120)
        service.write_plist(output, service.build_plist(second), second)
        self.assertEqual(service.existing_managed_plist(output, second)["ProgramArguments"][7], "codex/updates")
        other = service.make_config(self.root / "other", self.state, sys.executable)
        self.assertNotEqual(self.config.label, other.label)

    def test_foreign_file_is_not_overwritten_or_removed(self):
        output = self.root / "foreign.plist"
        data = plistlib.dumps({"Label": "unrelated.service"})
        output.write_bytes(data)
        with self.assertRaisesRegex(ValueError, "unrelated"):
            service.write_plist(output, service.build_plist(self.config), self.config)
        self.assertEqual(output.read_bytes(), data)

    def test_symlink_is_refused(self):
        target = self.root / "other.txt"
        target.write_text("untouched")
        output = self.root / "service.plist"
        output.symlink_to(target)
        with self.assertRaises(ValueError):
            service.write_plist(output, service.build_plist(self.config), self.config)
        self.assertEqual(target.read_text(), "untouched")
        state_link = self.root / "state-link"
        state_link.symlink_to(self.repo, target_is_directory=True)
        with self.assertRaises(ValueError):
            service.make_config(self.repo, state_link, sys.executable)

    def test_state_cannot_enter_checkout_or_contain_checkout(self):
        for path in [self.repo, self.repo / ".git" / "state", self.root]:
            with self.assertRaises(ValueError):
                service.make_config(self.repo, path, sys.executable)

    def test_state_cannot_enter_external_worktree_metadata(self):
        shared = self.root / "original" / ".git"
        metadata = shared / "worktrees" / "game"
        metadata.mkdir(parents=True)
        (metadata / "commondir").write_text("../..\n")
        (self.repo / ".git").write_text("gitdir: " + str(metadata) + "\n")
        for path in [metadata / "state", shared / "state"]:
            with self.assertRaisesRegex(ValueError, "Git metadata"):
                service.make_config(self.repo, path, sys.executable)

    def test_install_restart_uninstall_lifecycle_without_launchd(self):
        home = self.root / "home"
        home.mkdir()
        (self.repo / "tools").mkdir()
        (self.repo / "tools" / "comms_watch.py").write_text("# fixture\n")
        loaded = False
        actions = []

        def fake_launchctl(*args, **kwargs):
            nonlocal loaded
            actions.append(args[0])
            if args[0] == "bootstrap":
                loaded = True
            elif args[0] == "bootout":
                loaded = False
            if args[0] == "print" and args[1].count("/") == 2:
                return subprocess.CompletedProcess(args, 0 if loaded else 1,
                                                   "state = running\n" if loaded else "", "")
            return subprocess.CompletedProcess(args, 0, "", "")

        with patch.object(service.Path, "home", return_value=home), patch.object(service, "launchctl", side_effect=fake_launchctl), patch("builtins.print"):
            self.assertEqual(service.install(self.config), 0)
            self.assertTrue(loaded)
            plist, _, _ = service.service_paths(self.config)
            self.assertTrue(plist.exists())
            self.assertEqual(service.status(self.config), 0)
            self.assertEqual(service.install(self.config), 0)
            self.assertEqual(actions.count("bootout"), 1)
            self.assertEqual(actions.count("bootstrap"), 2)
            self.assertEqual(service.uninstall(self.config), 0)
            self.assertFalse(loaded)
            self.assertFalse(plist.exists())
            self.assertTrue(self.state.exists())
            self.assertEqual(service.uninstall(self.config), 0)

    def test_private_state_and_logs(self):
        service.ensure_private_directory(self.state)
        log = self.state / "watch.log"
        service.prepare_log(log)
        self.assertEqual(self.state.stat().st_mode & 0o777, 0o700)
        self.assertEqual(log.stat().st_mode & 0o777, 0o600)
        self.state.chmod(0o755)
        with self.assertRaisesRegex(ValueError, "0700"):
            service.ensure_private_directory(self.state)

    def test_preview_refuses_existing_file(self):
        output = self.root / "preview.plist"
        output.write_text("do not replace")
        with self.assertRaises(ValueError):
            service.write_plist(output, service.build_plist(self.config))
        self.assertEqual(output.read_text(), "do not replace")

    def test_install_on_linux_never_invokes_launchctl(self):
        with patch.object(service.sys, "platform", "linux"), patch.object(service, "launchctl") as launch, redirect_stderr(io.StringIO()):
            self.assertEqual(service.main(["install", "--repo", str(self.repo), "--state-dir", str(self.state)]), 1)
            launch.assert_not_called()

    def test_running_status_requires_exact_state(self):
        self.assertTrue(service.service_running("service = {\n\tstate = running\n\tpid = 123\n}"))
        self.assertFalse(service.service_running("state = waiting\nreason = not running"))


if __name__ == "__main__":
    unittest.main()
