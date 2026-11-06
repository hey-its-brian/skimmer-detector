#!/bin/sh
# Make preview images of the simple-mode screens on a PC. No hardware is necessary.
#   1. Build the firmware one time (pio run). This downloads the GFX library into .pio/.
#   2. Run this script from the repository root:  sh tools/preview/run.sh
#   3. Open tools/preview/out/screens.png
set -e
cd "$(dirname "$0")/../.."
mkdir -p tools/preview/out
FONT=$(find .pio/libdeps -name glcdfont.c | head -1)
[ -n "$FONT" ] || { echo "glcdfont.c not found. Run 'pio run' first."; exit 1; }
python3 tools/preview/sheet.py font "$FONT" tools/preview/out/glcdfont_data.h
c++ -std=c++17 -O1 -w -Itools/preview/out -Itools/preview/shim -Isrc tools/preview/preview.cpp -o tools/preview/out/preview
tools/preview/out/preview tools/preview/out
python3 tools/preview/sheet.py sheet tools/preview/out tools/preview/out/screens.png
echo "Wrote tools/preview/out/screens.png"
