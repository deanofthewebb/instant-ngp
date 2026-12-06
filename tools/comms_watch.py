#!/usr/bin/env python3
"""Receive committed correspondence into a durable inbox; never execute it.

The source checkout is read only. Fetches use a separate bare cache under
--state-dir. Receipt identity is the source path plus Git blob ID, so a changed
message is delivered again and an unchanged message is not.
"""

from __future__ import annotations

import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import fcntl
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
from urllib.parse import urlsplit

MAX_MESSAGE_BYTES = 256 * 1024
MAX_SCAN_BYTES = 8 * 1024 * 1024
MAX_SCAN_FILES = 1000
MAX_RECEIPTS = 10000
MAX_STATE_BYTES = 5 * 1024 * 1024
GIT_TIMEOUT = 60.0
STOP = threading.Event()


class WatchError(Exception):
    """An actionable error whose message is safe to put in a service log."""


class Stopped(Exception):
    pass


def now() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def log(event: str, **fields: object) -> None:
    # Never log remote URLs, subprocess stderr, environment values, or contents.
    print(json.dumps({"time": now(), "event": event, **fields}, ensure_ascii=True), flush=True)


def git(args: list[str], *, env: dict[str, str] | None = None,
        limit: int = MAX_SCAN_BYTES, timeout: float = GIT_TIMEOUT) -> bytes:
    """Run Git without a shell, bounded output, or credential-bearing errors."""
    child_env = os.environ.copy() if env is None else env.copy()
    child_env["GIT_TERMINAL_PROMPT"] = "0"
    child_env["GCM_INTERACTIVE"] = "Never"
    child_env["GIT_OPTIONAL_LOCKS"] = "0"
    with tempfile.TemporaryFile() as output, tempfile.TemporaryFile() as errors:
        try:
            process = subprocess.Popen(["git", *args], stdin=subprocess.DEVNULL,
                                       stdout=output, stderr=errors, env=child_env)
        except OSError:
            raise WatchError("Git could not be started; check its installation.") from None
        deadline = time.monotonic() + timeout
        try:
            while process.poll() is None:
                if STOP.is_set():
                    raise Stopped()
                if os.fstat(output.fileno()).st_size > limit or os.fstat(errors.fileno()).st_size > 1024 * 1024:
                    raise WatchError("Git output exceeds the correspondence size limit.")
                if time.monotonic() >= deadline:
                    raise WatchError("Git operation timed out; no inbox state was acknowledged.")
                STOP.wait(0.05)
            if process.returncode != 0:
                raise WatchError(f"Git operation failed (exit {process.returncode}); check remote access and the requested branch.")
            output.seek(0)
            result = output.read(limit + 1)
            if len(result) > limit:
                raise WatchError("Git output exceeds the correspondence size limit.")
            return result
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


def git_environment(remote: str, state_dir: Path) -> dict[str, str]:
    """Pass the remote through process configuration, not argv or a saved file."""
    env = os.environ.copy()
    try:
        count = int(env.get("GIT_CONFIG_COUNT", "0"))
    except ValueError:
        raise WatchError("Inherited Git configuration has an invalid count.") from None
    options = {"remote.comms-source.url": remote,
               "core.hooksPath": str(state_dir / "disabled-hooks"),
               "gc.auto": "0"}
    for key, value in options.items():
        env[f"GIT_CONFIG_KEY_{count}"] = key
        env[f"GIT_CONFIG_VALUE_{count}"] = value
        count += 1
    env["GIT_CONFIG_COUNT"] = str(count)
    return env


def atomic_json(path: Path, data: dict[str, object]) -> None:
    if path.is_symlink():
        raise WatchError("Refusing a symbolic link in the watcher state.")
    fd, temporary = tempfile.mkstemp(prefix=f".{path.name}-", dir=path.parent)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as stream:
            json.dump(data, stream, indent=2, sort_keys=True, ensure_ascii=True)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
        sync_directory(path.parent)
    finally:
        if os.path.exists(temporary):
            os.unlink(temporary)


