#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make NightClaw's online installer site (a GitHub Pages site in its own public repository):

  index.html                  the web installer (web/nightclaw_install.html, with fm1pkg.js, fm1ota.js and the
                              package's metadata inlined; Chrome or Edge, Web MIDI)
  firmware/nightclaw-FM-1_942-SHORT.fwsc   the package the installer writes; also the download
  firmware/SHA256SUMS         its SHA-256
  source/nightclaw-SHORT-source.tar.gz     the complete corresponding source of the package (git archive of COMMIT),
                              as GPL-3.0 requires of anyone distributing the firmware
  LICENSE.txt, LICENSING.md, TAIKO-ATTRIBUTION.txt   from COMMIT
  assets/                     the page's typefaces and their licences (assets/fonts)
  README.md, .nojekyll

  tools/make_nightclaw_install.py PACKAGE COMMIT OUT_DIR

PACKAGE must be the build of COMMIT (the RESULT on the output branch says which commit a package is); COMMIT must
be present in this checkout (git fetch --depth 1 origin COMMIT). Everything in OUT_DIR except .git is replaced:
OUT_DIR is a checkout of the installer repository, which holds only this generated site.
"""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "web"))
from make_site import product_of, strip_module  # noqa: E402  (Felucca's: the package format)

PRODUCT = "FM-1_942"
FONTS = ("Clayborn.ttf", "Clayborn-LICENSE.txt", "BarlowSemiCondensed-Medium.ttf", "BarlowSemiCondensed-Bold.ttf",
         "Barlow-OFL.txt")

README = """# NightClaw FM-1 installer

The online installer for NightClaw, the dinosynth firmware for the M-VAVE FM-1:
open the site in Chrome or Edge with the FM-1 connected by USB and press Install.

This repository holds only the generated site. It is made by `tools/make_nightclaw_install.py` in the NightClaw
source; it is replaced as a whole each time.

- Firmware: `firmware/__PKG__` (product __PRODUCT__), built from source commit `__COMMIT__`.
  SHA-256 `__SHA__`.
- Complete corresponding source: `source/__TAR__`.
- NightClaw is free software under the GNU General Public License, version 3 only: `LICENSE.txt`, `LICENSING.md`.
  Taiko samples: CC BY-SA 4.0, `TAIKO-ATTRIBUTION.txt`. Fonts: SIL OFL 1.1, `assets/`.
"""


def git(*args, **kw):
    return subprocess.run(["git", "-C", str(SRC), *args], check=True, capture_output=True, **kw).stdout


def main(pkg, commit, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if product != PRODUCT:
        raise SystemExit(f"{pkg}: identity {product!r}, not NightClaw's {PRODUCT}")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    try:
        full = git("rev-parse", "--verify", commit + "^{commit}", text=True).strip()
    except subprocess.CalledProcessError:
        raise SystemExit(f"commit {commit} is not in this checkout: git fetch --depth 1 origin {commit}")
    short = full[:7]
    sha = hashlib.sha256(raw).hexdigest()
    name, tar = f"nightclaw-{PRODUCT}-{short}.fwsc", f"nightclaw-{short}-source.tar.gz"

    out.mkdir(parents=True, exist_ok=True)
    for old in out.iterdir():                     # the repository holds only this site
        if old.name == ".git":
            continue
        shutil.rmtree(old) if old.is_dir() and not old.is_symlink() else old.unlink()
    for d in ("firmware", "source", "assets"):
        (out / d).mkdir()

    shutil.copy(pkg, out / "firmware" / name)
    (out / "firmware" / "SHA256SUMS").write_text(f"{sha}  {name}\n", encoding="utf-8")
    git("archive", "--format=tar.gz", f"--prefix=nightclaw-{short}/", "-o", str((out / "source" / tar).resolve()), full)
    for src, dst in (("LICENSE", "LICENSE.txt"), ("LICENSING.md", "LICENSING.md"),
                     ("tools/research/taiko-bank-05/ATTRIBUTION.md", "TAIKO-ATTRIBUTION.txt")):
        (out / dst).write_bytes(git("show", f"{full}:{src}"))
    for f in FONTS:
        shutil.copy(SRC / "assets" / "fonts" / f, out / "assets" / f)

    page = (SRC / "web" / "nightclaw_install.html").read_text(encoding="utf-8")
    lib = strip_module((SRC / "web" / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((SRC / "web" / "fm1ota.js").read_text(encoding="utf-8"))
    meta = json.dumps({"version": short, "commit": full, "product": product, "sha256": sha,
                       "pkg": "firmware/" + name, "source": "source/" + tar})
    for mark in ("/*LIB*/", "/*META*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"nightclaw_install.html must contain {mark} once")
    page = page.replace("/*LIB*/", lib).replace("/*META*/", meta)
    (out / "index.html").write_text(page, encoding="utf-8")

    (out / "README.md").write_text(README.replace("__PKG__", name).replace("__PRODUCT__", product)
                                   .replace("__COMMIT__", full).replace("__SHA__", sha).replace("__TAR__", tar),
                                   encoding="utf-8")
    (out / ".nojekyll").write_text("")
    print(f"site: {out}: index.html ({len(page)} B), firmware/{name} ({len(raw)} B, {product}, {sha}), "
          f"source/{tar} ({(out / 'source' / tar).stat().st_size} B)")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])
