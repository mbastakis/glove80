#!/usr/bin/env python3
"""Say whether MoErgo offers firmware newer than the one this repo builds.

Reads the firmware list MoErgo's Layout Editor uses, and compares it with
ZMK_REF in Taskfile.yml.
"""
import json
import re
import sys
import urllib.request

current = sys.argv[1]
with urllib.request.urlopen("https://my.moergo.com/glove80/version.json", timeout=20) as r:
    builds = json.load(r)["compiler_versions"]


def version(tag):
    m = re.fullmatch(r"v(\d+)\.(\d+)", tag)
    return (int(m[1]), int(m[2])) if m else None


releases = sorted((version(t), t) for b in builds for t in b["tags"] if version(t))
latest = releases[-1][1]
rgb = [b for b in builds if any("per-key-rgb" in t for t in b["tags"])]

print(f"Building:       {current}")
print(f"Latest release: {latest}")
for b in rgb:
    tag = b["tags"][0]
    same = b["revision"].startswith(current) or current.startswith(b["revision"])
    print(f"Per-key RGB:    {tag} ({b['revision'][:12]}){'  ← this one' if same else '  ← newer than ours'}")

on_rgb = any(b["revision"].startswith(current) for b in rgb)
if not on_rgb and current != latest:
    print(f"\n○ {latest} is available. Set ZMK_REF in Taskfile.yml to try it.")
elif on_rgb and rgb and not rgb[0]["revision"].startswith(current):
    print("\n○ A newer per-key RGB build is available.")
else:
    print("\n✓ Up to date.")
