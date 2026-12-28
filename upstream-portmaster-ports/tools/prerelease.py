#!/usr/bin/env python3
"""prerelease.py ZIP REPO=COMMIT...: makes ZIP the test version of $GH_REPO: the pre-release "nightly", of which there is
only one, always the newest build. Nothing happens if it, or the newest full release, has the same files.

Test versions take no version number. publish.py makes a full release of one, once enough has come together and it was
played. The notes list everything since the last full release. With --dry-run it only prints what it would do.
"""
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

OWNER = "Polarrrris"
NIGHTLY = "nightly"
INTRO = ("Built automatically from the newest source and replaced by every new build. It may not have been played on a "
         "handheld yet, and PortMaster doesn't offer it.")


def gh(*arguments):
    return subprocess.run(["gh", *arguments], check=True, stdout=subprocess.PIPE, text=True).stdout


def contents(path):
    """The files of a zip and what's in them, without the dates."""
    with zipfile.ZipFile(path) as zf:
        return {f: hashlib.sha256(zf.read(f)).hexdigest() for f in zf.namelist() if not f.endswith("/")}


def version(tag):
    found = re.fullmatch(r"v(\d+)\.(\d+)", tag)
    return (int(found[1]), int(found[2])) if found else None


def releases(repo):
    """The published releases by their tags."""
    found = json.loads(gh("api", f"repos/{repo}/releases?per_page=100"))
    return {r["tag_name"]: r for r in found if not r["draft"]}


def newest_full(found):
    full = [r for tag, r in found.items() if version(tag) and not r["prerelease"]]
    return max(full, key=lambda r: version(r["tag_name"]), default=None)


def subjects(found):
    return [c["commit"]["message"].splitlines()[0] for c in found if len(c["parents"]) < 2]


def commits(repo, old, new, since):
    """The subjects of the commits from old (or, when that isn't known, the time since) to new, the newest first."""
    if old == new:
        return []
    if old:
        try:
            found = json.loads(gh("api", f"repos/{OWNER}/{repo}/compare/{old}...{new}"))
            if found["status"] in ("ahead", "identical"):
                return subjects(reversed(found["commits"]))
        except subprocess.CalledProcessError:
            pass
    return subjects(json.loads(gh("api", f"repos/{OWNER}/{repo}/commits?sha={new}&since={since}&per_page=100")))


def same_files(repo, release, path):
    if not release or not any(a["name"] == path.name for a in release["assets"]):
        return False
    with tempfile.TemporaryDirectory() as folder:
        gh("release", "download", release["tag_name"], "-R", repo, "-p", path.name, "-D", folder)
        old, new = contents(Path(folder) / path.name), contents(path)
    changed = sorted(f for f in old.keys() | new.keys() if old.get(f) != new.get(f))
    print(f"changed since {release['tag_name']}:", *(changed or ["nothing"]), sep="\n  ")
    return not changed


def main():
    arguments = [a for a in sys.argv[1:] if a != "--dry-run"]
    path, heads = Path(arguments[0]), dict(a.split("=") for a in arguments[1:])
    repo, here = os.environ["GH_REPO"], os.environ["GITHUB_SHA"]
    found = releases(repo)
    full, nightly = newest_full(found), found.get(NIGHTLY)
    if same_files(repo, full, path) or same_files(repo, nightly, path):
        print("no new test version")
        return

    lines = [INTRO]
    if full:
        notes, since = full["body"] or "", full["published_at"]
        news = [(repo.split("/")[1], full["tag_name"], here)]
        for name, commit in heads.items():
            old = re.search(rf"github\.com/{OWNER}/{re.escape(name)}/tree/([0-9a-f]{{40}})", notes)
            news.append((name, old and old[1], commit))
        for name, old, new in news:
            new_ones = commits(name, old, new, since)
            if new_ones:
                lines += ["", f"New in {name} since {full['tag_name']}:", ""] + [f"- {s}" for s in new_ones]
    links = [f"[{n} {c[:7]}](https://github.com/{OWNER}/{n}/tree/{c})" for n, c in heads.items()]
    lines += ["", f"To install it by hand, unzip `{path.name}` into `roms/ports/`. Keep a backup of your saves.",
              "", "Source: " + " and ".join(links) + "."]
    text = "\n".join(lines) + "\n"
    print(text)
    if "--dry-run" not in sys.argv:
        # Made anew, so that its tag and its date are those of this build
        if nightly:
            gh("release", "delete", NIGHTLY, "-R", repo, "--yes", "--cleanup-tag")
        gh("release", "create", NIGHTLY, str(path), "-R", repo, "--prerelease", "--target", here,
           "--title", f"{repo.split('/')[1]} test version", "--notes", text)


if __name__ == "__main__":
    main()
