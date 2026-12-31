#!/usr/bin/env bash
set -euo pipefail

# Build command:
# docker compose run --rm fw scripts/build.sh w-leverless

APP="${1:-w-leverless}"
BOARD="${BOARD:-nrf52833dk/nrf52833}"
# for pristine build, use -e flag: -e PRISTINE=always
PRISTINE="${PRISTINE:-auto}"

cd /workdir/ncs
west build -b "$BOARD" "/workspace/$APP" --build-dir /workdir/build --pristine "$PRISTINE"

mkdir -p /workspace/out
for d in "/workdir/build/$APP/zephyr" "/workdir/build/zephyr"; do
  if [ -f "$d/zephyr.hex" ]; then
    cp -v "$d/zephyr.hex" "$d/zephyr.elf" /workspace/out/
    exit 0
  fi
done
echo "No zephyr.hex found under /workdir/build" >&2
exit 1