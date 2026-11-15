# sfz2regions.py <file.sfz> <sample-base-dir> <out-dir>: copy each region's WAV into out-dir and write regions.txt
import sys, re, os, shutil
NAMES = {'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
def key(v):
    v = v.strip().lower()
    if re.fullmatch(r'-?\d+', v): return int(v)
    m = re.fullmatch(r'([a-g])(#|b)?(-?\d)', v)
    n = NAMES[m.group(1)] + (1 if m.group(2) == '#' else -1 if m.group(2) == 'b' else 0)
    return 12 * (int(m.group(3)) + 1) + n          # SFZ: middle C = c4 = 60
src = open(sys.argv[1], encoding='latin-1').read()
src = re.sub(r'//[^\n]*', '', src)
group, regions, cur = {}, [], None
for tok in re.split(r'(<\w+>)', src):
    if tok in ('<group>', '<region>', '<global>', '<control>'):
        if cur is not None: regions.append(cur)
        cur = dict(group) if tok == '<region>' else None
        if tok == '<group>': group = {}; target = group
        else: target = cur
        continue
    for k, v in re.findall(r'(\w+)=(.+?)(?=\s+\w+=|\s*$)', tok, re.M):
        if target is not None: target[k] = v.strip()
if cur is not None: regions.append(cur)
os.makedirs(sys.argv[3], exist_ok=True)
with open(os.path.join(sys.argv[3], 'regions.txt'), 'w') as out:
    out.write('# file root_midi(60=middle C) tune_cents offset loop_start loop_end (frames; 0 0 = no loop)\n')
    for r in regions:
        path = os.path.join(sys.argv[2], r['sample'].replace('\\', '/'))
        name = os.path.basename(path).replace(' ', '_')
        shutil.copy(path, os.path.join(sys.argv[3], name))
        out.write('%s %d %d %s %s %s\n' % (name, key(r['pitch_keycenter']), int(float(r.get('tune', 0))),
                  r.get('offset', 0), r.get('loop_start', 0), r.get('loop_end', 0)))
print(len(regions), 'regions')
