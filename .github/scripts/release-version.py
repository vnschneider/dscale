"""Print the stable version to build as a GitHub Actions output."""

from pathlib import Path
import re
import subprocess


STABLE = re.compile(r"v(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)")


def versions(*git_args):
    tags = subprocess.check_output(["git", "tag", "--list", *git_args], text=True)
    for tag in tags.splitlines():
        match = STABLE.fullmatch(tag)
        if match:
            yield tuple(int(part) for part in match.groups())


def next_version():
    base_file = Path("CMakeLists.txt").read_text()
    base_text = re.search(r"^\s+VERSION (\d+\.\d+\.\d+)\s*$", base_file, re.MULTILINE)
    if not base_text:
        raise SystemExit("Project version missing in CMakeLists.txt")
    base = tuple(int(part) for part in base_text[1].split("."))
    current = max(versions("--points-at", "HEAD"), default=None)
    if current is not None:
        return current
    latest = max(versions(), default=None)
    if latest is None:
        return base
    major, minor, patch = latest
    return max(base, (major, minor, patch + 1))


if __name__ == "__main__":
    print("version=" + ".".join(map(str, next_version())))
