#!/usr/bin/env bash
set -euo pipefail

APP="${1:-blinky}"
BOARD="${BOARD:-nrf52833dk/nrf52833}"

cd /workdir/ncs
west build -b "$BOARD" "/workspace/$APP" --build-dir /workdir/build --pristine auto

mkdir -p /workspace/out
for d in "/workdir/build/$APP/zephyr" "/workdir/build/zephyr"; do
  if [ -f "$d/zephyr.hex" ]; then
    cp -v "$d/zephyr.hex" "$d/zephyr.elf" /workspace/out/
    exit 0
  fi
done
echo "No zephyr.hex found under /workdir/build" >&2
exit 1