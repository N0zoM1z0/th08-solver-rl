#!/bin/sh
# Regenerates retail_host/th08_layout.h from the TH08 source reconstruction.
# Usage: retail_host/gen_layout.sh [reconstruction-dir]   (default: _reference/th08)
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
src=${1:-$root/_reference/th08}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 -I "$src/scripts/generate_i18n.py" -o "$tmp/i18n.hpp" --shift-jis "$src/config/i18n.csv"
g++ -m32 -std=gnu++98 -fpermissive -w \
    -DTH08_MODERN_PORT -DTH08_MODERN_LINUX -DWIN32_LEAN_AND_MEAN \
    -include "$src/src/modern/linux/linux_compat.hpp" \
    -I"$src/src/modern/linux/include" -I"$src/src" -I"$tmp" \
    "$root/retail_host/gen_layout.cpp" -o "$tmp/gen_layout"
"$tmp/gen_layout" > "$root/retail_host/th08_layout.h"
echo "wrote retail_host/th08_layout.h"
