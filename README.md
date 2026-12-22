# Glove80

My Glove80 keymap: Sunaku's Glorious Engrammer v52, as set up in the
[Glove80 Layout Editor](https://my.moergo.com/glove80/#/layout/user/446f48b8-a21c-41dc-acec-89a60e99514b).
The firmware is built locally in Docker and flashed with one command.

## Files

| Path | What it is |
| --- | --- |
| `config/glove80.keymap` | The ZMK keymap the firmware is built from, exported from the editor |
| `config/glove80.conf` | Kconfig options (the editor's Advanced Configuration) |
| `config/glove80_lh.conf` | Left-half-only options: right battery proxy, raw HID, ZMK Studio |
| `config/layout.json` | The editor's own copy of the layout, to re-import it there |
| `config/keycaps.json` | The legend printed on each physical keycap, by key position |
| `config/info.json` | Key positions and their row/column names |
| `docs/keymap.md` | Every layer, by physical keycap (`task docs` regenerates it) |
| `docs/layers/*.svg` | A diagram of each layer, keycap legend in each key's corner (`task draw`) |
| `docs/tuning.md` | Typing problems and the keymap setting that fixes each |
| `docs/keyboard.jpg` | Photo of the keyboard and its keycaps |
| `config/lighting.json` | Per-key lighting: layer colours, battery bars, guides (`task lighting`) |
| `config/keymap-drawer.yaml` | How `task draw` names keys in the diagrams |
| `config/default.nix` | Builds both halves and joins them into one `glove80.uf2` |
| `Dockerfile` | The toolchain, with the ZMK source set by `ZMK_REPO` and `ZMK_REF` in `Taskfile.yml` |
| `patches/*.patch` | Changes applied to the ZMK source before each build |
| `modules/underglow-output` | ZMK module: the `&ug_out` lighting behaviour for live Bluetooth and USB status |
| `modules/host-status` | ZMK module: sends layer, both batteries and the halves link to the Mac over raw HID |

## Build and flash

Needs Docker (Colima) and [go-task](https://taskfile.dev).

```sh
task build          # build/glove80.uf2
task flash          # build, then flash the right half, then the left
task flash -- left  # one half only
```

`task flash` waits for each half to appear as a USB drive, then copies the
firmware to it. Plugging in USB is not enough: the half must be in bootloader
mode. Connect it over USB, then either:

- with the keyboard on, hold Magic and press the outermost home-row key on that
  half, or
- switch that half off, hold its C6R6 + C3R3 keys (left: Magic + E, right:
  PgDn + I on the default layout) and switch it on. This works even when the
  halves can't talk to each other.

The half reboots by itself when the copy ends. The right half goes first,
because the Magic shortcut needs both halves on the same firmware.

If the halves don't connect to each other after a firmware version change, do
MoErgo's configuration factory reset and re-pair them.

The first build takes a while because it builds the image and fetches the
toolchain. Later builds reuse the image and take a couple of minutes.

## Change the keymap

Edit `config/glove80.keymap` directly, or change the layout in the editor and
bring it back:

1. `task layout:pull` saves the editor's layout to `config/layout.json`.
2. In the editor, choose Export > .keymap ZMK Format > Copy to Clipboard.
3. `task keymap:paste` writes the clipboard to `config/glove80.keymap`.

If you change Advanced Configuration in the editor, update
`config/glove80.conf` too. Each option becomes a `CONFIG_ZMK_...=value` line.

After a keymap change, run `task docs` and `task draw` to refresh the
reference and diagrams.

## Lighting

The firmware is the per-key RGB community build
([moergo-sc/zmk#36](https://github.com/moergo-sc/zmk/pull/36), v26.09 plus
per-layer lighting), pinned to the commit the Layout Editor builds as
`community.pr36.per-key-rgb`.

Per-key lighting is the fifth lighting effect. To turn it on, hold Magic, tap
`T` (lights on), then tap `G` (next effect) until the animation stops and only
the battery bars stay lit. The keyboard remembers it.

**Typing (nothing held)**: lit for 5 seconds after any layer or Caps Lock
change, then the lights fade out to save battery. Release any layer key to see
it again.

| Keys | Shows |
| --- | --- |
| Outer column: `F1` `=` `Tab` `Esc` (left), `F10` `-` `\` `'` (right) | That half's battery: four green is above 80%, three above 60%, two above 40%. Below 40% only the bottom key is lit, in yellow: charge soon |
| `A` `S` `D` `F` / `J` `K` `L` `;`, dim | Home row mods: Ctrl, Alt, Cmd, Shift |
| `Alt` (left thumb, lower row, outer), orange | Caps Lock is on (toggle: `Control` + `Alt` on either thumb) |

**Holding a layer key**: the whole F-row shows the layer's colour as a badge.
The layer's keys are coloured by what they do; keys outside these groups take
the layer's colour.

| Colour | Keys |
| --- | --- |
| Dim white | Shared keys: Esc, Enter, Space, Tab, Backspace, Delete, Insert, modifiers |
| Magenta | Edit: copy, cut, paste, undo, redo, select, find |
| Cyan | Brackets, mouse scroll |
| Yellow | Operators: `+ - * / = \ % ^ \|` |
| Green | Media, volume, screen brightness |
| Orange | Mouse buttons |
| Purple | Lighting controls (System layer) |
| Layer colour | Switch to that layer (Lower); white locks the held layer on |


| Colour | Layer | Held with |
| --- | --- | --- |
| Blue | Cursor | `Bksp` (left thumb) |
| Orange | Number | `Delete` (left thumb) |
| Yellow | Function | `Shift` (left thumb) |
| Green | Symbol | `Space` (right thumb) |
| Pink | Mouse | `Enter` (right thumb) |
| Red | System | `Shift` (right thumb) |
| Cyan | World | `↑` |
| Magenta | Emoji | `→` |
| Lilac | Lower | `Control` (either thumb, upper row middle) |
| Purple | Gaming | toggle: press `B` and `→` together. Lights only WASD (white), action keys and numbers (purple), and Space, Shift, Ctrl, Alt, Tab, Esc (dim); stays lit |

In the Mouse layer, the F-row changes colour for slow (coral), fast (gold) and
warp (chartreuse) speed. Holding one home row mod lights only that key, in its
full colour.

**Holding Magic**: only its active keys light up.

| Colour | Keys | Does |
| --- | --- | --- |
| Live status | `Bksp`, `Delete`, `Shift`, `Control` (left thumb) | Bluetooth device 1-4 |
| Live status | `Alt` (left thumb, lower row, outer) | USB |
| Red | `F1`, `F10` | Clear this / all Bluetooth pairings |
| Orange | `Esc`, `'` | Bootloader (flash mode) |
| Yellow | `` ` ``, `PgUp` | Restart |
| Cyan | `Q`, `A` | Fade speed faster / slower (how quickly layer lights fade out), also the animation speed |
| Purple | `W`-`T`, `S`-`G` | Lighting controls: saturation, hue, brightness, on/off, effect |
| White | `=`, `1`, `Layer` (left thumb) | Switch to QWERTY, Dvorak, Factory |

The Bluetooth and USB keys show each connection's state while Magic is held:

| Colour | Bluetooth key | USB key |
| --- | --- | --- |
| White | Connected, and typing goes here | Connected, and typing goes here |
| Green | Connected, but typing goes elsewhere | Connected, but typing goes elsewhere |
| Red | Paired, not connected | Power only: the cable or port carries no data |
| Dim purple | Empty | No cable |
| Blinking blue | Selected and empty: waiting to pair | |

Selecting USB only sets a preference. While USB carries no data the keyboard
types over the selected Bluetooth device, and the USB key shows red or dim
purple, never white. The colours and blink speed are `output_status` in
`config/lighting.json`; the code is `modules/underglow-output`.

Tapping Magic (not holding) shows MoErgo's status display for a few seconds:
battery, Bluetooth and USB connection, and the active layers.

The lights also turn off after 30 seconds idle. To change any of
this, edit `config/lighting.json` and run `task lighting`, which rewrites the
`underglow-layer` section of the keymap.

## On the Mac

The left half reports to the Mac over USB or Bluetooth:

- **Both batteries.** macOS shows the left battery; the right half's battery is
  sent as a second battery (`CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_PROXY`).
- **Sketchybar.** `modules/host-status` sends a raw HID report (marker `0xF5`)
  on every layer, battery or halves-link change. The `glove80` sketchybar item
  in the dotfiles shows only warnings from it: yellow with the level when a half
  is at 20% or below, and red when the halves have been apart for 15 seconds.
  Otherwise it stays hidden. Report layout: marker, version, layer bitmask
  (4 bytes), left %, right %, linked flag, top layer index, layer name.
- **KeyPeek.** The on-screen layer overlay
  ([srwi/keypeek](https://github.com/srwi/keypeek), built from source by the
  dotfiles) gets the active layer and pressed keys from
  `zmk-keypeek-layer-notifier` over the same raw HID channel, and reads the
  keymap through ZMK Studio (USB serial or Bluetooth). Studio locking is off so
  KeyPeek connects without an unlock key. Don't save changes from Studio or
  KeyPeek's key editor: they override `config/glove80.keymap` until the
  keyboard's settings are reset. In KeyPeek's settings pick
  `Glove80 Left [/dev/cu.usbmodem…]` and Connect; it doesn't remember the
  device between launches.

Two things about Studio are specific to this keymap's size:

- `CONFIG_ZMK_BEHAVIOR_LOCAL_ID_TYPE_CRC16=y` is required. By default Studio
  saves one settings entry per behaviour; with about 460 behaviours that fills
  the left half's 32 KB settings storage and the right half stops linking.
  Three pairs of behaviour names share a hash, so KeyPeek may mislabel those
  keys; typing is unaffected.
- The keyboard takes about 3 seconds to send the 17 KB keymap. The `keypeek`
  formula in the Homebrew tap raises KeyPeek's 3-second limit to 15.

Only the left half talks to the Mac, so all of this needs only the left half
flashed.

## Patches

`task build` applies every `patches/*.patch` to the ZMK source first.

- `0001-usb-no-sof.patch` stops the left half dropping off USB until the cable
  is replugged, while Bluetooth keeps working. MoErgo's firmware turns on USB
  start-of-frame events, which ZMK doesn't use; when the processor is busy for
  about 32 ms the USB driver switches USB off and never back on. ZMK removed the
  setting in [zmkfirmware/zmk#3070](https://github.com/zmkfirmware/zmk/pull/3070).
  Drop the patch once MoErgo's firmware includes that change. Only the left half
  uses USB, so only the left half needs flashing for it.

## Firmware updates

`task firmware:check` compares what we build with what MoErgo's editor
offers. To go back to the stable release, set `ZMK_REPO` to
`https://github.com/moergo-sc/zmk` and `ZMK_REF` to its tag (e.g. `v26.09`) in
`Taskfile.yml`, and remove the two `RGB` lines from `config/glove80.conf`.
