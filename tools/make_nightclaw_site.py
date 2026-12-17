#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make NightClaw's site (a GitHub Pages site in its own public repository), all of it from one firmware commit, the
commit of the package the installer installs:

  index.html                  the landing page (web/nightclaw/site/index.html): what NightClaw is, a minute of seven
                              scenes, the three ways in
  guide/index.html, guide/img/   the guide (web/nightclaw/site/guide.html); its knob tables are the firmware's own
                              labels and help lines (COMMIT's firmware/src/app/ui.c), its instrument lists the
                              firmware's own (COMMIT's build), its screens drawn by the firmware (site/make_assets.py)
  play/                       the browser version: COMMIT's firmware in WebAssembly in the FM-1 panel
                              (web/nightclaw/build.sh), with Web MIDI, recording and saved-scene export
  install/index.html          the web installer (web/nightclaw_install.html, with fm1pkg.js, fm1ota.js and the
                              package's metadata inlined; Chrome or Edge, Web MIDI)
  audio/*.mp3, art/           the landing page's recordings and title art (site/make_assets.py)
  firmware/nightclaw-FM-1_942-SHORT.fwsc   the package the installer writes; also the download
  firmware/SHA256SUMS         its SHA-256
  source/nightclaw-SHORT-source.tar.gz     the complete corresponding source of the package (git archive of COMMIT),
                              as GPL-3.0 requires of anyone distributing the firmware
  site.css, assets/           the pages' style; the typefaces and their licences (assets/fonts)
  LICENSE.txt, LICENSING.md, TAIKO-ATTRIBUTION.txt   from COMMIT
  README.md, .nojekyll

  tools/make_nightclaw_site.py PACKAGE COMMIT OUT_DIR

PACKAGE must be the build of COMMIT (the RESULT on the output branch says which commit a package is); COMMIT must
be present in this checkout (git fetch --depth 1 origin COMMIT). Everything in OUT_DIR except .git is replaced:
OUT_DIR is a checkout of the installer repository, which holds only this generated site. The pages, the player's
adapter and recorder, and this script come from this checkout; the firmware, its screens, sounds and texts from
COMMIT. Needs Emscripten, a C compiler, Node, ffmpeg, Python with Pillow and fontTools. About a minute.
Check the result with: node tests/host/nightclaw_site_test.mjs OUT_DIR
"""
import hashlib
import html
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
SITE = SRC / "web" / "nightclaw" / "site"
sys.path.insert(0, str(SRC / "web"))
sys.path.insert(0, str(SITE))
from make_site import product_of, strip_module  # noqa: E402  (Felucca's: the package format)
import make_assets  # noqa: E402

PRODUCT = "FM-1_942"
FONTS = ("Clayborn.ttf", "Clayborn-LICENSE.txt", "BarlowSemiCondensed-Medium.ttf", "BarlowSemiCondensed-Bold.ttf",
         "Barlow-OFL.txt")

README = """# NightClaw FM-1

NightClaw, the dinosynth firmware for the M-VAVE FM-1: its site, with the browser version (`play/`), the guide
(`guide/`) and the online installer (`install/`: open it in Chrome or Edge with the FM-1 connected by USB and press
Install).

This repository holds only the generated site. It is made by `tools/make_nightclaw_site.py` in the NightClaw
source, all of it from one firmware commit; it is replaced as a whole each time.

- Firmware: `firmware/__PKG__` (product __PRODUCT__), built from source commit `__COMMIT__`.
  SHA-256 `__SHA__`. The browser version, the guide's screens and the recordings are the same commit.
- Complete corresponding source: `source/__TAR__`.
- NightClaw is free software under the GNU General Public License, version 3 only: `LICENSE.txt`, `LICENSING.md`.
  Taiko samples, and the recordings in `audio/`, which include them: CC BY-SA 4.0, `TAIKO-ATTRIBUTION.txt`.
  Fonts: SIL OFL 1.1, `assets/`. The browser version's MP3 and FLAC encoders: `play/licenses/`.
"""


def git(*args, **kw):
    return subprocess.run(["git", "-C", str(SRC), *args], check=True, capture_output=True, **kw).stdout


def c_strings(text):
    return [bytes(s, "utf-8").decode("unicode_escape") for s in re.findall(r'"((?:[^"\\]|\\.)*)"', text)]


def knob_texts(ui_c):
    """The firmware's page names, knob labels and knob help lines: {page name: [(label, help)] * 4}."""
    def block(name):
        m = re.search(r"\b" + name + r"\[NVIEWS\](?:\[4\])?\s*=\s*\{(.*?)\n?\};", ui_c, re.S)
        if not m:
            raise SystemExit(f"ui.c: no {name} table")
        return c_strings(re.sub(r"/\*.*?\*/", "", m.group(1), flags=re.S))
    names, labels, helps = block("VIEW_NAME"), block("KNOB_LABEL"), block("KNOB_HELP")
    if len(labels) != 4 * len(names) or len(helps) != 4 * len(names):
        raise SystemExit(f"ui.c: {len(names)} pages, {len(labels)} knob labels, {len(helps)} help lines")
    return {n: list(zip(labels[4 * i:4 * i + 4], helps[4 * i:4 * i + 4])) for i, n in enumerate(names)}


def knob_table(rows):
    body = "".join(f'<tr><td class="k{i + 1} nm">KNOB {i + 1}</td><td class="k{i + 1}">{html.escape(label)}</td>'
                   f"<td>{html.escape(help_)}</td></tr>\n" for i, (label, help_) in enumerate(rows))
    return ('<div class="tbl"><table class="knobs">\n<thead><tr><th>Knob</th><th>On screen</th>'
            "<th>What it does (the screen's help line)</th></tr></thead>\n<tbody>\n" + body + "</tbody></table></div>")


def fill_guide(page, knobs, voices):
    problems = []

    def knob(m):
        if m.group(1) not in knobs:
            problems.append(f"guide: no firmware page named {m.group(1)!r}")
            return m.group(0)
        return knob_table(knobs[m.group(1)])

    def voice(m):
        if m.group(1) not in voices:
            problems.append(f"guide: no Home track named {m.group(1)!r}")
            return m.group(0)
        return html.escape(", ".join(voices[m.group(1)]))
    page = re.sub(r"<!--knobs:([^>]+?)-->", knob, page)
    page = re.sub(r"@VOICES:([A-Z0-9 ]+)@", voice, page)
    return page, problems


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
    for d in ("firmware", "source", "assets", "guide", "install"):
        (out / d).mkdir()

    problems = []
    with tempfile.TemporaryDirectory() as tmp:
        tree = Path(tmp) / "fw"
        git("worktree", "add", "--detach", str(tree), full)
        try:
            subprocess.run(["sh", str(SRC / "web" / "nightclaw" / "build.sh"), str(tree), str(out / "play"), short],
                           check=True, capture_output=True)
            made = make_assets.make(tree, full, out)
            voices = json.loads(subprocess.run(["node", str(SITE / "voices.mjs"), str(out / "play" / "nightclaw.wasm")],
                                               check=True, capture_output=True, text=True).stdout)
            knobs = knob_texts((tree / "firmware" / "src" / "app" / "ui.c").read_text(encoding="utf-8"))
        finally:
            git("worktree", "remove", "--force", str(tree))

    shutil.copy(pkg, out / "firmware" / name)
    (out / "firmware" / "SHA256SUMS").write_text(f"{sha}  {name}\n", encoding="utf-8")
    git("archive", "--format=tar.gz", f"--prefix=nightclaw-{short}/", "-o", str((out / "source" / tar).resolve()), full)
    for src, dst in (("LICENSE", "LICENSE.txt"), ("LICENSING.md", "LICENSING.md"),
                     ("tools/research/taiko-bank-05/ATTRIBUTION.md", "TAIKO-ATTRIBUTION.txt")):
        (out / dst).write_bytes(git("show", f"{full}:{src}"))
    for f in FONTS:
        shutil.copy(SRC / "assets" / "fonts" / f, out / "assets" / f)
    shutil.copy(SITE / "site.css", out / "site.css")

    def version(text):
        return text.replace("@VERSION@", short)
    (out / "index.html").write_text(version((SITE / "index.html").read_text(encoding="utf-8")), encoding="utf-8")
    guide, missing = fill_guide(version((SITE / "guide.html").read_text(encoding="utf-8")), knobs, voices)
    problems += missing
    (out / "guide" / "index.html").write_text(guide, encoding="utf-8")

    page = (SRC / "web" / "nightclaw_install.html").read_text(encoding="utf-8")
    lib = strip_module((SRC / "web" / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((SRC / "web" / "fm1ota.js").read_text(encoding="utf-8"))
    meta = json.dumps({"version": short, "commit": full, "product": product, "sha256": sha,
                       "pkg": "../firmware/" + name, "source": "../source/" + tar})
    for mark in ("/*LIB*/", "/*META*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"nightclaw_install.html must contain {mark} once")
    page = page.replace("/*LIB*/", lib).replace("/*META*/", meta)
    (out / "install" / "index.html").write_text(page, encoding="utf-8")

    (out / "README.md").write_text(README.replace("__PKG__", name).replace("__PRODUCT__", product)
                                   .replace("__COMMIT__", full).replace("__SHA__", sha).replace("__TAR__", tar),
                                   encoding="utf-8")
    (out / ".nojekyll").write_text("")

    # every page: nothing left unfilled (all of them, in one pass)
    for f in sorted(out.rglob("*.html")):
        text = f.read_text(encoding="utf-8")
        for left in sorted(set(re.findall(r"@VERSION@|@VOICES:[^@]*@|<!--knobs:[^>]*-->", text))):
            problems.append(f"{f.relative_to(out)}: {left} not filled")
    if problems:
        raise SystemExit("\n".join(problems))
    print(f"site for {short}: {out}: firmware/{name} ({len(raw)} B, {product}, {sha}), source/{tar} "
          f"({(out / 'source' / tar).stat().st_size} B), play/, guide/ ({len(made['screens'])} screens), "
          f"{len(made['scenes'])} recordings")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])
