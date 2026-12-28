#!/usr/bin/env python3
"""build.py TAG OUT [BASE_URL]: writes the source's release files (ports.json, images.zip) to OUT.

Every port in ../ports.json is taken from the latest release of its repository. The zip is downloaded to read its
port.json and screenshot and to get its md5, and the source's ports.json points at that release's zip.
With $GITHUB_OUTPUT set, it says whether anything differs from the latest release of this source (changed=true).
"""
import hashlib
import io
import json
import os
import sys
import urllib.error
import urllib.request
import zipfile
from pathlib import Path

REPO = "Polarrrris/PortMaster-Ports"
HERE = Path(__file__).resolve().parent.parent


def fetch(url, api=False):
    headers = {"User-Agent": "portmaster-ports-build"}
    if api and os.environ.get("GITHUB_TOKEN"):
        headers["Authorization"] = "Bearer " + os.environ["GITHUB_TOKEN"]
    with urllib.request.urlopen(urllib.request.Request(url, headers=headers), timeout=60) as reply:
        return reply.read()


def belongs(file_name, item):
    """Whether a file of the zip is the port.json item, or in it (a folder, with or without its slash)."""
    return file_name == item or file_name.startswith(item.rstrip("/") + "/")


def releases(repo):
    """The published releases, the newest first."""
    found = json.loads(fetch(f"https://api.github.com/repos/{repo}/releases?per_page=100", api=True))
    found = [r for r in found if not r["draft"] and not r["prerelease"]]
    if not found:
        raise SystemExit(f"{repo}: no release")
    return sorted(found, key=lambda r: r["published_at"], reverse=True)


def read_port(name, entry):
    """A port's entry in ports.json, and its screenshot (file name, bytes) or None."""
    every = releases(entry["repo"])
    latest = every[0]
    assets = [a for a in latest["assets"] if a["name"] == name]
    if not assets:
        raise SystemExit(f"{entry['repo']} {latest['tag_name']}: no {name}")
    data = fetch(assets[0]["browser_download_url"])
    digest = assets[0].get("digest") or ""
    if digest.startswith("sha256:") and hashlib.sha256(data).hexdigest() != digest[7:]:
        raise SystemExit(f"{name}: the download doesn't match GitHub's sha256")

    with zipfile.ZipFile(io.BytesIO(data)) as zf:
        files = zf.namelist()
        port_jsons = [f for f in files if f.count("/") <= 1 and f.endswith("port.json")]
        if len(port_jsons) != 1:
            raise SystemExit(f"{name}: {len(port_jsons)} port.json files")
        port = json.loads(zf.read(port_jsons[0]))
        items = port["items"]
        if port["name"] != name:
            raise SystemExit(f"{name}: port.json says {port['name']}")
        for item in items:
            if not any(belongs(f, item) for f in files):
                raise SystemExit(f"{name}: {item} isn't in the zip")
        for f in files:
            if not any(belongs(f, item) for item in items):
                raise SystemExit(f"{name}: {f} isn't in port.json's items")
        shots = [f for f in files if f.count("/") <= 1 and f.rsplit("/")[-1] in ("screenshot.jpg", "screenshot.png")]
        shot = None
        if shots:
            shot = (f"{name[:-4]}.screenshot.{shots[0].rsplit('.')[-1]}", zf.read(shots[0]))

    port["attr"].update(entry.get("attr", {}))
    port["attr"]["image"] = {"screenshot": shot[0]} if shot else {}
    port["source"] = {
        "date_added": every[-1]["published_at"][:10],
        "date_updated": latest["published_at"][:10],
        "md5": hashlib.md5(data).hexdigest(),
        "release_id": latest["tag_name"],
        "size": len(data),
        "url": assets[0]["browser_download_url"],
    }
    print(f"{name}: {entry['repo']} {latest['tag_name']}, {len(data)} bytes, screenshot: {'yes' if shot else 'no'}")
    return port, shot


def published():
    """The ports.json of this source's latest release, or None before the first."""
    try:
        return json.loads(fetch(f"https://github.com/{REPO}/releases/latest/download/ports.json"))
    except urllib.error.HTTPError as error:
        if error.code == 404:
            return None
        raise


def main():
    tag, out = sys.argv[1], Path(sys.argv[2])
    base = sys.argv[3] if len(sys.argv) > 3 else f"https://github.com/{REPO}/releases/download/{tag}"
    out.mkdir(parents=True, exist_ok=True)
    ports, shots = {}, []
    for name, entry in json.loads((HERE / "ports.json").read_text()).items():
        ports[name], shot = read_port(name, entry)
        if shot:
            shots.append(shot)

    # The same pictures give the same zip, so its md5 only changes with them.
    images = io.BytesIO()
    with zipfile.ZipFile(images, "w", zipfile.ZIP_STORED) as zf:
        for file_name, data in sorted(shots):
            zf.writestr(zipfile.ZipInfo(file_name, (1980, 1, 1, 0, 0, 0)), data)
    images = images.getvalue()
    (out / "images.zip").write_bytes(images)

    utils = {"images.zip": {"name": "images.zip", "md5": hashlib.md5(images).hexdigest(), "size": len(images),
                            "url": f"{base}/images.zip"}}
    (out / "ports.json").write_text(json.dumps({"ports": ports, "utils": utils}, indent=2) + "\n")

    old = published() if len(sys.argv) <= 3 else None
    changed = (old is None or old["ports"] != ports or old["utils"]["images.zip"]["md5"] != utils["images.zip"]["md5"])
    print("changed" if changed else "nothing new")
    if os.environ.get("GITHUB_OUTPUT"):
        with open(os.environ["GITHUB_OUTPUT"], "a") as fh:
            fh.write(f"changed={'true' if changed else 'false'}\n")


main()
