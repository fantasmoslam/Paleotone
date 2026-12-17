#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The boot splash's skull: the owner's Dilophosaurus skull (assets/logo/paleotone-skull-art.png, 1536 x 1024) made
small and simple enough for the FM-1's 240 x 240 screen -> assets/logo/paleotone-skull.png (100 pixels high, in the
four STRATA bone tones that gen_paleotone_splash.py pastes as they are), and the same skull for the web pages and the
README (web/site/art/skull.png: 3x, the black see-through).

The art's fine detail (the stippled texture, the rows of tiny holes, the hairline seams) is below a pixel at this
size, so: the tones come from the art blurred wide (the texture goes, the light and shade stay), cut in three; black
is where at least 35 % of the art under a pixel is dark (the openings, the mouth, the bolder seams); the teeth (the
art's greyer pixels, with black on both sides) are the lightest bone, so each one reads; then two passes of a 3 x 3
majority filter take out the lone pixels left over. Run it again when the art changes (numpy; not the build).

  tools/gen_paleotone_skull.py
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

LOGO = Path(__file__).resolve().parent.parent / "assets" / "logo"
ART, OUT = LOGO / "paleotone-skull-art.png", LOGO / "paleotone-skull.png"
WEB = LOGO.parent.parent / "web" / "site" / "art" / "skull.png"
H = 100
BONE = [(0, 0, 0), (96, 80, 62), (172, 154, 128), (242, 232, 212)]   # STRATA's bone: black, shade, bone, highlight
DARK, BLACK_COVER = 50, 90         # an art pixel under DARK is dark; a screen pixel over 90/255 dark is black
TONES = (100, 150)                 # luminance of the blurred art: shade under 100, highlight from 150
BLUR = 7


def lum(a):
    return (a[..., 0] * 299 + a[..., 1] * 587 + a[..., 2] * 114) // 1000


def main():
    src = Image.open(ART).convert("RGB")
    a = np.asarray(src).astype(int)
    ys, xs = np.where(a.max(2) >= 60)
    src = src.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))
    a = np.asarray(src).astype(int)
    W = round(src.width * H / src.height)

    def down(mask):
        return np.asarray(Image.fromarray(mask.astype(np.uint8) * 255).resize((W, H), Image.BOX)).astype(int)

    blk = down(a.max(2) < DARK) > BLACK_COVER
    tone = lum(np.asarray(src.filter(ImageFilter.GaussianBlur(BLUR)).resize((W, H), Image.BOX)).astype(int))
    lvl = np.where(blk, 0, np.digitize(tone, (0,) + TONES))
    teeth = down((a[..., 2] > 0.55 * a[..., 0]) & (a[..., 0] > 70)) > 90
    left, right = np.zeros_like(blk), np.zeros_like(blk)
    for d in (1, 2, 3):
        left[:, d:] |= blk[:, :-d]
        right[:, :-d] |= blk[:, d:]
    teeth &= left & right & ~blk
    lvl = np.where(teeth, 3, lvl)
    for _ in range(2):
        p = np.pad(lvl, 1, mode="edge")
        cnt = np.zeros((4, H, W), int)
        for dy in range(3):
            for dx in range(3):
                n = p[dy:dy + H, dx:dx + W]
                for k in range(4):
                    cnt[k] += n == k
        keep = np.take_along_axis(cnt, lvl[None], 0)[0] >= 3
        lvl = np.where(keep | teeth, lvl, cnt.argmax(0))
    Image.fromarray(np.array(BONE, dtype=np.uint8)[lvl]).save(OUT)
    rgba = np.array([c + (0 if k == 0 else 255,) for k, c in enumerate(BONE)], dtype=np.uint8)[lvl]
    Image.fromarray(rgba, "RGBA").resize((W * 3, H * 3), Image.NEAREST).save(WEB)
    print(f"skull: {W} x {H} -> {OUT}, {WEB}")


if __name__ == "__main__":
    main()
