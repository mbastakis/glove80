#!/usr/bin/env python3
"""Add each key's printed keycap legend to a parsed keymap-drawer YAML."""
import json
import sys

import yaml

src, dst = sys.argv[1:3]
legends = json.load(open("config/keycaps.json"))["legends"]
keymap = yaml.safe_load(open(src))

for layer in keymap["layers"].values():
    for i, key in enumerate(layer):
        if key is None or key == "":
            key = {"t": ""}
        elif not isinstance(key, dict):
            key = {"t": key}
        key["tl"] = legends[i].split(" (")[0]
        layer[i] = key

with open(dst, "w") as f:
    yaml.safe_dump(keymap, f, allow_unicode=True, sort_keys=False, width=200)
