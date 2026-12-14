# Glove80

My Glove80 keymap: Sunaku's Glorious Engrammer v42-rc4, as set up in the
[Glove80 Layout Editor](https://my.moergo.com/glove80/#/layout/user/446f48b8-a21c-41dc-acec-89a60e99514b).
The firmware is built locally in Docker and flashed with one command.

## Files

| Path | What it is |
| --- | --- |
| `config/glove80.keymap` | The ZMK keymap the firmware is built from, exported from the editor |
| `config/glove80.conf` | Kconfig options (the editor's Advanced Configuration) |
| `config/layout.json` | The editor's own copy of the layout, to re-import it there |
| `config/default.nix` | Builds both halves and joins them into one `glove80.uf2` |
| `Dockerfile` | The toolchain: MoErgo's ZMK fork, pinned to the editor's firmware version |

## Build and flash

Needs Docker (Colima) and [go-task](https://taskfile.dev).

```sh
task build          # build/glove80.uf2
task flash          # build, then flash the left half, then the right
task flash -- left  # one half only
```

`task flash` waits for each half to appear as a USB drive. Connect the half
over USB, hold Magic and press the outermost home-row key on that half. It
reboots by itself when the copy ends.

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

To build with a newer firmware release, change `ZMK_REF` in `Taskfile.yml`.
It is a tag of [moergo-sc/zmk](https://github.com/moergo-sc/zmk), shown in the
editor under Settings > Firmware version.
