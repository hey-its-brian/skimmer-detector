#!/bin/sh
# Make preview images of the simple-mode screens on a PC. No hardware is necessary.
#   1. Build the firmware one time (pio run). This downloads the GFX library into .pio/.
#   2. Run this script from the repository root:  sh tools/preview/run.sh
#   3. Open tools/preview/out/screens.png (single colour) and screens-2tone.png (yellow/blue panel)
set -e
cd "$(dirname "$0")/../.."
mkdir -p tools/preview/out
FONT=$(find .pio/libdeps -name glcdfont.c 2>/dev/null | head -1)
[ -f tools/preview/out/glcdfont_data.h ] && FONT=${FONT:-have}
[ -n "$FONT" ] || { echo "glcdfont.c not found. Run 'pio run' first."; exit 1; }
[ "$FONT" = have ] || python3 tools/preview/sheet.py font "$FONT" tools/preview/out/glcdfont_data.h
c++ -std=c++17 -O1 -w -Itools/preview/out -Itools/preview/shim -Isrc tools/preview/preview.cpp -o tools/preview/out/preview
c++ -std=c++17 -O1 -w -DOLED_TWO_TONE -Itools/preview/out -Itools/preview/shim -Isrc tools/preview/preview.cpp -o tools/preview/out/preview-2tone
mkdir -p tools/preview/out/2tone
tools/preview/out/preview tools/preview/out
tools/preview/out/preview-2tone tools/preview/out/2tone
python3 tools/preview/sheet.py sheet tools/preview/out tools/preview/out/screens.png
python3 tools/preview/sheet.py sheet tools/preview/out/2tone tools/preview/out/screens-2tone.png twotone
echo "Wrote tools/preview/out/screens.png and tools/preview/out/screens-2tone.png"
