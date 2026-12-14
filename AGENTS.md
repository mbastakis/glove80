# Agent Instructions

This repository holds the firmware for the owner's Glove80 keyboard. Run its
workflows with `task <task>` (`task --list` shows them).

## Describe keys the way the owner sees them

The keycaps are MoErgo's stock set, so a keycap's printed legend usually differs
from what the key does. `docs/keyboard.jpg` is a photo of the keyboard.

When you tell the owner which keys to press, name each key by its printed
legend, then say where it sits, for example "the `Delete` key, middle of the
left thumb's lower row". Never name a key by what it types in a layer.

- `docs/keymap.md` lists every layer's bindings by keycap legend and ZMK
  position, and says which keys reach each layer. Look up answers there.
- `docs/layers/<Layer>.svg` draws each layer. `docs/tuning.md` maps typing
  problems to keymap settings.
- `config/keycaps.json` maps each key position (0-79, the order of
  `config/info.json` and of every layer in `config/layout.json`) to its legend.
  Update it if the owner changes keycaps.
- Magic is the keycap with the MoErgo logo at the left half's bottom-left
  corner, and `PgDn` at the right half's bottom-right corner. Holding it opens
  the Magic layer (connections, RGB, bootloader).

## Keep the files in step

`config/glove80.keymap` is what the firmware is built from. `config/layout.json`
is the Layout Editor's copy of the same layout and feeds `docs/keymap.md`. When
you change the keymap, make the same change in both, run `task docs` and
`task draw`, and commit `docs/`.

Per-key lighting is generated: edit `config/lighting.json` and run
`task lighting`, never the `underglow-layer` block it writes. Layer colours
follow each layer's active keys, so rerun `task lighting` after any keymap
change. The README's Lighting section is the owner's legend; keep it in step.
