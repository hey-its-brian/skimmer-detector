#!/usr/bin/env python3
"""Helper for run.sh.
  sheet.py font  <glcdfont.c> <out.h>   copy the classic 5x7 font table into a plain header
  sheet.py sheet <dir> <out.png> [twotone]   join the PBM screens into one labelled image (needs Pillow);
                                             "twotone" tints rows 0-15 yellow like the yellow/blue panel
"""
import glob, os, re, sys

if sys.argv[1] == "font":
    src = open(sys.argv[2], errors="replace").read()
    body = src[src.index("{", src.index("font[]")) + 1:]
    body = body[:body.index("};")]
    body = re.sub(r"//[^\n]*", "", body)
    vals = re.findall(r"0x[0-9A-Fa-f]{2}", body)
    assert len(vals) >= 1275, len(vals)
    open(sys.argv[3], "w").write("// classic 5x7 font table copied from the Adafruit GFX library (BSD licence)\n"
                                 "static const unsigned char glcd_font[] = {" + ",".join(vals) + "};\n")
else:
    from PIL import Image, ImageDraw
    files = sorted(glob.glob(os.path.join(sys.argv[2], "*.pbm")))
    S, pad, lab, cols = 3, 16, 18, 3 if len(files) > 4 else 2
    rows = (len(files) + cols - 1) // cols
    sheet = Image.new("RGB", (pad + cols * (128 * S + pad), pad + rows * (64 * S + lab + pad)), (24, 24, 28))
    d = ImageDraw.Draw(sheet)
    for i, f in enumerate(files):
        im = Image.open(f).convert("L").point(lambda p: 255 - p).resize((128 * S, 64 * S), Image.NEAREST)
        x, y = pad + (i % cols) * (128 * S + pad), pad + (i // cols) * (64 * S + lab + pad)
        d.text((x, y), os.path.basename(f)[:-4].replace("_", " "), fill=(170, 170, 180))
        tile = Image.new("RGB", im.size, (6, 8, 12)); tile.paste(Image.new("RGB", im.size, (190, 225, 255)), mask=im)
        if len(sys.argv) > 4 and sys.argv[4] == "twotone":
            top = Image.new("RGB", (128 * S, 16 * S), (255, 205, 40)); tile.paste(top, (0, 0), mask=im.crop((0, 0, 128 * S, 16 * S)))
            ImageDraw.Draw(tile).line([(0, 16 * S - 1), (128 * S, 16 * S - 1)], fill=(40, 40, 46))
        sheet.paste(tile, (x, y + lab)); d.rectangle([x - 1, y + lab - 1, x + 128 * S, y + lab + 64 * S], outline=(70, 70, 80))
    sheet.save(sys.argv[3])
