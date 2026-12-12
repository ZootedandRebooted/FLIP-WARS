#!/bin/sh
# FLIP WARS standalone Knulli launcher, format 1. SPDX-License-Identifier: GPL-3.0-only
set -eu
base=/userdata/roms/ports/flip-wars
state=/userdata/system/flip-wars
cfg=/userdata/system/configs/flip-wars
saves=/userdata/saves/flip-wars
read -r current previous < "$base/active"
case "$current" in *[!0-9a-f]*|'') exit 2;; esac
test "${#current}" -eq 64
cd "$base/builds/$current"
mkdir -p "$saves" "$state" "$cfg"
if [ ! -f "$cfg/brick.cfg" ]; then cp content/brick.cfg "$cfg/brick.cfg"; fi
export TERM=linux SDL_NOMOUSE=1 XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/var/run}"
# Requests are consumed before launch. A normal session never uses the QA slot.
for mode in benchmark verify reload; do
    if [ -f "$state/qa/$mode.once" ]; then
        mv "$state/qa/$mode.once" "$state/qa/$mode.started"
        exec ./flipwars "--$mode" --data "$state" --config "$cfg/brick.cfg" >"$state/menu-$mode.log" 2>&1
    fi
done
case "${1:-}" in
 --verify|--reload) exec ./flipwars "$1" --data "$state" --config "$cfg/brick.cfg" ;;
 *) exec ./flipwars --data "$saves" --config "$cfg/brick.cfg" >"$state/play.log" 2>&1 ;;
esac
