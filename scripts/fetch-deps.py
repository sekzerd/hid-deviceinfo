#!/usr/bin/env python3
"""Fetch the third party sources this project builds against.

The two dependencies are not vendored in the repository: this script clones
them from GitHub into build/third_party/ (ignored by git) and records the
requested revision in a stamp file, so a later run of a different revision
re-clones and an unchanged one is a no-op.

    python scripts/fetch-deps.py
"""

import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEST = os.path.join(ROOT, "build", "third_party")

DEPS = [
    {
        "name": "KerneTile",
        "url": "https://github.com/Laster-dev/KerneTile.git",
        "ref": "v2.7.0",
    },
    {
        "name": "hidpp",
        "url": "https://github.com/sekzerd/hidpp.git",
        "ref": "v1.0.0",
    },
]


def fetch(dep):
    name, url, ref = dep["name"], dep["url"], dep["ref"]
    target = os.path.join(DEST, name)
    stamp = os.path.join(target, ".fetched-ref")
    want = "%s@%s" % (url, ref)

    if os.path.isfile(stamp):
        with open(stamp, "r", encoding="utf-8") as handle:
            if handle.read().strip() == want:
                print("[skip] %s %s (already present)" % (name, ref))
                return True

    if os.path.isdir(target):
        shutil.rmtree(target, ignore_errors=True)

    print("[fetch] %s %s -> %s" % (name, ref, target))
    result = subprocess.run(
        ["git", "clone", "--quiet", "--depth", "1", "--branch", ref, url, target],
        cwd=ROOT,
    )
    if result.returncode != 0:
        print("[error] git clone failed for %s" % name, file=sys.stderr)
        return False

    with open(stamp, "w", encoding="utf-8") as handle:
        handle.write(want + "\n")
    return True


def main():
    os.makedirs(DEST, exist_ok=True)
    for dep in DEPS:
        if not fetch(dep):
            return 1
    print("third party sources are ready in %s" % DEST)
    return 0


if __name__ == "__main__":
    sys.exit(main())
