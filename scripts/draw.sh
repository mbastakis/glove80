#!/usr/bin/env bash
# Draw docs/layers/<layer>.svg for every layer with keymap-drawer, each key
# labelled with its printed keycap legend in the bottom corner.
set -euo pipefail

cfg=config/keymap-drawer.yaml
draw() { uvx --from keymap-drawer==0.23.0 keymap -c "$cfg" "$@"; }

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

draw parse -z config/glove80.keymap -o "$tmp/parsed.yaml"
uv run -q --with pyyaml python scripts/add-keycap-legends.py "$tmp/parsed.yaml" docs/layers/keymap.yaml

rm -f docs/layers/*.svg
draw draw docs/layers/keymap.yaml -o docs/layers/all.svg
layers=$(uv run -q --with pyyaml python -c 'import sys,yaml; print("\n".join(yaml.safe_load(open(sys.argv[1]))["layers"]))' docs/layers/keymap.yaml)
while IFS= read -r layer; do
  draw draw docs/layers/keymap.yaml -s "$layer" -o "docs/layers/${layer}.svg"
done <<<"$layers"
echo "✓ Drew $(wc -l <<<"$layers" | tr -d ' ') layers into docs/layers/" >&2
