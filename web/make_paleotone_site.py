#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make PALEOTONE's site (GitHub Pages) for the FM-1 build:

  index.html                  the landing page (web/site/index.html)
  webapp/site.css             the landing page's and the guide's style (web/site/site.css)
  webapp/guide/               the user guide (web/site/guide.html), its screens in img/ (web/site/guide/*.png)
  webapp/emu/                 PALEOTONE in the browser: build/emu as web/emu/build.sh made it
  webapp/installer/index.html web/paleotone_install.html with fm1pkg.js, fm1ota.js and the package's metadata inlined
  webapp/editor/              the editor (web/editor.html, SLOOP's, which speaks to this firmware)
  webapp/art/                 the page art and screens (web/site/art), the demo song
  firmware/paleotone-fm1-VER.fwsc  the package (+ LICENSE, LICENSING.md, LICENSES/)

  web/make_paleotone_site.py build/felucca.fwsc VERSION OUT_DIR

Only these paths are written: OUT_DIR may be a checkout of the gh-pages branch with other pages in it.
"""
import base64
import hashlib
import json
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
import make_site  # noqa: E402  (the shared parts: strip_module, product_of, editor_files)

ONLINE = "https://fantasmoslam.github.io/Paleotone/"


def paleotone_editor(html):
    """SLOOP's editor (web/editor.html, shared with SLOOP Pro) as PALEOTONE's: the skull and the name in Clayborn in
    place of SLOOP's logo, Clayborn for the headings, the navigation and the buttons (the values stay in the device's
    Terminus), the credits, and PALEOTONE in the messages that name the firmware or its files. The colours are the
    STRATA interface's already (editor.html :root, gfx.c PALETTES[0]); the file formats and the protocol keep their names."""
    skull = base64.b64encode((ROOT / "web" / "site" / "art" / "skull.png").read_bytes()).decode()
    brand = ('<a class="brand pt" href="#sound" aria-label="PALEOTONE editor">'
             f'<img src="data:image/png;base64,{skull}" alt="">'
             '<b>PALEOTONE</b><span>editor</span></a>')
    css = ("""
  /* PALEOTONE (make_paleotone_site.py paleotone_editor): Clayborn (Frank Baranowski, SIL OFL 1.1), the typeface the
     FM-1's screen draws, from the browser version; online for the copy on a disk */
  @font-face { font-family: "Clayborn"; font-display: swap;
               src: url("../emu/fonts/Clayborn.ttf") format("truetype"), url("%swebapp/emu/fonts/Clayborn.ttf") format("truetype"); }
  .brand.pt { display: grid; grid-template-columns: auto; justify-items: start; gap: 4px; }
  .brand.pt img { width: 92px; height: auto; image-rendering: pixelated; }
  .brand.pt b { font: 34px/1 Clayborn, var(--font); letter-spacing: .05em; color: var(--t1); font-weight: normal; }
  .brand.pt span { font: 16px/1 Clayborn, var(--font); letter-spacing: .12em; text-transform: uppercase; color: var(--dim); padding: 0; }
  #pagetitle, h1, h2, h3, .navh, .tabs button, button.pri, .lvplay { font-family: Clayborn, var(--font); letter-spacing: .05em; }
  #pagetitle { font-size: 34px; text-transform: uppercase; }
  .navh { text-transform: uppercase; letter-spacing: .1em; }
  .tabs button { font-size: 17px; text-transform: uppercase; }
""" % ONLINE)
    steps = [
        (re.compile(r'<a class="brand" href="#sound" aria-label="SLOOP">.*?</a>', re.S), brand),
        (re.compile(r"(</style>)"), css.replace("\\", "\\\\") + r"\1"),
        (re.compile(r'<meta name="theme-color" content="#000000">'), '<meta name="theme-color" content="#0e0c0a">'),
        (re.compile(r"<footer>SLOOP, based on Felucca by Leo Kuroshita"),
         "<footer>PALEOTONE, built on SLOOP by isod89 and Felucca by Leo Kuroshita"),
    ]
    for pat, rep in steps:
        html, n = pat.subn(rep, html, count=1)
        if n != 1:
            raise SystemExit(f"editor.html: {pat.pattern[:60]} not found once; update make_paleotone_site.py paleotone_editor")
    # the messages: SLOOP as the firmware's or its files' name (not "SLOOP 2.5 or later", not SLOOP-THEME-1, not file formats)
    a, b = html.index("const TEXT = {"), html.index("\n};\nlet lang")
    texts, n = re.subn(r"SLOOP(?! ?\d)(?!-)(?! Pro)", "PALEOTONE", html[a:b])
    if n < 10:
        raise SystemExit(f"editor.html: {n} SLOOP names in TEXT; update make_paleotone_site.py paleotone_editor")
    for old, new in (('fontCredit: "フォント: Terminus（SIL OFL 1.1）"', 'fontCredit: "フォント: Clayborn（Frank Baranowski）、Terminus（SIL OFL 1.1）"'),
                     ('fontCredit: "Font: Terminus (SIL OFL 1.1)"', 'fontCredit: "Fonts: Clayborn by Frank Baranowski, Terminus (SIL OFL 1.1)"')):
        if texts.count(old) != 1:
            raise SystemExit(f"editor.html: {old} not found once; update make_paleotone_site.py paleotone_editor")
        texts = texts.replace(old, new)
    return html[:a] + texts + html[b:]


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = make_site.product_of(raw)
    if not re.fullmatch(r"FM-1_9\d{2,14}", product):
        raise SystemExit(f"{pkg}: identity {product!r} is not an FM-1 Felucca package (FM-1_9 and more digits)")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no Felucca update loader in it")
    emu = ROOT / "build" / "emu"
    if not (emu / "paleotone.wasm").exists():
        raise SystemExit("no build/emu/paleotone.wasm: run sh web/emu/build.sh first")
    vtag = re.sub(r"[^A-Za-z0-9.-]", "-", version)
    name = f"paleotone-fm1-{vtag}.fwsc"
    app, fw = out / "webapp", out / "firmware"
    inst, ed, art, guide = app / "installer", app / "editor", app / "art", app / "guide"
    for d in (inst, ed, art, guide / "img", fw):
        d.mkdir(parents=True, exist_ok=True)
    for old in list(fw.glob("felucca-*.fwsc")) + list(fw.glob("paleotone-*.fwsc")):   # one package: the current one
        old.unlink()
    shutil.copy(pkg, fw / name)
    for f in ("LICENSE", "LICENSING.md"):
        shutil.copy(ROOT / f, fw / f)
    if (fw / "LICENSES").exists():
        shutil.rmtree(fw / "LICENSES")
    shutil.copytree(ROOT / "LICENSES", fw / "LICENSES")
    names = sorted(f.name for f in (fw / "LICENSES").glob("*.txt"))
    (fw / "LICENSES" / "index.html").write_text(
        '<!doctype html><meta charset="utf-8"><title>Licences</title><h1>Licence texts</h1><ul>'
        + "".join(f'<li><a href="{n}">{n}</a></li>' for n in names)
        + '</ul><p><a href="../LICENSING.md">LICENSING.md</a> · <a href="../LICENSE">LICENSE (GPL-3.0)</a></p>\n',
        encoding="utf-8")

    html = (HERE / "paleotone_install.html").read_text(encoding="utf-8")
    lib = make_site.strip_module((HERE / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        make_site.strip_module((HERE / "fm1ota.js").read_text(encoding="utf-8"))
    meta = json.dumps({"version": version, "product": product, "pkg": "../../firmware/" + name,
                       "sha256": hashlib.sha256(raw).hexdigest()})
    for mark in ("/*LIB*/", "/*META*/", "<!--BANNER-->"):
        if html.count(mark) != 1:
            raise SystemExit(f"paleotone_install.html must contain {mark} once; update make_paleotone_site.py")
    banner = ""
    if "--preview" in sys.argv:                      # a build from a branch, before it is merged
        banner = ('<aside class="alpha" role="note"><b>Preview.</b> This page shows a branch under review, '
                  'not the published release.</aside>')
    html = html.replace("/*LIB*/", lib).replace("/*META*/", meta).replace("<!--BANNER-->", banner)
    dl = make_site.editor_files(ed, version, "PALEOTONE Editor", ONLINE, brand=paleotone_editor)
    if html.count('download="sloop-editor.html"') != 1:
        raise SystemExit('paleotone_install.html must link download="sloop-editor.html" once')
    (inst / "index.html").write_text(html.replace('download="sloop-editor.html"', dl), encoding="utf-8")

    for f in (ROOT / "web" / "site" / "art").iterdir():
        shutil.copy(f, art / f.name)
    if (app / "emu").exists():
        shutil.rmtree(app / "emu")
    shutil.copytree(emu, app / "emu")
    site = HERE / "site"
    shutil.copy(site / "site.css", app / "site.css")
    shutil.copy(site / "guide.html", guide / "index.html")
    for f in (site / "guide").glob("*.png"):
        shutil.copy(f, guide / "img" / f.name)
    home = (site / "index.html").read_text(encoding="utf-8")
    if home.count("<!--BANNER-->") != 1:
        raise SystemExit("web/site/index.html must contain <!--BANNER--> once")
    (out / "index.html").write_text(home.replace("<!--BANNER-->", banner), encoding="utf-8")
    (out / ".nojekyll").write_text("")
    print(f"site: {out}: index.html, webapp/guide, webapp/emu, webapp/installer ({len(html)} B), webapp/editor, firmware/{name} "
          f"({len(raw)} B, {product})")


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if a != "--preview"]
    if len(args) != 3:
        sys.exit(__doc__)
    main(*args)
