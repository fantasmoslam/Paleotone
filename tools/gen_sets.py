#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""PALEOTONE's SETS: a whole band in one go (the sound browser's SETS, firmware/src/ui_browse.c). Each set is four
bars on all six tracks, a sound for each synth track and a drum kit, its tempo and its notes, written here from
NightClaw's phrase families (the NightClaw PC branch's desktop/phrases: the scenes' own families, each checked there
to share no run of seven notes with the music its model learned from) over a chord progression of the set's own.

  python3 tools/gen_sets.py PHRASES_DIR [OUT]      (OUT: firmware/src/paleo_sets.h)

PHRASES_DIR holds gen/<scene>-<part>.txt.gz (gen/31-lead.txt.gz ...). The output is committed: run this again only
to change the sets. The tracks: 1 the lead, 2 the accompaniment's line, 3 the bass, 4 the chords held (a pad),
5 a creature or the weather (sparse), 6 the drums (the families' hit kinds on the set's lanes)."""
import gzip
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCALES = {"ionian": [0, 2, 4, 5, 7, 9, 11], "dorian": [0, 2, 3, 5, 7, 9, 10], "phrygian": [0, 1, 3, 5, 7, 8, 10],
          "lydian": [0, 2, 4, 6, 7, 9, 11], "mixolydian": [0, 2, 4, 5, 7, 9, 10], "aeolian": [0, 2, 3, 5, 7, 8, 10],
          "harm_min": [0, 2, 3, 5, 7, 8, 11], "phryg_dom": [0, 1, 4, 5, 7, 8, 10]}
LANES = {"KICK": 0, "KICK 2": 1, "SNARE": 2, "CLAP": 3, "HAT": 4, "OPEN HAT": 5, "PEDAL": 6, "RIM": 7, "SNARE 2": 8,
         "LOW TOM": 9, "HI TOM": 10, "CRASH": 11, "RIDE": 12, "SHAKER": 13, "CONGA": 14, "COWBELL": 15}
LV_NORM, LV_GHOST, LV_SOFT, LV_HARD = 0, 1, 2, 3
STEPS = 64                                   # four bars of 1/16

# name (12 at most), scene (NightClaw's: its families), tempo, mode, key (MIDI pitch class), the chords (a scale
# degree a bar), the sounds of tracks 1..5 (kind, engine, name as ui.c BANK lists them), the drum kit (drums.c
# DRUM_KIT_NAMES), the hit kinds' lanes (B, g, h, t), track 5's notes (step, length, note), picks (the families'
# places among the most natural: lead, bass, accomp, drums, fill)
SETS = [
    dict(name="BOOT HILL", lvl=[120, 120, 114, 82, 101], scene=31, bpm=96, mode="harm_min", key=2, chords=[0, 3, 4, 0],
         snd=[("LEAD", "ENGI_FM6", "BUGLER"), ("PLUCK", "ENGI_PHYS", "BANJO"), ("BASS", "ENGI_FM6", "LA BREA"),
              ("PAD", "0", "BIG SKY"), ("FX", "ENGI_NOISE", "WHIRLWIND")],
         kit="RATTLEBONES", lanes=["KICK", "RIM", "COWBELL", "HI TOM"], t5=[(0, 32, 48), (32, 32, 50)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="BULLRING", lvl=[118, 115, 95, 81, 91], scene=32, bpm=136, mode="phryg_dom", key=4, chords=[3, 2, 1, 0],
         snd=[("LEAD", "0", "REVEILLE"), ("PLUCK", "ENGI_PHYS", "LULLABY"), ("BASS", "0", "BEDROCK"),
              ("PAD", "5", "VESPERS"), ("SAUR", "ENGI_SAURUS", "MENAGERIE")],
         kit="LATIN", lanes=["KICK", "CLAP", "SHAKER", "CONGA"], t5=[(30, 4, 37), (62, 2, 38)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="LONESOME", lvl=[102, 120, 105, 116, 95], scene=33, bpm=60, mode="ionian", key=7, chords=[0, 4, 5, 3],
         snd=[("LEAD", "0", "WHISTLER"), ("PLUCK", "ENGI_PHYS", "OXBOW"), ("BASS", "0", "BAYOU"),
              ("PAD", "ENGI_PHYS", "DRIFTER"), ("FX", "ENGI_SFX", "BLUE NORTHER")],
         kit="CHUCKWAGON", lanes=["KICK", "RIM", "SHAKER", "LOW TOM"], t5=[(0, 16, 48)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="POSSE RIDE", lvl=[100, 111, 115, 83, 105], scene=34, bpm=104, mode="harm_min", key=9, chords=[0, 5, 3, 4],
         snd=[("LEAD", "2", "CAVALRY"), ("PLUCK", "ENGI_FM6", "GUNSLINGER"), ("BASS", "6", "ANKYLO"),
              ("PAD", "0", "MAGNIFICENT"), ("FX", "ENGI_SFX", "FOOTFALL")],
         kit="SIEGE", lanes=["KICK", "SNARE", "COWBELL", "HI TOM"], t5=[(0, 1, 43), (16, 1, 43), (32, 1, 43), (48, 1, 43)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="QUICK DRAW", lvl=[113, 108, 114, 99, 120], scene=39, bpm=117, mode="phryg_dom", key=4, chords=[0, 1, 0, 6],
         snd=[("LEAD", "4", "SHEPHERD"), ("PLUCK", "ENGI_PHYS", "CARAVAN"), ("BASS", "ENGI_FM6", "IRON HORSE"),
              ("PAD", "ENGI_FM6", "SILVER MINE"), ("FX", "ENGI_NOISE", "SPUR JANGLE")],
         kit="JUNGLE BEAT", lanes=["KICK", "RIM", "HAT", "CONGA"], t5=[(14, 2, 60), (46, 2, 60)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="SUNDOWNER", lvl=[110, 94, 110, 95, 106], scene=41, bpm=96, mode="dorian", key=2, chords=[0, 3, 0, 6],
         snd=[("LEAD", "4", "SALOON"), ("KEYS", "4", "HONKY TONK"), ("BASS", "0", "SIX SHOOTER"),
              ("ORGAN", "7", "SAGEBRUSH"), ("FX", "ENGI_SFX", "CAMPFIRE")],
         kit="JAZZ", lanes=["KICK", "RIM", "RIDE", "LOW TOM"], t5=[(0, 64, 48)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="ASTEROID", lvl=[115, 76, 112, 112, 88], scene=0, bpm=60, mode="phrygian", key=2, chords=[0, 1, 0, 6],
         snd=[("LEAD", "ENGI_FM6", "TUSKER"), ("PAD", "5", "MONOLITH"), ("BASS", "ENGI_FM6", "SABERTOOTH"),
              ("PAD", "ENGI_PHYS", "SINKHOLE"), ("SAUR", "ENGI_SAURUS", "MENAGERIE")],
         kit="OBSIDIAN", lanes=["KICK", "LOW TOM", "SHAKER", "HI TOM"], t5=[(0, 6, 45), (24, 6, 50), (48, 4, 37)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="PROWLER", lvl=[102, 120, 95, 105, 101], scene=2, bpm=68, mode="phrygian", key=9, chords=[0, 6, 1, 0],
         snd=[("LEAD", "3", "WOLF WHISTLE"), ("PLUCK", "ENGI_PHYS", "RAINMAKER"), ("BASS", "0", "BEDROCK"),
              ("PAD", "8", "PETRIFIED"), ("SAUR", "ENGI_SAURUS", "MENAGERIE")],
         kit="JUNGLE BEAT", lanes=["KICK", "RIM", "SHAKER", "CONGA"], t5=[(4, 1, 38), (5, 2, 39), (36, 1, 38), (44, 3, 55)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="BIG TOOTH", lvl=[107, 92, 116, 88, 91], scene=3, bpm=124, mode="phrygian", key=4, chords=[0, 1, 6, 0],
         snd=[("LEAD", "6", "LIVE WIRE"), ("LEAD", "3", "ROBO RANGER"), ("BASS", "0", "RATTLESNAKE"),
              ("PAD", "6", "GONDWANA"), ("SAUR", "ENGI_SAURUS", "MENAGERIE")],
         kit="CHUCKWAGON", lanes=["KICK", "SNARE", "HAT", "HI TOM"], t5=[(0, 4, 37), (32, 3, 49)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="ICE AGE", lvl=[100, 120, 99, 98, 92], scene=10, bpm=60, mode="aeolian", key=0, chords=[0, 5, 2, 6],
         snd=[("PLUCK", "2", "QUARTZ"), ("PLUCK", "ENGI_PHYS", "THUMB PIANO"), ("BASS", "2", "UNDERTOW"),
              ("PAD", "ENGI_FM6", "WHITEOUT"), ("SAUR", "ENGI_SAURUS", "MENAGERIE")],
         kit="AMBIENT", lanes=["KICK", "RIM", "SHAKER", "LOW TOM"], t5=[(0, 8, 50), (40, 6, 54)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="WANDERLUST", lvl=[99, 101, 96, 81, 95], scene=22, bpm=120, mode="mixolydian", key=7, chords=[0, 6, 3, 0],
         snd=[("LEAD", "0", "ECHO CANYON"), ("PLUCK", "ENGI_PHYS", "WIND CHIMES"), ("BASS", "0", "STEGOSAURUS"),
              ("PAD", "6", "CONDOR"), ("SAUR", "ENGI_SAURUS", "MENAGERIE")],
         kit="JUNGLE BEAT", lanes=["KICK", "SNARE", "SHAKER", "CONGA"], t5=[(0, 6, 54), (32, 6, 36)],
         pick=[0, 0, 0, 0, 0]),
    dict(name="THUNDER RUN", lvl=[118, 113, 114, 82, 104], scene=23, bpm=132, mode="aeolian", key=5, chords=[0, 5, 6, 0],
         snd=[("LEAD", "6", "BRONTO"), ("LEAD", "2", "SIDEWINDER"), ("BASS", "ENGI_FM6", "LA BREA"),
              ("PAD", "0", "MAGNIFICENT"), ("FX", "ENGI_SFX", "THUNDERCLAP")],
         kit="SIEGE", lanes=["KICK", "SNARE", "HAT", "HI TOM"], t5=[(0, 8, 36)],
         pick=[0, 0, 0, 0, 0]),
]
# track 5's sounds play from C2 (36): the CALL KIT's creatures and SFX's keys (ui_input.c demo_fill's notes)

TOK = re.compile(r"^(r|-?\d+|[Bght])/(\d+)([.>~^,]*)$")


def families(path, part):
    """the families of a scene's part, in the file's order (the most natural first within each job): job -> list"""
    out, cur = {}, None
    with gzip.open(path, "rt") as f:
        for line in f:
            line = line.rstrip()
            if line.startswith("family "):
                cur = {"id": line.split()[1]}
                continue
            if cur is None or not line.startswith("  "):
                continue
            k, _, v = line.strip().partition(" ")
            v = v.strip()
            if k == "job":
                cur["job"] = v
                out.setdefault(v, []).append(cur)
            elif k in ("idea", "answer", "restrained", "intense", "short", "long"):
                cur[k] = [parse(t) for t in v.split()]
    return out


def parse(t):
    m = TOK.match(t)
    if not m:
        raise SystemExit(f"gen_sets: {t!r}: not a note")
    d, ln, marks = m.groups()
    return (d, int(ln), marks)


def span(form):
    return sum(ln for _, ln, _ in form)


def pitch(scale, key, base, deg):
    o, i = divmod(deg, 7)
    return base + key + 12 * o + scale[i]


def place(ev, form, t0, end, chords, scale, key, base, track, lo, hi, grid=1):
    """a pitched form from step t0 (to end at most) on track: events (track, step, len, note, vel)"""
    t = t0
    for d, ln, marks in form:
        if t >= end:
            break
        ln_s = ln * grid
        if d != "r":
            sound = ln_s // 2 if "." in marks else ln_s - 1 if "," in marks and ln_s > 1 else ln_s
            sound = max(1, min(sound, end - t))
            n = pitch(scale, key, base, chords[min(t // 16, 3)] + int(d))
            while n < lo:
                n += 12
            while n > hi:
                n -= 12
            ev.append((track, t, sound, n, 127 if ">" in marks else 96))
        t += ln_s
    return t


def pick(fam, jobs, k, fits):
    for j in jobs:
        ok = [f for f in fam.get(j, []) if fits(f)]
        if len(ok) > k:
            return ok[k]
    raise SystemExit(f"gen_sets: no family for {jobs}")


def bank():
    """ui.c BANK in its order: (kind, engine, name)"""
    rows = re.findall(r'\{BK_(\w+), (\w+), "([^"]+)"\}', (ROOT / "firmware/src/ui_bank.h").read_text())
    rows += re.findall(r'\{BK_(FX), (ENGI_SFX), "([^"]+)"\}', (ROOT / "firmware/src/ui.c").read_text())
    return rows


def kits():
    src = (ROOT / "firmware/src/drums.c").read_text()
    m = re.search(r"DRUM_KIT_NAMES\[\] = \{(.*?)\};", src, re.S)
    gen = (ROOT / "build/gen/felucca_drumkits.h").read_text()
    ds = re.search(r"#define DS_KIT_NAME_LIST (.*)", gen).group(1)
    return re.findall(r'"([^"]+)"', m.group(1).replace("DS_KIT_NAME_LIST", ds))


def one(s, phrases, rows, kitn):
    scale, key, ch = SCALES[s["mode"]], s["key"], s["chords"]
    sc = f"{s['scene']:02d}"
    fam = {p: families(phrases / f"gen/{sc}-{p}.txt.gz", p) for p in ("lead", "bass", "accomp", "drums")}
    ev = []
    k = s["pick"]
    lead = pick(fam["lead"], ["statement", "opening"], k[0], lambda f: 12 <= span(f["idea"]) <= 32 and
                len(f["idea"]) >= 5 and span(f["answer"]) <= 32)
    t = place(ev, lead["idea"], 0, 32, ch, scale, key, 60, 0, 55, 81)
    place(ev, lead["answer"], 32, 64, ch, scale, key, 60, 0, 55, 81)
    bass = pick(fam["bass"], ["statement", "opening"], k[1], lambda f: 16 <= span(f["idea"]) <= 32)
    for t0 in range(0, STEPS, span(bass["idea"])):
        place(ev, bass["idea"] if t0 < 32 else bass["answer"], t0, min(STEPS, t0 + span(bass["idea"])), ch, scale,
              key, 36, 2, 31, 55)
    acc = pick(fam["accomp"], ["statement", "continuation"], k[2], lambda f: 16 <= span(f["idea"]) <= 32)
    for t0 in range(0, STEPS, span(acc["idea"])):
        place(ev, acc["idea"] if t0 < 32 else acc["answer"], t0, min(STEPS, t0 + span(acc["idea"])), ch, scale,
              key, 48, 1, 48, 72)
    for b in range(4):                                     # track 4: the chord, held a bar
        for i in (0, 2, 4):
            n = pitch(scale, key, 48, ch[b] + i)
            ev.append((3, b * 16, 16, n if n >= 50 else n + 12, 80))
    for st, ln, n in s["t5"]:
        ev.append((4, st, ln, n, 96))
    groove = pick(fam["drums"], ["statement", "opening"], k[3], lambda f: span(f["idea"]) in (16, 32) and
                  len({d for d, _, _ in f["idea"]}) >= 2)
    fill = pick(fam["drums"], ["transition"], k[4], lambda f: span(f["idea"]) == 16)
    lane = dict(zip("Bght", (LANES[x] for x in s["lanes"])))
    drums = []
    for t0 in range(0, 48, span(groove["idea"])):
        form = groove["idea"] if t0 < 32 else groove["answer"]
        t = t0
        for d, ln, marks in form:
            if t >= 48:
                break
            if d != "r":
                drums.append((t, lane[d], LV_HARD if ">" in marks else LV_SOFT if d == "g" and ln <= 2 else LV_NORM))
            t += ln
    t = 48
    for d, ln, marks in fill["idea"]:
        if d != "r" and t < STEPS:
            drums.append((t, lane[d], LV_HARD if ">" in marks else LV_NORM))
        t += ln
    snd = []
    for r in s["snd"]:
        if r not in rows:
            raise SystemExit(f"gen_sets: {s['name']}: {r} is not in the PRESETS list")
        snd.append(rows.index(r))
    if s["kit"] not in kitn:
        raise SystemExit(f"gen_sets: {s['name']}: no kit {s['kit']}")
    return dict(name=s["name"], bpm=s["bpm"], kit=kitn.index(s["kit"]), snd=snd, lvl=s.get("lvl", [104] * 5),
                ev=sorted(ev, key=lambda e: (e[0], e[1])), drums=sorted(drums),
                src=[lead["id"], bass["id"], acc["id"], groove["id"], fill["id"]])


def main():
    phrases = Path(sys.argv[1])
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "firmware/src/paleo_sets.h"
    rows, kitn = bank(), kits()
    sets = [one(s, phrases, rows, kitn) for s in SETS]
    w = ["/* generated by tools/gen_sets.py from NightClaw's phrase families: PALEOTONE's SETS (ui_browse.c). Do not",
         " * edit: change the script and run it again. A set: its name, tempo, drum kit, the PRESETS list entries of",
         " * tracks 1..5, its notes (track, step, length, note, velocity) and its drum hits (step, lane, level). */",
         "#pragma once"]
    total = 0
    for i, s in enumerate(sets):
        w.append(f"/* {s['name']}: {', '.join(s['src'])} */")
        w.append(f"static const uint8_t PSET_EV{i}[][5] = {{")
        w.append("    " + ", ".join("{%d, %d, %d, %d, %d}" % e for e in s["ev"]) + "};")
        w.append(f"static const uint8_t PSET_DR{i}[][3] = {{")
        w.append("    " + ", ".join("{%d, %d, %d}" % d for d in s["drums"]) + "};")
        total += 5 * len(s["ev"]) + 3 * len(s["drums"])
    w.append("static const pset_t PSETS[] = {")
    for i, s in enumerate(sets):
        w.append('    {"%s", %d, %d, {%s}, {%s}, PSET_EV%d, PSET_DR%d, %d, %d},' %
                 (s["name"], s["bpm"], s["kit"], ", ".join(map(str, s["snd"])), ", ".join(map(str, s["lvl"])), i, i,
                  len(s["ev"]), len(s["drums"])))
    w.append("};")
    w.append("#define NPSETS (sizeof PSETS / sizeof PSETS[0])")
    out.write_text("\n".join(w) + "\n")
    print(f"sets: {len(sets)}, {total} B of notes -> {out}")


if __name__ == "__main__":
    main()
