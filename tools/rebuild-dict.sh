#!/bin/sh
# Rebuild tsi.dat / word.dat from dict-src (needs: cargo install chewing-cli --version 0.10.3 --locked)
# 由 dict-src 重新產生 tsi.dat / word.dat
set -e
cd "$(dirname "$0")/.."
OUT=overlay/lib/fcitx5/src/main/cpp/prebuilt/chewing-dict
chewing-cli init-database -k dict-src/tsi.src  "$OUT/tsi.dat"
chewing-cli init-database -k dict-src/word.src "$OUT/word.dat"
