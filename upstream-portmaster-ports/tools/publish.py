#!/usr/bin/env python3
"""publish.py [VERSION]: makes the test version of $GH_REPO (the pre-release "nightly") a full release: the same file that
was played, not a new build. VERSION is like v1.9; without it, the one after the highest there is.
With --dry-run it only prints what it would do.
"""
import os
import sys
import tempfile
from pathlib import Path

from prerelease import INTRO, NIGHTLY, gh, releases, version


def main():
    arguments = [a for a in sys.argv[1:] if a and a != "--dry-run"]
    repo = os.environ["GH_REPO"]
    found = releases(repo)
    if NIGHTLY not in found:
        raise SystemExit("there is no test version")
    major, minor = max((v for v in map(version, found) if v), default=(1, -1))
    tag = arguments[0] if arguments else f"v{major}.{minor + 1}"
    if not version(tag) or tag in found:
        raise SystemExit(f"{tag}: not a version like v1.9, or there already")
    text = found[NIGHTLY]["body"].replace("\r\n", "\n").replace(INTRO, "").strip() + "\n"
    commit = gh("api", f"repos/{repo}/commits/{NIGHTLY}", "--jq", ".sha").strip()
    print(f"{tag} at {commit}\n{text}")
    if "--dry-run" in sys.argv:
        return
    with tempfile.TemporaryDirectory() as folder:
        gh("release", "download", NIGHTLY, "-R", repo, "-D", folder)
        files = [str(f) for f in sorted(Path(folder).iterdir())]
        gh("release", "create", tag, *files, "-R", repo, "--latest", "--target", commit,
           "--title", f"{repo.split('/')[1]} {tag}", "--notes", text)
    gh("release", "delete", NIGHTLY, "-R", repo, "--yes", "--cleanup-tag")


main()