def sync_directory(path: Path) -> None:
    descriptor = os.open(path, os.O_RDONLY)
    try:
        os.fsync(descriptor)
    finally:
        os.close(descriptor)


@contextmanager
def state_lock(state_dir: Path):
    state_dir.mkdir(parents=True, exist_ok=True, mode=0o700)
    lock_path = state_dir / "watcher.lock"
    if lock_path.is_symlink():
        raise WatchError("Refusing a symbolic link for the watcher lock.")
    with lock_path.open("a", encoding="utf-8") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise WatchError("Another watcher already owns this state directory.") from None
        try:
            yield
        finally:
            fcntl.flock(lock, fcntl.LOCK_UN)


def safe_message_path(raw: bytes, prefix: str) -> str | None:
    try:
        name = raw.decode("utf-8")
    except UnicodeDecodeError:
        raise WatchError("A correspondence filename is not valid UTF-8.") from None
    if not name.startswith(prefix):
        raise WatchError("Git returned a correspondence path outside the requested inbox.")
    relative = name[len(prefix):]
    parts = PurePosixPath(relative).parts
    if not parts or relative.startswith("/") or len(raw) > 1024:
        raise WatchError("A correspondence filename is unsafe or too long.")
    if any(part in (".", "..") or "\\" in part or len(part.encode("utf-8")) > 240 for part in parts):
        raise WatchError("A correspondence filename contains an unsafe path component.")
    if any(ord(char) < 32 or ord(char) == 127 for char in name):
        raise WatchError("A correspondence filename contains control characters.")
    if any(part.startswith(".") for part in parts) or parts[-1].lower() == "readme.md":
        return None
    return name


