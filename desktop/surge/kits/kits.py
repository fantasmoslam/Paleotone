"""(SPDX-License-Identifier: GPL-3.0-only) NightClaw PC's Surge kits (step 4, 21 November 2026): each drum one of the drum patches Surge comes with, its delays
and reverbs off (the space is NightClaw's), then made darker until its share above 2 kHz
is under its role's limit (the Tone: a Waveshaper's High Cut in a free global FX slot), shortened until it rings out within 1.5 s, and levelled 2 dB under the taiko recording that
plays the same hit kind. Writes "NightClaw Kits": a folder a kit, Low/Mid/High/Accent.fxp and kit.txt, and kits.txt.
From the repository's root, with Surge XT for this machine (drum.py: SURGE_DIR, DM):
  gcc -O2 -std=gnu99 -Idesktop -o build/host/dm desktop/surge/kits/dm.c desktop/vst_host.c -ldl -lm
  SURGE_DIR=<Surge's folder> python3 desktop/surge/kits/kits.py "desktop/surge/NightClaw Kits"
Surge's sounds have some chance in them, so levels come out within about 1 dB of the last run's."""
import os, sys, shutil
import drum

# the taiko's (dm taiko, Tone 45, Decay 45): each hit kind's RMS over its first 300 ms at its velocity; a kit 2 dB under
ROLE = ["low", "mid", "high", "accent"]
VEL = {"low": 113, "mid": 76, "high": 97, "accent": 88}
TARGET = {"low": -16.0, "mid": -23.3, "high": -21.1, "accent": -21.5}
HI_MAX = {"low": -18.0, "mid": -8.0, "high": -10.0, "accent": -10.0}    # (dB of it above 2 kHz)
TONE_MIN = 34.0                                  # (the Tone's low-pass no lower than 3.1 kHz: hats stay hats)
T40_MAX = 1500
PEAK_MAX = -3.0                                  # (no hit over -3 dBFS at its velocity: the taiko's loudest is -3.4)

def D(src, note=60, **ops):
    return dict(src=src, note=note, ops=ops)

KITS = [
    ("Taiko (Surge)", None, "The taiko made again in Surge: a big drum, two small ones, and a small one bending up.", [
        D("John Valentine/Percussion/Taiko Drum", 48),
        D("Jacky Ligon/Percussion/Membranophone 1", 60),
        D("Jacky Ligon/Percussion/Membranophone 3", 64),
        D("Jacky Ligon/Percussion/Membranophone 1", 62, bend=(5, 70))]),
    ("Wagon Train", "TRAIN", "A soft kick, brushes chugging, an old snare, a cowbell.", [
        D("Cybersoda/Drums/Old Kick", 55),
        D("Aleksey Zhehanov/Drums/Brush Snare", 60),
        D("Cybersoda/Drums/Old Snare", 60),
        D("John Valentine/Percussion/Cowbell", 55)]),
    ("Gallop Toms", "GALOP", "Floor tom, two rack toms and a deep one: a herd of toms.", [
        D("LinnStrument MPE/Percussion/Long Decay Toms", 45),
        D("Slowboat/Drums/Toms 1", 57),
        D("Slowboat/Drums/Toms 2", 64),
        D("Aleksey Zhehanov/Drums/Tom", 52)]),
    ("Spaghetti Western", "MARCH", "Timpani, sticks, an anvil-like clank and a bell ping.", [
        D("John Valentine/Percussion/Timpani", 43),
        D("John Valentine/Percussion/Claves (Sticks)", 55),
        D("Rare Earth/Percussion/Household Metallic", 55),
        D("Lopyt/Drums/Ride Bell", 55)]),
    ("Saloon", "TWOSTEP", "A felt kick, soft hats, a snare and a rim click.", [
        D("Cybersoda/Drums/Acoustic Kick", 57),
        D("Kinsey Dulcet/Percussion/Tasty Hats", 60),
        D("Aleksey Zhehanov/Drums/Snare Drum", 60),
        D("Rare Earth/Percussion/Simple Stick", 57)]),
    ("Campfire", "QUAKE", "A box drum thump, a shaker, a hand drum and wood.", [
        D("Rare Earth/Percussion/Thump Conga", 48),
        D("Emu/Drums/Egg Shaker", 57),
        D("Slowboat/Percussion/Djembeish 1", 60),
        D("Altenberg/Percussion/Tuned Wood", 55)]),
    ("Tumbleweed", "TRES", "A soft body kick, an egg shaker, wood and a small skin drum: sparse and dusty.", [
        D("Psiome Send Sound/Percussion/Kick Body Model", 48),
        D("Emu/Drums/Egg Shaker", 60),
        D("Aleksey Zhehanov/Drums/Wood Percussion", 57),
        D("Jacky Ligon/Percussion/Membranophone 3", 57)]),
    ("War Drums", "WAR2", "An orchestral bass drum, a low tom, deep toms and a big drum.", [
        D("John Valentine/Percussion/Orchestral Bass Drum", 43),
        D("Malfunction/Drums/Tom 2", 50),
        D("Kinsey Dulcet/Percussion/Toms With Deep Secrets", 55),
        D("Lopyt/Drums/Big Drum", 45)]),
    ("50s Rock", "BACKBEAT", "A kick, a closed hat, a snare and a tom, played as a room kit.", [
        D("Cybersoda/Drums/Classic Kick", 60),
        D("Cybersoda/Drums/Acoustic HiHat", 60),
        D("Cybersoda/Drums/Acoustic Snare", 60),
        D("Cybersoda/Drums/Acoustic Tom", 57)]),
    ("Rockabilly", "SHUFFLE", "A room kick, a tight hat, a room snare and a slap.", [
        D("Emu/Drums/Kick Room 2", 60),
        D("Lopyt/Drums/Realistic Closed Hat", 60),
        D("Emu/Drums/Snare Room 1", 60),
        D("Rare Earth/Percussion/Simple Click", 55)]),
    ("Surf", "RAIN", "A round kick, a ride, a dry snare and a tom-tom.", [
        D("Slowboat/Drums/Kick Analog 2", 60),
        D("Cybersoda/Drums/Acoustic Ride", 60, decay=0.5),
        D("Malfunction/Drums/Snare Dry", 60),
        D("Malfunction/Drums/Tom Tom", 55)]),
    ("Garage", "STOMP", "A wrecked kick, a cheap hat, a heavy snare and a trashy crash.", [
        D("Cybersoda/Drums/Destroyed Kick", 60),
        D("Cybersoda/Drums/Cheap Hat", 60),
        D("Lopyt/Drums/Heavy Snare 1", 60),
        D("Lopyt/Drums/Trashy Crash Cymbal", 60, decay=0.5)]),
    ("Thunder", "QUAKE", "A long low boom, deep toms and a gong.", [
        D("Altenberg/Drums/Kick 4", 40, t40=2500),
        D("LinnStrument MPE/Percussion/Long Decay Toms", 38, t40=2500),
        D("Kinsey Dulcet/Percussion/Toms With Deep Secrets", 48),
        D("Malfunction/Drums/Gong", 43, t40=2500)]),
    ("Stone", "WAR", "Dull thuds and taps, like stone on stone.", [
        D("Rare Earth/Percussion/Thump Kick", 43),
        D("Rare Earth/Percussion/Simple Click", 48),
        D("Altenberg/Percussion/Tuned Wood", 45),
        D("Malfunction/Drums/Inharmonic Attack 1", 48)]),
    ("Bone", "TALK", "Dry clicks and clacks: sticks, wood and a stick bending.", [
        D("Psiome Send Sound/Percussion/Kick Solar", 55),
        D("John Valentine/Percussion/Claves (Sticks)", 50),
        D("Aleksey Zhehanov/Drums/Wood Percussion", 52),
        D("Rare Earth/Percussion/Simple Stick", 50, bend=(4, 60))]),
    ("Tribal", "HUNT", "A low hand drum, a djembe, bongos and a dunun with its bell.", [
        D("Slowboat/Percussion/Tribe", 45),
        D("Slowboat/Percussion/Djembeish 2", 60),
        D("John Valentine/Percussion/Bongo", 60),
        D("Jacky Ligon/Percussion/Dunun With Bell", 55)]),
    ("Machine", "SPIRAL", "A metal kick, phase noise, a noise snare and metal hits.", [
        D("Lopyt/Drums/Metal Kick", 60),
        D("TNMG/Drums/Hi-Hat - Phase Noise", 60),
        D("Luna/Drums/Noise Snare 2", 60),
        D("Psiome Send Sound/Percussion/Metal Percussion", 55)]),
]

