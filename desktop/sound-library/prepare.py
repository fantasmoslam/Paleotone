#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Builds the app's samples folder from the fetched sources (acquisition/fetch.sh):
#   python3 desktop/sound-library/prepare.py build/sources build/nightclaw-pc/samples
# Each instrument becomes a folder with its WAVs, regions.txt and profile.txt (instruments/*.txt).
import os, re, shutil, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
src, out = sys.argv[1], sys.argv[2]
NAMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}

def vsco(folder, prefix, keep, dest):
    # VSCO names: <prefix>_<note><octave>_v<layer>_..., middle C = C3
    os.makedirs(dest, exist_ok=True); lines = []
    for f in sorted(os.listdir(folder)):
        m = re.match(re.escape(prefix) + r'_([A-G])(#|b)?(-?\d)_v(\d)(.*)\.wav$', f)
        if not m or not re.search(keep, f): continue
        n = NAMES[m.group(1)] + (1 if m.group(2) == '#' else -1 if m.group(2) == 'b' else 0)
        root = 12 * (int(m.group(3)) + 2) + n
        shutil.copy(os.path.join(folder, f), os.path.join(dest, f))
        lines.append('%s %d 0 0 0 0 %s' % (f, root, m.group(4)))
    layers = sorted({l.split()[-1] for l in lines})
    lines = [' '.join(l.split()[:-1] + [str(layers.index(l.split()[-1]) + 1)]) for l in lines]
    open(os.path.join(dest, 'regions.txt'), 'w').write('# file root_midi tune_cents offset loop_start loop_end velocity_layer\n' + '\n'.join(lines) + '\n')

def sfz(sfzfile, base, dest):
    subprocess.check_call([sys.executable, '-I', os.path.join(here, 'acquisition', 'sfz2regions.py'), sfzfile, base, dest])

if os.path.exists(out): shutil.rmtree(out)
cello = os.path.join(src, 'vsco', 'Strings', 'Cello Section')
sso = os.path.join(src, 'sso', 'Sonatina Symphonic Orchestra', 'Brass - Performance')
sfz(os.path.join(sso, 'includes', 'trumpet-solo-looped.sfz'), sso, os.path.join(out, 'Trumpet'))
sfz(os.path.join(src, 'leeoskar', 'Lee Oskar.sfz'), os.path.join(src, 'leeoskar'), os.path.join(out, 'Harmonica'))
vsco(os.path.join(cello, 'susvib'), 'susvib', r'_v[13]_1\.wav$', os.path.join(out, 'Cello bowed'))
vsco(os.path.join(cello, 'pizzT'), 'pizzT', r'_RR1\.wav$', os.path.join(out, 'Cello pizzicato'))
vsco(os.path.join(cello, 'spic'), 'spic', r'_RR1\.wav$', os.path.join(out, 'Cello spiccato'))
for name in os.listdir(out):
    prof = os.path.join(here, 'instruments', name + '.txt')
    if os.path.exists(prof): shutil.copy(prof, os.path.join(out, name, 'profile.txt'))
shutil.copy(os.path.join(here, 'acquisition', 'PROVENANCE.md'), os.path.join(out, 'PROVENANCE.md'))
for lic, name in [('sso/LICENSE', 'LICENSE-Sonatina.txt'), ('leeoskar/LICENSE', 'LICENSE-LeeOskar.txt'), ('vsco/LICENSE', 'LICENSE-VSCO2CE.txt')]:
    shutil.copy(os.path.join(src, lic), os.path.join(out, name))
print('instruments:', ', '.join(sorted(d for d in os.listdir(out) if os.path.isdir(os.path.join(out, d)))))
