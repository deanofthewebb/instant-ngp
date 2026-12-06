#!/usr/bin/env python3
"""Install the local communications watcher as a macOS user LaunchAgent.

Agent-operated commands (run from the checkout; never use sudo):
  python3 tools/install_comms_service.py install --repo "$PWD"
  python3 tools/install_comms_service.py status --repo "$PWD"
  python3 tools/install_comms_service.py uninstall --repo "$PWD"

Install again to update or restart this checkout's service. Uninstall retains
inbox/state/log files. Each checkout has a unique label. Installation requires a
logged-in macOS GUI session; it runs after login, not while the Mac is powered
off or asleep. The installer only registers the watcher; it does not execute
messages or turn them into agent instructions.

Offline preview, including on Linux:
  python3 tools/install_comms_service.py render --repo "$PWD" --output /tmp/comms.plist

Only the Python standard library is required. Credentials are never copied into
the plist. The watcher uses the machine's existing Git credential setup.
"""
import argparse
from dataclasses import dataclass
import hashlib
import os
from pathlib import Path
import plistlib
import re
import shutil
import stat
import subprocess
import sys
import tempfile
import time


MARKER = "LoreCoastCommsInstaller"
VERSION = 1
LAUNCHCTL = "/bin/launchctl"


@dataclass(frozen=True)
class Config:
    repo: Path
    state_dir: Path
    python: Path
    branch: str = "master"
    interval: int = 60

    @property
    def label(self):
        digest = hashlib.sha256(str(self.repo).encode("utf-8")).hexdigest()[:16]
        return "org.lorecoast.comms.local." + digest

    @property
    def worker(self):
        return self.repo / "tools" / "comms_watch.py"


def is_within(path, parent):
    try:
        path.relative_to(parent)
        return True
    except ValueError:
        return False


def metadata_directories(repo):
    """Locate worktree and shared Git metadata without invoking any Git hooks."""
    marker = repo / ".git"
    if marker.is_dir():
        return [marker.resolve()]
    if marker.is_file():
        text = marker.read_text(encoding="utf-8").strip()
        if text.startswith("gitdir: "):
            git_dir = (repo / text[8:]).resolve()
            directories = [git_dir]
            common = git_dir / "commondir"
            if common.is_file():
                directories.append((git_dir / common.read_text(encoding="utf-8").strip()).resolve())
            return directories
    return []


def make_config(repo, state_dir=None, python=None, branch="master", interval=60, home=None):
    repo = Path(repo).expanduser().resolve()
    home = Path.home() if home is None else Path(home)
    digest = hashlib.sha256(str(repo).encode("utf-8")).hexdigest()[:16]
    default_state = home / "Library" / "Application Support" / "LoreCoast" / "comms" / digest
    state_dir = Path(state_dir or default_state).expanduser().absolute()
    # A state tree must never enter the working tree or its .git directory.
    if is_within(state_dir.resolve(), repo) or is_within(repo, state_dir.resolve()):
        raise ValueError("Choose a dedicated state directory outside the repository, not a parent of it.")
    for metadata in metadata_directories(repo):
        if is_within(state_dir.resolve(), metadata) or is_within(metadata, state_dir.resolve()):
            raise ValueError("State directory must be separate from working-tree and shared Git metadata.")
    if not branch or branch.startswith("-") or any(ord(c) < 32 for c in branch):
        raise ValueError("Branch must be a nonempty Git branch name, without control characters.")
    if interval < 10:
        raise ValueError("Polling interval must be at least 10 seconds.")
    python = python or sys.executable
    located = shutil.which(str(python))
    if not located:
        raise ValueError("Python executable was not found: " + str(python))
    # Retain a venv's interpreter path: resolving its symlink would lose the venv.
    python_path = Path(located).expanduser().absolute()
    return Config(repo, state_dir, python_path, branch, interval)


