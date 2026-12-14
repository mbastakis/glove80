#!/usr/bin/env bash
# Save a Glove80 Layout Editor layout as config/layout.json.
set -euo pipefail

uuid="${1:?usage: pull-layout.sh LAYOUT_UUID}"
curl -fsS "https://my.moergo.com/api/glove80/layouts/v1/${uuid}/config" |
  python3 -c 'import json,sys; json.dump(json.load(sys.stdin), sys.stdout, indent=2, ensure_ascii=False); print()' \
    > config/layout.json
echo "✓ Saved layout ${uuid} to config/layout.json" >&2
echo "  The editor builds glove80.keymap in the browser: open the layout, choose" >&2
echo "  Export > .keymap ZMK Format > Copy to Clipboard, then run: task keymap:paste" >&2
