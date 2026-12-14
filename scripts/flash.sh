#!/usr/bin/env bash
# Copy the firmware to each Glove80 half once it shows up in bootloader mode.
# The right half goes first: putting it in bootloader mode with Magic needs both
# halves on the same firmware, which stops being true once the left is flashed.
set -euo pipefail

firmware="${1:?usage: flash.sh FIRMWARE.uf2 [left|right|both]}"
which="${2:-both}"

flash_half() {
  local name="$1" volume="$2" keys="$3"
  echo >&2
  echo "Connect the ${name} half over USB and put it in bootloader mode:" >&2
  echo "  - with the keyboard on: hold Magic and press ${keys}" >&2
  echo "  - or: switch the ${name} half off, hold its C6R6 + C3R3 keys, switch it on" >&2
  echo "Waiting for ${volume}..." >&2
  until [[ -d "/Volumes/${volume}" ]]; do sleep 1; done
  sleep 1
  # The half reboots as soon as the copy ends, so a write error at the very end is normal.
  cp -X "$firmware" "/Volumes/${volume}/" 2>/dev/null || true
  while [[ -d "/Volumes/${volume}" ]]; do sleep 1; done
  echo "✓ ${name} half flashed" >&2
}

right() { flash_half right GLV80RHBOOT "the outermost right home-row key"; }
left() { flash_half left GLV80LHBOOT "the outermost left home-row key"; }

case "$which" in
  left) left ;;
  right) right ;;
  both)
    right
    left
    ;;
  *) echo "unknown half: $which (use left, right or both)" >&2; exit 2 ;;
esac
