#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The PALEOTONE boot splash (the FM-1 build): the Dilophosaurus skull (assets/logo/paleotone-skull.png, made from the
owner's art by gen_paleotone_skull.py, already in the bone tones), recomposed for STRATA: the skull large in bone, the
PALEOTONE title in ochre Clayborn, PREHISTORIC SYNTH, the layers of rock under them, fossils in them: the whole 240 x 240 screen, in the format splash.c reads (SLOOP's names, SLOOP_SPLASH_*): 16 colours
(RGB565), RLE runs of (run - 1) << 4 | colour. The dark background is left unpainted, so the palette's background
shows through. The version is drawn into the art, small, in the bottom right corner.

  tools/gen_paleotone_splash.py OUT.h            firmware boot splash
  tools/gen_paleotone_splash.py --png OUT.png    a preview of what the screen shows (2x)
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

SKULL_ART = Path(__file__).resolve().parent.parent / "assets" / "logo" / "paleotone-skull.png"
W = H = 240
CLAYBORN = Path(__file__).resolve().parent.parent / "assets" / "fonts" / "Clayborn.ttf"
# STRATA (the redesign): the skull at the top, centred, as drawn (gen_paleotone_skull.py); the title in Clayborn, ochre, and the line
# under it in sandstone; under them the layers of rock the fossil came out of. The version, small, in the bottom
# right corner on the rock, bone with a black edge (the owner: no box; read from firmware/src/ui.c's FELUCCA_VERSION)
SKULL_Y = 6                                       # (100 high: down to y 105, over the title at 112)
TEXT = [("PALEOTONE", 44, 112, (246, 172, 62)), ("PREHISTORIC SYNTH", 18, 156, (172, 154, 128))]
STRATA_Y = 184                                    # the first layer's top
LAYERS = [(246, 172, 62), (122, 74, 42), (176, 122, 60), (84, 64, 48), (150, 128, 98), (60, 48, 38)]
UI_C = Path(__file__).resolve().parent.parent / "firmware" / "src" / "ui.c"
VERSION_SIZE, VERSION_MARGIN, VERSION_COL = 16, 5, (236, 224, 196)


def version():
    """ui.c's FELUCCA_VERSION without the name: PALEOTONE 2.8.5 -> 2.8.5"""
    import re
    m = re.search(r'#define FELUCCA_VERSION "(?:PALEOTONE )?([^"]+)"', UI_C.read_text())
    return m.group(1) if m else ""


def version_mark(im):
    """the version in the bottom right corner, a 1 px black edge round it so it reads on any layer"""
    text = version()
    if not text:
        return
    font = ImageFont.truetype(str(CLAYBORN), VERSION_SIZE)
    x0, y0, x1, y1 = font.getbbox(text)
    m = Image.new("L", (W, H), 0)
    ImageDraw.Draw(m).text((W - VERSION_MARGIN - (x1 - x0) - x0, H - VERSION_MARGIN - (y1 - y0) - y0), text,
                           font=font, fill=255)
    m = m.point(lambda v: 255 if v >= 128 else 0)
    from PIL import ImageFilter
    im.paste((0, 0, 0), (0, 0), m.filter(ImageFilter.MaxFilter(3)))
    im.paste(VERSION_COL, (0, 0), m)


def lettering(im):
    d = ImageDraw.Draw(im)
    for text, size, top, col in TEXT:
        font = ImageFont.truetype(str(CLAYBORN), size)
        x0, y0, x1, y1 = font.getbbox(text)
        m = Image.new("L", (W, H), 0)
        ImageDraw.Draw(m).text(((W - (x1 - x0)) // 2 - x0, top - y0), text, font=font, fill=255)
        im.paste(col, (0, 0), m.point(lambda v: 255 if v >= 128 else 0))
    return d


def strata(im):
    """the layers: wavy tops (two sines a layer), the first a thin ochre seam"""
    import math
    px = im.load()
    tops = [STRATA_Y, STRATA_Y + 4, STRATA_Y + 14, STRATA_Y + 25, STRATA_Y + 37, STRATA_Y + 47]
    for x in range(W):
        for k, (base, col) in enumerate(zip(tops, LAYERS)):
            y0 = base + round(2.2 * math.sin(x / 21 + k * 1.9) + 1.3 * math.sin(x / 7.5 + k * 0.7)) if k else base
            y1 = H
            for y in range(max(0, y0), y1):
                px[x, y] = col


# fossils in the layers: a thigh bone, vertebrae, two ammonites (the skull's bone:
# no new colour)
FOSSILS = [((12, 205), (242, 232, 212), ["BB.........BB", "BBBBBBBBBBBBB", "BBBBBBBBBBBBB", "BB.........BB"]),
           ((44, 222), (242, 232, 212), [".BBBBB..", "B.....B.", "B.BBB..B", "B.B..B.B", "B.B.BB.B", "B..B...B", ".B..BBB.", "..BB...."]),
           ((112, 218), (242, 232, 212), ["B.B.B.B.B.B..", "BBBBBBBBBBBBB", ".B.B.B.B.B.B."]),
           ((180, 207), (242, 232, 212), [".BBBBB..", "B.....B.", "B.BBB..B", "B.B..B.B", "B.B.BB.B", "B..B...B", ".B..BBB.", "..BB...."])]


def fossils(im):
    px = im.load()
    for (x0, y0), col, rows in FOSSILS:
        for y, r in enumerate(rows):
            for x, c in enumerate(r):
                if c == "B":
                    px[x0 + x, y0 + y] = col


def quantized():
    sk = Image.open(SKULL_ART).convert("RGB")
    im = Image.new("RGB", (W, H), (0, 0, 0))
    im.paste(sk, ((W - sk.width) // 2, SKULL_Y))
    lettering(im)
    strata(im)
    fossils(im)
    version_mark(im)
    return im.quantize(16, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)


def rgb565(c):
    r, g, b = c
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def splash_header(path):
    q = quantized()
    pal = (q.getpalette() + [0] * 48)[:48]
    cols = [tuple(pal[i:i + 3]) for i in range(0, 48, 3)]
    cols += [(0, 0, 0)] * (16 - len(cols))
    px = list(q.tobytes())
    blk = min(range(16), key=lambda k: sum(cols[k]))  # splash.c leaves colour 0 unpainted (the black canvas): black there
    if blk:
        cols[0], cols[blk] = cols[blk], cols[0]
        px = [blk if p == 0 else 0 if p == blk else p for p in px]
    rle = bytearray()
    i = 0
    while i < len(px):
        j = i
        while j < len(px) and px[j] == px[i] and j - i < 16:
            j += 1
        rle.append(((j - i - 1) << 4) | px[i])
        i = j
    L = ["/* generated by tools/gen_paleotone_splash.py: the PALEOTONE boot splash (splash.c reads SLOOP's names) */",
         "#pragma once", "#include <stdint.h>", "#define PALEOTONE_SPLASH_FULL 1",
         f"#define SLOOP_SPLASH_W {W}", f"#define SLOOP_SPLASH_H {H}",
         "static const uint16_t SLOOP_SPLASH_PAL[16] = {" + ", ".join(f"0x{rgb565(c):04X}" for c in cols) + "};",
         f"static const uint8_t SLOOP_SPLASH_RLE[{len(rle)}] = {{"]
    for k in range(0, len(rle), 24):
        L.append("    " + ", ".join(str(b) for b in rle[k:k + 24]) + ",")
    L.append("};")
    Path(path).write_text("\n".join(L) + "\n")
    print(f"logo: PALEOTONE splash {W}x{H}, {len(rle)} B RLE -> {path}")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--png":
        quantized().convert("RGB").resize((W * 2, H * 2), Image.NEAREST).save(sys.argv[2])
    elif len(sys.argv) == 2:
        splash_header(sys.argv[1])
    else:
        sys.exit(__doc__)