def build(spec, role, path, name, log):
    ops = spec["ops"]
    cut, dec = ops.get("tone", 70.0), ops.get("decay", 1.0)
    for attempt in range(16):
        p = drum.Patch(spec["src"]).dry()
        slot = p.tone_fx(cut)
        if dec != 1.0:
            p.decay(dec)
        if "bend" in ops:
            p.bend(*ops["bend"])
        p.write(path, name)
        m = drum.measure(path, spec["note"], VEL[role])
        if m["hi"] > HI_MAX[role] and cut - 6.0 >= TONE_MIN:
            cut -= 6.0                            # (darker: the Tone's low-pass 6 semitones down)
            continue
        if m["t40"] > ops.get("t40", T40_MAX) and dec > 0.1:
            dec *= 0.6                            # (shorter)
            continue
        break
    gain = max(-24.0, min(24.0, TARGET[role] - m["rms"], PEAK_MAX - m["peak"]))
    log.append("  %-6s %-48s n%-3d tone %4.0f decay x%.2f  rms %6.1f -> gain %+5.1f  peak %+5.1f  t40 %4d  >2k %6.1f"
               "  <150 %6.1f  %s" % (role, spec["src"][:48], spec["note"], cut, dec, m["rms"], gain, m["peak"] + gain,
                                     m["t40"], m["hi"], m["lo"], "; ".join(p.notes)))
    return gain, slot

def main(out):
    log = []
    if os.path.isdir(out):
        shutil.rmtree(out)
    os.makedirs(out)
    with open(os.path.join(out, "kits.txt"), "w") as f:
        f.write("# NightClaw's kits, in the order the Kit list shows them (a kit folder not named here comes after)\n")
        for name, _, _, _ in KITS:
            f.write(name + "\n")
    for name, rhythm, about, drums in KITS:
        log.append(name)
        d = os.path.join(out, name)
        lines = ["# NightClaw kit: " + about,
                 "# Each drum: its note, its gain in dB (levelled 2 dB under the taiko recording of its hit kind), and the global FX",
                 "# slot of its Tone (a Waveshaper with no shape, its High Cut the Skins' Tone).",
                 "# The drums are Surge patches: open one in Surge, or from NightClaw's Skin drums row."]
        if rhythm:
            lines.append("rhythm=" + rhythm)
        for role, spec in zip(ROLE, drums):
            g, slot = build(spec, role, os.path.join(d, role.capitalize() + ".fxp"), "%s %s" % (name, role.capitalize()), log)
            lines.append("%s=%d %.1f %s" % (role, spec["note"], g, slot))
        open(os.path.join(d, "kit.txt"), "w").write("\n".join(lines) + "\n")
        print("\n".join(log[-5:]), flush=True)
    return log

if __name__ == "__main__":
    main(sys.argv[1])
