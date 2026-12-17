#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""NightClaw's site assets, made by the firmware itself at the commit the site is for (the commit the installer
installs); tools/make_nightclaw_site.py calls make() with a worktree of that commit. Into OUT_DIR, in the site's layout:

  guide/img/*.png  the guide's screens: shots.amb on the host simulator (host/amb_host.c), 240 x 240 shown at 2x
                   with hard pixels
  art/jungle.jpg   the title art (docs/assets/nightclaw-jungle.png), 900 px

  python3 web/nightclaw/site/make_assets.py COMMIT OUT_DIR     (alone, to look at them)

Needs a C compiler and Python with Pillow. A few seconds.
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
SRC = HERE.parents[2]


def run(*cmd, **kw):
    return subprocess.run(cmd, check=True, **kw)


def make(tree, full, out):
    """tree: a checkout of commit full; out: the site folder (guide/img and art are replaced)."""
    tree, out = Path(tree), Path(out)
    run("sh", "host/build_host.sh", cwd=tree, capture_output=True)
    host = tree / "build" / "host" / "amb_host"
    shots = sorted(l.split()[1] for l in (HERE / "shots.amb").read_text().splitlines() if l.startswith("shot "))
    gdir, art = out / "guide" / "img", out / "art"
    for d in (gdir, art):
        shutil.rmtree(d, ignore_errors=True)
        d.mkdir(parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        got = subprocess.run([str(host), str(HERE / "shots.amb"), str(tmp)], capture_output=True, text=True)
        if got.returncode or "cannot" in got.stdout:
            raise SystemExit("shots.amb: " + got.stdout + got.stderr)
        for name in shots:
            Image.open(tmp / name).convert("RGB").resize((480, 480), Image.NEAREST).save(gdir / name)
    Image.open(tree / "docs" / "assets" / "nightclaw-jungle.png").convert("RGB") \
        .resize((900, 900), Image.LANCZOS).save(art / "jungle.jpg", quality=86)
    return {"screens": [Path(n).stem for n in shots]}


def main(commit, out):
    full = subprocess.run(["git", "-C", str(SRC), "rev-parse", "--verify", commit + "^{commit}"], check=True,
                          capture_output=True, text=True).stdout.strip()
    with tempfile.TemporaryDirectory() as tmp:
        tree = Path(tmp) / "fw"
        run("git", "-C", str(SRC), "worktree", "add", "--detach", str(tree), full, capture_output=True)
        try:
            made = make(tree, full, out)
        finally:
            run("git", "-C", str(SRC), "worktree", "remove", "--force", str(tree), capture_output=True)
    print(f"assets for {full[:7]}: {len(made['screens'])} screens, in {out}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
