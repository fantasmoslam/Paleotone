#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""NightClaw's site assets, made by the firmware itself at the commit the site is for (the commit the installer
installs); tools/make_nightclaw_site.py calls make() with a worktree of that commit. Into OUT_DIR, in the site's layout:

  guide/img/*.png  the guide's screens: shots.amb on the host simulator (host/amb_host.c), 240 x 240 shown at 2x
                   with hard pixels
  audio/*.mp3      a minute of each of RAPTOR NIGHT and the six western scenes from switch-on, at the simulator's
                   MASTER (2048), no level change; a 3 s fade at the end; MP3 160 kbit/s (ffmpeg, libmp3lame)
  art/jungle.jpg   the title art (docs/assets/nightclaw-jungle.png), 900 px

  python3 web/nightclaw/site/make_assets.py COMMIT OUT_DIR     (alone, to look at them)

Needs a C compiler, Python with Pillow, ffmpeg. About 20 seconds (the seven recordings render in parallel).
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
SRC = HERE.parents[2]
# RAPTOR NIGHT and the six western scenes: (file, PRESETS detents from EXTINCTION, the name the firmware gives it)
SCENES = [("raptor-night", 2, "RAPTOR NIGHT"), ("bone-rider", 3, "BONE RIDER"), ("dust-trail", 5, "DUST TRAIL"),
          ("red-mesa", 8, "RED MESA"), ("fossil-pass", 12, "FOSSIL PASS"), ("high-frontier", 15, "HIGH FRONTIER"),
          ("night-rider", 17, "NIGHT RIDER")]
SECONDS = 60


def run(*cmd, **kw):
    return subprocess.run(cmd, check=True, **kw)


def make(tree, full, out):
    """tree: a checkout of commit full; out: the site folder (guide/img, audio and art are replaced)."""
    tree, out = Path(tree), Path(out)
    run("sh", "host/build_host.sh", cwd=tree, capture_output=True)
    host = tree / "build" / "host" / "amb_host"
    shots = sorted(l.split()[1] for l in (HERE / "shots.amb").read_text().splitlines() if l.startswith("shot "))
    gdir, adir, art = out / "guide" / "img", out / "audio", out / "art"
    for d in (gdir, adir, art):
        shutil.rmtree(d, ignore_errors=True)
        d.mkdir(parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        got = subprocess.run([str(host), str(HERE / "shots.amb"), str(tmp)], capture_output=True, text=True)
        if got.returncode or "cannot" in got.stdout:
            raise SystemExit("shots.amb: " + got.stdout + got.stderr)
        for name in shots:
            Image.open(tmp / name).convert("RGB").resize((480, 480), Image.NEAREST).save(gdir / name)
        procs = []
        for f, detents, name in SCENES:              # (one fresh switch-on each, in parallel)
            (tmp / f).mkdir()
            script = tmp / f / "rec.amb"
            script.write_text(f"wait 4000\nturn PRESET {detents} 0\nwait 50\nexpect piece {detents}\n"
                              f"wav {f}.wav\nwait {SECONDS * 1000 + 2000}\nwavstop\n")
            procs.append((f, subprocess.Popen([str(host), str(script), str(tmp / f)], stdout=subprocess.PIPE,
                                              stderr=subprocess.STDOUT, text=True)))
        for f, p in procs:
            log = p.communicate()[0]
            if p.returncode:
                raise SystemExit(f"{f}: {log}")
        for f, _, name in SCENES:
            run("ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", str(tmp / f / f"{f}.wav"),
                "-t", str(SECONDS), "-af", f"afade=t=out:st={SECONDS - 3}:d=3", "-c:a", "libmp3lame", "-b:a", "160k",
                "-id3v2_version", "3", "-metadata", f"title={name}", "-metadata", "artist=NightClaw",
                "-metadata", f"comment=NightClaw {full[:7]} for the M-VAVE FM-1, from switch-on, no edits",
                str(adir / f"{f}.mp3"))
    Image.open(tree / "docs" / "assets" / "nightclaw-jungle.png").convert("RGB") \
        .resize((900, 900), Image.LANCZOS).save(art / "jungle.jpg", quality=86)
    return {"screens": [Path(n).stem for n in shots], "scenes": [[f, n] for f, _, n in SCENES]}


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
    print(f"assets for {full[:7]}: {len(made['screens'])} screens, {len(made['scenes'])} recordings, in {out}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