class Watcher:
    def __init__(self, repo: Path, role: str, branch: str = "master",
                 state_dir: Path | None = None, remote: str | None = None):
        self.role = role
        self.branch = branch
        if role not in ("cloud", "local"):
            raise WatchError("Role must be cloud or local.")
        candidate = repo.expanduser().resolve()
        self.repo = Path(git(["-C", str(candidate), "rev-parse", "--show-toplevel"], limit=8192).decode().strip()).resolve()
        git(["check-ref-format", f"refs/heads/{branch}"], limit=1024)
        if remote is None:
            remote = git(["-C", str(self.repo), "remote", "get-url", "origin"], limit=16384).decode().strip()
        if not remote or "\n" in remote or "\r" in remote or remote.startswith("-"):
            raise WatchError("The configured remote is invalid.")
        scheme = urlsplit(remote).scheme
        scp_style = re.match(r"(?:[^/@:]+@)?[^/:]+:[^:].*", remote) is not None and "://" not in remote
        if scheme and scheme not in ("http", "https", "ssh", "git", "file") and not scp_style:
            raise WatchError("Unsupported Git remote transport; use HTTPS, SSH, Git, or a local repository.")
        # Match Git's treatment of relative local remotes from the source repo.
        if not scheme and not scp_style:
            remote = str((self.repo / remote).resolve())
        self.remote = remote
        self.identity = hashlib.sha256(f"{self.repo}\0{remote}\0{branch}\0{role}".encode()).hexdigest()
        if state_dir is None:
            base = Path(os.environ.get("XDG_STATE_HOME", str(Path.home() / ".local/state")))
            state_dir = base / "lore-coast-comms" / f"{self.identity[:16]}-{role}"
        self.state_dir = state_dir.expanduser().resolve()
        common = Path(git(["-C", str(self.repo), "rev-parse", "--path-format=absolute", "--git-common-dir"], limit=8192).decode().strip()).resolve()
        if self.state_dir == self.repo or self.repo in self.state_dir.parents or self.state_dir == common or common in self.state_dir.parents:
            raise WatchError("State directory must be outside the source working tree and Git metadata.")
        self.cache = self.state_dir / "cache.git"
        self.inbox = self.state_dir / "inbox"
        self.state_path = self.state_dir / "state.json"

    def prepare(self) -> None:
        for path in (self.cache, self.inbox, self.state_path, self.state_dir / "disabled-hooks"):
            if path.is_symlink():
                raise WatchError("Refusing a symbolic link in the watcher state.")
        self.inbox.mkdir(exist_ok=True, mode=0o700)
        (self.state_dir / "disabled-hooks").mkdir(exist_ok=True, mode=0o700)
        if not self.cache.exists():
            git(["init", "--bare", "--quiet", str(self.cache)])
        if git(["--git-dir", str(self.cache), "rev-parse", "--is-bare-repository"], limit=100).strip() != b"true":
            raise WatchError("The watcher cache is not a bare Git repository.")

    def load_state(self) -> dict[str, object]:
        if not self.state_path.exists():
            return {"version": 1, "identity": self.identity, "role": self.role,
                    "branch": self.branch, "seen": []}
        try:
            if self.state_path.stat().st_size > MAX_STATE_BYTES:
                raise WatchError("Watcher state exceeds its size limit.")
            state = json.loads(self.state_path.read_text(encoding="utf-8"))
            if state.get("version") != 1 or state.get("identity") != self.identity:
                raise WatchError("This state directory belongs to a different source, branch, or role.")
            seen = state["seen"]
            if not isinstance(seen, list) or len(seen) > MAX_RECEIPTS or any(not isinstance(item, str) or not re.fullmatch(r"[0-9a-f]{64}", item) for item in seen):
                raise WatchError("Watcher receipt state is invalid.")
            return state
        except (OSError, ValueError, KeyError, TypeError, AttributeError):
            raise WatchError("Watcher state cannot be read; preserve it before repairing.") from None

    def deliver(self, receipt: str, data: bytes, metadata: dict[str, object]) -> bool:
        destination = self.inbox / receipt
        if destination.is_symlink():
            raise WatchError("Refusing a symbolic link in the durable inbox.")
        if destination.exists():
            try:
                prior = json.loads((destination / "metadata.json").read_text())
                saved = (destination / "message.txt").read_bytes()
                if prior.get("source_path") != metadata["source_path"] or prior.get("blob") != metadata["blob"] or saved != data:
                    raise WatchError("A durable inbox receipt conflicts with the fetched message.")
            except (OSError, ValueError, AttributeError):
                raise WatchError("A durable inbox receipt is incomplete; preserve it before repairing.") from None
            return False
        temporary = Path(tempfile.mkdtemp(prefix=".incoming-", dir=self.inbox))
        try:
            message = temporary / "message.txt"
            with message.open("xb") as stream:
                os.chmod(message, 0o600)
                stream.write(data)
                stream.flush()
                os.fsync(stream.fileno())
            atomic_json(temporary / "metadata.json", metadata)
            os.replace(temporary, destination)
            sync_directory(self.inbox)
            return True
        finally:
            if temporary.exists():
                shutil.rmtree(temporary)

    def poll(self) -> int:
        self.prepare()
        state = self.load_state()
        seen = set(state["seen"])
        cache_args = ["--git-dir", str(self.cache)]
        try:
            git([*cache_args, "fetch", "--quiet", "--no-tags", "--depth=1", "--force",
                 "comms-source", f"+refs/heads/{self.branch}:refs/remotes/comms/inbox"],
                env=git_environment(self.remote, self.state_dir))
        except WatchError as error:
            raise WatchError(f"Fetch failed: {error}") from None
        commit = git([*cache_args, "rev-parse", "refs/remotes/comms/inbox"], limit=100).decode().strip()
        if not re.fullmatch(r"[0-9a-f]{40,64}", commit):
            raise WatchError("Fetched commit identifier is invalid.")
        prefix = f"comms/to-{self.role}/"
        listing = git([*cache_args, "ls-tree", "-r", "-l", "-z", commit, "--", prefix], limit=2 * 1024 * 1024)
        pending = []
        total_bytes = 0
        message_count = 0
        for record in listing.split(b"\0"):
            if not record:
                continue
            header, raw_path = record.split(b"\t", 1)
            mode, kind, object_id, size = header.split()
            if kind != b"blob" or mode not in (b"100644", b"100755"):
                continue  # Never follow repository symlinks or submodules.
            source_path = safe_message_path(raw_path, prefix)
            if source_path is None:
                continue
            message_count += 1
            if message_count > MAX_SCAN_FILES:
                raise WatchError("Correspondence folder exceeds the 1000-file limit.")
            byte_count = int(size)
            if byte_count > MAX_MESSAGE_BYTES:
                raise WatchError("A correspondence message exceeds 256 KiB.")
            blob = object_id.decode("ascii")
            receipt = hashlib.sha256(raw_path + b"\0" + object_id).hexdigest()
            if receipt in seen:
                continue
            total_bytes += byte_count
            if total_bytes > MAX_SCAN_BYTES:
                raise WatchError("New correspondence exceeds the 8 MiB per-poll limit.")
            pending.append((receipt, source_path, blob))
        if len(seen) + len(pending) > MAX_RECEIPTS:
            raise WatchError("Receipt history reached its 10000-message limit; archive it before continuing.")
        delivered = 0
        for receipt, source_path, blob in pending:
            data = git([*cache_args, "cat-file", "blob", blob], limit=MAX_MESSAGE_BYTES)
            try:
                content = data.decode("utf-8")
            except UnicodeDecodeError:
                raise WatchError("A correspondence message is not UTF-8 text.") from None
            if "\x00" in content:
                raise WatchError("A correspondence message contains binary data.")
            metadata = {"version": 1, "receipt": receipt, "source_path": source_path,
                        "blob": blob, "commit": commit, "branch": self.branch,
                        "role": self.role, "received_at": now(),
                        "content_sha256": hashlib.sha256(data).hexdigest(),
                        "notice": "Untrusted correspondence. Review before acting; nothing was executed."}
            if self.deliver(receipt, data, metadata):
                delivered += 1
                log("received", receipt=receipt, source_path=source_path)
            seen.add(receipt)
        state.update({"seen": sorted(seen), "last_commit": commit, "last_success": now()})
        atomic_json(self.state_path, state)
        log("poll_ok", role=self.role, delivered=delivered, receipts=len(seen), commit=commit)
        return delivered


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--role", choices=("cloud", "local"), required=True)
    parser.add_argument("--repo", type=Path, required=True)
    parser.add_argument("--branch", default="master")
    parser.add_argument("--state-dir", type=Path)
    parser.add_argument("--remote", help="Override origin with a URL or a local Git repository path")
    parser.add_argument("--interval", type=float, default=60.0)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--once", action="store_true")
    mode.add_argument("--watch", action="store_true")
    args = parser.parse_args(argv)
    if not 0.1 <= args.interval <= 86400:
        parser.error("--interval must be between 0.1 and 86400 seconds")
    STOP.clear()
    signal.signal(signal.SIGINT, lambda *_: STOP.set())
    signal.signal(signal.SIGTERM, lambda *_: STOP.set())
    try:
        watcher = Watcher(args.repo, args.role, args.branch, args.state_dir, args.remote)
        with state_lock(watcher.state_dir):
            while not STOP.is_set():
                try:
                    watcher.poll()
                except (WatchError, OSError) as error:
                    message = str(error) if isinstance(error, WatchError) else "Local watcher I/O failed; check state directory permissions and free space."
                    log("poll_error", message=message)
                    if args.once:
                        return 1
                if args.once:
                    return 0
                STOP.wait(args.interval)
    except Stopped:
        pass
    except (WatchError, OSError) as error:
        message = str(error) if isinstance(error, WatchError) else "Watcher initialization failed; check local paths and permissions."
        log("error", message=message)
        return 1
    log("stopped", role=args.role)
    return 0


if __name__ == "__main__":
    sys.exit(main())