def build_plist(config):
    argv = [str(config.python), str(config.worker), "--role", "local",
            "--repo", str(config.repo), "--branch", config.branch,
            "--watch", "--interval", str(config.interval),
            "--state-dir", str(config.state_dir)]
    search_path = [str(config.python.parent), "/opt/homebrew/bin", "/usr/local/bin",
                   "/usr/bin", "/bin", "/usr/sbin", "/sbin"]
    return {
        "Label": config.label,
        "ProgramArguments": argv,
        "WorkingDirectory": str(config.repo),
        "RunAtLoad": True,
        "KeepAlive": True,
        "ThrottleInterval": 30,
        "ProcessType": "Background",
        "Umask": 0o077,
        "EnvironmentVariables": {"PATH": ":".join(dict.fromkeys(search_path)), "PYTHONUNBUFFERED": "1"},
        "StandardOutPath": str(config.state_dir / "watch.stdout.log"),
        "StandardErrorPath": str(config.state_dir / "watch.stderr.log"),
        MARKER: {"version": VERSION, "repository": str(config.repo)},
    }


def check_owned_regular(path):
    metadata = path.lstat()
    if not stat.S_ISREG(metadata.st_mode) or metadata.st_uid != os.getuid():
        raise ValueError("Refusing a symlink, non-regular file, or file owned by another user: " + str(path))
    if metadata.st_mode & 0o022:
        raise ValueError("Refusing a group/world-writable file: " + str(path))


def existing_managed_plist(path, config):
    if not os.path.lexists(path):
        return None
    check_owned_regular(path)
    try:
        with path.open("rb") as handle:
            content = plistlib.load(handle)
    except (ValueError, plistlib.InvalidFileException) as error:
        raise ValueError("Refusing to replace an unreadable/unmanaged plist: " + str(path)) from error
    if not isinstance(content, dict) or content.get(MARKER) != {
        "version": VERSION, "repository": str(config.repo)
    } or content.get("Label") != config.label:
        raise ValueError("Refusing to replace or remove an unrelated LaunchAgent: " + str(path))
    return content


def ensure_private_directory(path):
    if path.is_symlink():
        raise ValueError("Refusing a symlink for the private state directory: " + str(path))
    path.mkdir(mode=0o700, parents=True, exist_ok=True)
    metadata = path.stat()
    if not stat.S_ISDIR(metadata.st_mode) or metadata.st_uid != os.getuid() or metadata.st_mode & 0o077:
        raise ValueError("State directory must belong to this user and have mode 0700: " + str(path))


def prepare_log(path):
    if os.path.lexists(path):
        check_owned_regular(path)
        if path.stat().st_mode & 0o077:
            raise ValueError("Existing log must be private (mode 0600): " + str(path))
    descriptor = os.open(str(path), os.O_WRONLY | os.O_CREAT | os.O_APPEND | getattr(os, "O_NOFOLLOW", 0), 0o600)
    os.close(descriptor)


def write_plist(path, content, config=None):
    """Atomically write only a new output or this installer's existing plist."""
    if config is None:
        if os.path.lexists(path):
            raise ValueError("Preview output already exists; choose a new path: " + str(path))
    else:
        existing_managed_plist(path, config)
    data = plistlib.dumps(content, fmt=plistlib.FMT_XML, sort_keys=True)
    # A temporary file uses mode 0600; os.replace preserves those permissions.
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=str(path.parent), prefix=".comms-", delete=False) as handle:
            temporary = Path(handle.name)
            handle.write(data)
            handle.flush()
            os.fsync(handle.fileno())
        if config is None:
            # Do not replace an output created by somebody else in the meantime.
            os.link(temporary, path)
        else:
            existing_managed_plist(path, config)
            os.replace(temporary, path)
    finally:
        if temporary is not None and temporary.exists():
            temporary.unlink()


def launchctl(*args, check=True):
    result = subprocess.run([LAUNCHCTL, *args], text=True, capture_output=True, check=False)
    if check and result.returncode:
        raise RuntimeError("launchctl " + args[0] + " failed: " + (result.stderr or result.stdout).strip())
    return result


def service_running(output):
    return bool(re.search(r"^\s*state = running\s*$", output, re.MULTILINE))


def service_paths(config):
    path = Path.home() / "Library" / "LaunchAgents" / (config.label + ".plist")
    domain = "gui/" + str(os.getuid())
    return path, domain, domain + "/" + config.label


