#!/usr/bin/env bash
# Copy the firmware to each Glove80 half once it shows up in bootloader mode.
set -euo pipefail

firmware="${1:?usage: flash.sh FIRMWARE.uf2 [left|right|both]}"
which="${2:-both}"

flash_half() {
  local name="$1" volume="$2"
  echo "Connect the ${name} half over USB and put it in bootloader mode: hold Magic and" >&2
  echo "press the outermost home-row key on that half." >&2
  echo "Waiting for ${volume}..." >&2
  until [[ -d "/Volumes/${volume}" ]]; do sleep 1; done
  sleep 1
  # The half reboots as soon as the copy ends, so a write error at the very end is normal.
  cp -X "$firmware" "/Volumes/${volume}/" 2>/dev/null || true
  while [[ -d "/Volumes/${volume}" ]]; do sleep 1; done
  echo "✓ ${name} half flashed" >&2
}

case "$which" in
  left) flash_half left GLV80LHBOOT ;;
  right) flash_half right GLV80RHBOOT ;;
  both)
    flash_half left GLV80LHBOOT
    flash_half right GLV80RHBOOT
    ;;
  *) echo "unknown half: $which (use left, right or both)" >&2; exit 2 ;;
esac
