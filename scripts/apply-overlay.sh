#!/bin/sh
# Copy the overlay (modified/new files) onto a fcitx5-android checkout.
# Usage: scripts/apply-overlay.sh /path/to/fcitx5-android
set -e
DST="$1"
[ -n "$DST" ] || { echo "Usage: $0 /path/to/fcitx5-android"; exit 1; }
[ -f "$DST/settings.gradle.kts" ] || { echo "ERROR: not a fcitx5-android checkout"; exit 1; }
[ -d "$DST/plugin/chewing/src/main/cpp/fcitx5-chewing/src" ] || { echo "ERROR: run: git submodule update --init --recursive"; exit 1; }
[ -d "$DST/plugin/anthy/src/main/cpp/fcitx5-anthy/src" ] || { echo "ERROR: run: git submodule update --init --recursive"; exit 1; }
SRC="$(cd "$(dirname "$0")/.." && pwd)/overlay"
cp -R "$SRC"/. "$DST"/
echo "Done. Overlay applied to $DST"
