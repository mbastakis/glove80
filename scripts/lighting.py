#!/usr/bin/env python3
"""Write the per-key lighting into the keymap from config/lighting.json.

Each held layer lights the keys that do something on it, coloured by group
(edit, brackets, operators, ...) or else in the layer's colour, plus the badge
keys (the F-row) in the layer's colour. Layers in only_groups light only their
groups. The base layers fade out fade_delay seconds after each change. The base layers show battery bars, Caps Lock
and dimmed home row mod colours. Home row mod layers light only the held key
and badge-only layers only the badge, showing the layer below elsewhere.
Guides (Magic) set colours per key; a value starting with `&` is used as the
binding, such as `&ug_out 0` for the live state of Bluetooth profile 0.

Rewrites the `underglow-layer` block between the PER-KEY-RGB markers in both
config/glove80.keymap and config/layout.json (custom_devicetree).
"""
import json
import re
from pathlib import Path

root = Path(__file__).resolve().parent.parent
cfg = json.loads((root / "config/lighting.json").read_text())
layout_path = root / "config/layout.json"
layout = json.loads(layout_path.read_text())
names = layout["config"]["layer_names"]
layers = layout["config"]["layers"]

BEGIN = "  // ==== PER-KEY-RGB <section begins> ====\n"
END = "  // ==== PER-KEY-RGB <section ends> =====\n"
OFF = "&ug 0x000000"
TRANS = "&trans"  # show the layer below
ROWS = [(0, 10), (10, 22), (22, 34), (34, 46), (46, 64), (64, 80)]


def active(key):
    return str(key["value"]) not in ("&trans", "&none")


def binding(key):
    return " ".join([str(key["value"])] + [binding(p) for p in key.get("params", [])])


def group_color(groups, name, key):
    text = binding(key)
    for group in groups:
        for pattern in group["match"]:
            m = re.search(pattern, text)
            if not m:
                continue
            if group["color"] != "target":
                return group["color"]
            target = m.group(m.lastindex)
            # Locking the held layer shows as a dim white; other layers in their colour.
            return "FFFFFF" if target == name else cfg["colors"].get(target, "FFFFFF")
    return None


def ug(hex_color):
    return f"&ug 0x{hex_color.upper()}"


def grid(cells):
    out = []
    for start, end in ROWS:
        out.append("          " + "  ".join(f"{c:<20}" for c in cells[start:end]).rstrip())
    return "\n".join(out)


def node(name, cells, fade_delay=None):
    fade = f"        fade-delay = <{fade_delay}>;\n" if fade_delay is not None else ""
    return (f"      {name} {{\n        bindings = <\n{grid(cells)}\n        >;\n"
            f"        layer-id = <LAYER_{name}>;\n{fade}      }};\n")


def base_cells(name):
    base = cfg["base"]
    cells = [OFF] * 80
    if name in base["home_row_mods"]["layers"]:
        for pos, color in base["home_row_mods"]["keys"].items():
            cells[int(pos)] = ug(color)
    bat = base["battery"]
    for side in ("left", "right"):
        for level, pos in bat[side]["bar"].items():
            cells[pos] = f"&ug_b{int(level) // 10} 0x000000 0x{bat['color']}"
        warn = bat["warn_level"] // 10
        cells[bat[side]["warn"]] = f"&ug_b{warn} 0x{bat['warn_color']} 0x{bat['color']}"
    for pos in base["caps_lock"]["keys"]:
        cells[pos] = f"&ug_cl 0x000000 0x{base['caps_lock']['on']}"
    return cells


def layer_cells(i, name):
    color = cfg["colors"][name]
    if name in cfg["badge_only"]:
        cells = [TRANS] * 80
    else:
        only = cfg["only_groups"].get(name)
        groups = only or cfg["groups"]
        cells = []
        for key in layers[i]:
            c = group_color(groups, name, key) if active(key) else None
            cells.append(ug(c) if c else ug(color) if active(key) and not only else OFF)
    for pos in cfg["badge"]:
        cells[pos] = ug(color)
    return cells


def home_row_cells(i, name):
    pos, color = cfg["home_row_layers"][name]
    cells = [TRANS] * 80
    cells[pos] = ug(color)
    return cells


blocks = []
for i, name in enumerate(names):
    if name in cfg["base"]["layers"]:
        cells = base_cells(name)
    elif name in cfg["guides"]:
        cells = [OFF] * 80
        for pos, color in cfg["guides"][name].items():
            cells[int(pos)] = color if color.startswith("&") else ug(color)
    elif name in cfg["home_row_layers"]:
        cells = home_row_cells(i, name)
    elif name in cfg["colors"]:
        cells = layer_cells(i, name)
    else:
        continue
    fade = cfg["base"]["fade_delay"] if name in cfg["base"]["layers"] else None
    blocks.append(node(name, cells, fade))

out = cfg["output_status"]
output_status = (
    "  / {\n    behaviors {\n      ug_out: ugoutput {\n"
    "        compatible = \"zmk,behavior-underglow-output\";\n"
    "        #binding-cells = <1>;\n"
    + "".join(f"        {state}-color = <0x{out[state]}>;\n"
              for state in ("active", "connected", "paired", "unused", "pairing"))
    + f"        blink-ms = <{out['blink_ms']}>;\n      }};\n    }};\n  }};\n"
)

section = (
    BEGIN
    + "  // Generated by `task lighting` from config/lighting.json. Edit that file, not this block.\n"
    + output_status
    + "  / {\n    underglow-layer {\n      compatible  = \"zmk,underglow-layer\";\n\n"
    + "\n".join(blocks)
    + "    };\n  };\n"
    + END
)


def replace(text):
    start, end = text.index(BEGIN), text.index(END) + len(END)
    return text[:start] + section + text[end:]


keymap_path = root / "config/glove80.keymap"
keymap_path.write_text(replace(keymap_path.read_text()))
layout["config"]["custom_devicetree"] = replace(layout["config"]["custom_devicetree"])
layout_path.write_text(json.dumps(layout, indent=2, ensure_ascii=False) + "\n")
print(f"✓ Wrote lighting for {len(blocks)} layers")