def install(config):
    if not config.worker.is_file():
        raise ValueError("Watcher is missing: " + str(config.worker))
    path, domain, target = service_paths(config)
    launchctl("print", domain)  # A logged-in GUI session is required.
    previous = existing_managed_plist(path, config)
    loaded = launchctl("print", target, check=False).returncode == 0
    if loaded and previous is None:
        raise ValueError("A service with this label exists without an installer-owned plist; refusing to replace it.")
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    parent_info = path.parent.lstat()
    if not stat.S_ISDIR(parent_info.st_mode) or parent_info.st_uid != os.getuid() or parent_info.st_mode & 0o022:
        raise ValueError("LaunchAgents directory must be owned by this user and not group/world writable.")
    ensure_private_directory(config.state_dir)
    prepare_log(config.state_dir / "watch.stdout.log")
    prepare_log(config.state_dir / "watch.stderr.log")
    write_plist(path, build_plist(config), config)
    if loaded:
        launchctl("bootout", target)
    launchctl("enable", target)
    launchctl("bootstrap", domain, str(path))
    observed = None
    for attempt in range(6):
        observed = launchctl("print", target, check=False)
        if observed.returncode == 0 and service_running(observed.stdout):
            break
        if attempt < 5:
            time.sleep(0.25)
    print("Label: " + config.label)
    print("LaunchAgent: " + str(path))
    print("State and logs: " + str(config.state_dir))
    if observed.returncode or not service_running(observed.stdout):
        raise RuntimeError("LaunchAgent registered, but running state was not confirmed. Run the status command and inspect the private logs.")
    print("Verified: launchctl reports state = running. Message delivery still depends on Git access.")
    return 0


def status(config):
    path, _, target = service_paths(config)
    content = existing_managed_plist(path, config)
    if content is None:
        print("Not installed: " + str(path))
        return 1
    print("LaunchAgent: " + str(path))
    print("Log: " + str(content.get("StandardErrorPath", "unknown")))
    result = launchctl("print", target, check=False)
    print((result.stdout or result.stderr).rstrip())
    return 0 if result.returncode == 0 and service_running(result.stdout) else 1


def uninstall(config):
    path, _, target = service_paths(config)
    content = existing_managed_plist(path, config)
    if content is None:
        print("Already uninstalled; no owned LaunchAgent found.")
        return 0
    if launchctl("print", target, check=False).returncode == 0:
        launchctl("bootout", target)
    existing_managed_plist(path, config)
    path.unlink()
    if launchctl("print", target, check=False).returncode == 0:
        raise RuntimeError("LaunchAgent file removed, but service still appears loaded; inspect launchctl status.")
    print("Uninstalled " + config.label + ". Inbox, state, and logs were retained.")
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("action", choices=["install", "status", "uninstall", "render"])
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--branch", default="master")
    parser.add_argument("--interval", type=int, default=60)
    parser.add_argument("--state-dir", type=Path)
    parser.add_argument("--python", help="Stable Python 3 executable; defaults to this interpreter.")
    parser.add_argument("--output", type=Path, help="Render to a new plist file instead of stdout.")
    args = parser.parse_args(argv)
    try:
        config = make_config(args.repo, args.state_dir, args.python, args.branch, args.interval)
        if args.action == "render":
            content = build_plist(config)
            if args.output:
                write_plist(args.output.expanduser().absolute(), content)
                print("Rendered: " + str(args.output))
            else:
                sys.stdout.buffer.write(plistlib.dumps(content, fmt=plistlib.FMT_XML, sort_keys=True))
            return 0
        if args.output:
            raise ValueError("--output is only valid with render.")
        if sys.platform != "darwin":
            raise ValueError("Installation/status/uninstall require macOS. Use render for an offline preview on this system.")
        if os.geteuid() == 0:
            raise ValueError("Run as the logged-in user, never root or sudo; this is a user LaunchAgent.")
        return {"install": install, "status": status, "uninstall": uninstall}[args.action](config)
    except (ValueError, OSError, RuntimeError) as error:
        print("error: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
