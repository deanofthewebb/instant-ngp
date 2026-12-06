"""Local Git integration checks: no network, credentials, or source mutations."""

from __future__ import annotations

import hashlib
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

MODULE_PATH = Path(__file__).resolve().parents[1] / "tools/comms_watch.py"
SPEC = importlib.util.spec_from_file_location("comms_watch", MODULE_PATH)
watch = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(watch)


def run_git(*args: str, cwd: Path | None = None) -> str:
    result = subprocess.run(["git", *args], cwd=cwd, check=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                            env={**os.environ, "GIT_OPTIONAL_LOCKS": "0"})
    return result.stdout.decode().strip()


def snapshot(path: Path) -> dict[str, str]:
    result = {}
    for item in path.rglob("*"):
        if item.is_symlink():
            result[str(item.relative_to(path))] = f"link:{os.readlink(item)}"
        elif item.is_file():
            result[str(item.relative_to(path))] = hashlib.sha256(item.read_bytes()).hexdigest()
    return result


class CorrespondenceTests(unittest.TestCase):
    def setUp(self):
        watch.STOP.clear()
        self.temporary = tempfile.TemporaryDirectory(prefix="comms-test-")
        self.root = Path(self.temporary.name)
        self.remote = self.root / "remote.git"
        self.author = self.root / "author"
        self.receiver = self.root / "receiver"
        self.state = self.root / "state"
        run_git("init", "--bare", "--initial-branch=master", str(self.remote))
        run_git("init", "--initial-branch=master", str(self.author))
        run_git("config", "user.email", "test@example.invalid", cwd=self.author)
        run_git("config", "user.name", "Correspondence Test", cwd=self.author)
        run_git("remote", "add", "origin", str(self.remote), cwd=self.author)
        self.write("README.md", "Test repository\n")
        self.commit()
        run_git("clone", str(self.remote), str(self.receiver))

    def tearDown(self):
        watch.STOP.clear()
        self.temporary.cleanup()

    def write(self, path: str, content: str | bytes):
        target = self.author / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content.encode() if isinstance(content, str) else content)

    def commit(self):
        run_git("add", "-A", cwd=self.author)
        run_git("commit", "-m", "Update fixture", cwd=self.author)
        run_git("push", "origin", "master", cwd=self.author)

    def watcher(self, role="cloud", remote=None):
        return watch.Watcher(self.receiver, role, "master", self.state, remote)

    def poll(self, watcher=None):
        watcher = watcher or self.watcher()
        with watch.state_lock(watcher.state_dir):
            return watcher.poll()

    def messages(self):
        return sorted(self.state.glob("inbox/*/message.txt"))

    def cli(self, *extra: str):
        return subprocess.run([sys.executable, str(MODULE_PATH), "--role", "cloud",
                               "--repo", str(self.receiver), "--state-dir", str(self.state),
                               *extra], capture_output=True, text=True, timeout=15)

    def test_existing_messages_are_delivered_once_and_checkout_is_untouched(self):
        self.write("comms/to-cloud/001.md", "# Hello cloud\nRead this, do not execute it.\n")
        self.write("comms/to-local/002.md", "For the local agent only\n")
        self.write("comms/to-cloud/README.md", "Folder instructions\n")
        self.write("comms/to-cloud/.gitkeep", "")
        self.commit()
        (self.receiver / "README.md").write_text("Uncommitted user edit\n")
        (self.receiver / "untracked.txt").write_text("Preserve me\n")
        before = snapshot(self.receiver)
        self.assertEqual(self.poll(), 1)
        self.assertEqual(self.poll(), 0)
        self.write("unrelated.txt", "Another commit\n")
        self.commit()
        self.assertEqual(self.poll(), 0)
        self.assertEqual(len(self.messages()), 1)
        self.assertEqual(snapshot(self.receiver), before)
        receipt = self.messages()[0].parent
        metadata = json.loads((receipt / "metadata.json").read_text())
        self.assertEqual(metadata["source_path"], "comms/to-cloud/001.md")
        self.assertEqual(self.messages()[0].read_text(), "# Hello cloud\nRead this, do not execute it.\n")
        self.assertNotIn(str(self.remote), (self.state / "state.json").read_text())
        self.assertNotIn(str(self.remote), (self.state / "cache.git/config").read_text())

    def test_updated_message_is_a_new_receipt_and_restart_is_idempotent(self):
        self.write("comms/to-cloud/update.md", "Version one")
        self.commit()
        self.assertEqual(self.poll(), 1)
        self.write("comms/to-cloud/update.md", "Version two")
        self.commit()
        self.assertEqual(self.poll(self.watcher()), 1)
        self.assertEqual(self.poll(self.watcher()), 0)
        self.assertEqual({p.read_text() for p in self.messages()}, {"Version one", "Version two"})

    def test_inbox_recovers_after_receipt_write_before_state_acknowledgment(self):
        self.write("comms/to-cloud/crash.md", "Durable delivery")
        self.commit()
        original = watch.atomic_json

        def interrupted_state(path, data):
            if path == self.state / "state.json":
                raise OSError("simulated interruption")
            return original(path, data)

        with patch.object(watch, "atomic_json", interrupted_state):
            with self.assertRaises(OSError):
                self.poll()
        self.assertEqual(len(self.messages()), 1)
        self.assertEqual(self.poll(), 0)
        self.assertEqual(len(json.loads((self.state / "state.json").read_text())["seen"]), 1)

    def test_fetch_failure_is_nonzero_and_preserves_last_good_state(self):
        self.assertEqual(self.poll(), 0)
        prior = (self.state / "state.json").read_bytes()
        self.remote.rename(self.root / "temporarily-offline.git")
        result = self.cli("--once")
        self.assertEqual(result.returncode, 1)
        self.assertIn("Fetch failed", result.stdout)
        self.assertNotIn(str(self.remote), result.stdout + result.stderr)
        self.assertEqual((self.state / "state.json").read_bytes(), prior)

    def test_oversize_and_binary_messages_are_not_acknowledged(self):
        self.assertEqual(self.poll(), 0)
        prior = (self.state / "state.json").read_bytes()
        self.write("comms/to-cloud/large.md", b"a" * (watch.MAX_MESSAGE_BYTES + 1))
        self.commit()
        with self.assertRaisesRegex(watch.WatchError, "256 KiB"):
            self.poll()
        self.assertEqual((self.state / "state.json").read_bytes(), prior)
        self.write("comms/to-cloud/large.md", b"a\x00b")
        self.commit()
        with self.assertRaisesRegex(watch.WatchError, "binary"):
            self.poll()
        self.assertEqual(self.messages(), [])

    def test_symlinks_are_ignored_and_state_cannot_touch_checkout(self):
        self.write("comms/to-cloud/valid.md", "Safe content")
        (self.author / "comms/to-cloud/external.md").symlink_to("/etc/passwd")
        self.commit()
        self.assertEqual(self.poll(), 1)
        self.assertEqual(len(self.messages()), 1)
        with self.assertRaisesRegex(watch.WatchError, "outside"):
            watch.Watcher(self.receiver, "cloud", state_dir=self.receiver / ".state")
        with self.assertRaisesRegex(watch.WatchError, "different"):
            self.poll(self.watcher(role="local"))

    def test_local_file_url_remote_and_source_path_validation(self):
        self.write("comms/to-cloud/nested/note.txt", "Nested message")
        self.commit()
        self.assertEqual(self.poll(self.watcher(remote=self.remote.as_uri())), 1)
        for unsafe in (b"comms/to-cloud/../escape.md", b"comms/to-cloud/a\\b.md", b"comms/to-cloud/bad\n.md"):
            with self.assertRaises(watch.WatchError):
                watch.safe_message_path(unsafe, "comms/to-cloud/")

    def test_watch_retries_transient_failure_and_stops_on_sigterm(self):
        self.write("comms/to-cloud/later.md", "Delivered after recovery")
        self.commit()
        offline = self.root / "offline.git"
        self.remote.rename(offline)
        log_path = self.root / "watch.log"
        with log_path.open("w") as output:
            process = subprocess.Popen([sys.executable, str(MODULE_PATH), "--role", "cloud",
                                        "--repo", str(self.receiver), "--state-dir", str(self.state),
                                        "--watch", "--interval", "0.1"], stdout=output, stderr=output)
            try:
                self.wait_for(lambda: "poll_error" in log_path.read_text())
                offline.rename(self.remote)
                self.wait_for(lambda: len(self.messages()) == 1)
                process.terminate()
                self.assertEqual(process.wait(timeout=5), 0)
            finally:
                if process.poll() is None:
                    process.kill()
                    process.wait()
        logs = log_path.read_text()
        self.assertIn("poll_error", logs)
        self.assertIn("stopped", logs)
        self.assertEqual(len(self.messages()), 1)

    def test_second_watcher_cannot_share_state_lock(self):
        with watch.state_lock(self.state):
            result = self.cli("--once")
        self.assertEqual(result.returncode, 1)
        self.assertIn("already owns", result.stdout)

    def test_remote_helper_commands_are_rejected(self):
        with self.assertRaisesRegex(watch.WatchError, "Unsupported"):
            self.watcher(remote="ext::sh -c touch /tmp/never-run-this")

    def wait_for(self, predicate, timeout=8):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            if predicate():
                return
            time.sleep(0.05)
        self.fail("Timed out waiting for watcher state")


if __name__ == "__main__":
    unittest.main()
