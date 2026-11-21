"""NightClaw's kit drums from Surge's own drum patches: edits on their XML, written as .fxp (step 4, kits.py's).
SURGE_DIR: a folder holding Surge XT.vst3 and SurgeXTData (Surge's portable layout, as NightClaw ships it);
DM: dm.c built (default build/host/dm under the repository's root)."""
import re, struct, math, os, subprocess
SURGE = os.environ.get("SURGE_DIR", "build/surge/Surge")
DATA = os.path.join(SURGE, "SurgeXTData")
DM = os.environ.get("DM", "build/host/dm")
LP = {1, 2, 3, 10, 11, 12, 13, 15, 16, 28, 36}
TIME_FX = {1, 2, 11, 22, 27, 30, 31}           # (delays and reverbs: the space is NightClaw's)

def src(rel):
    for base in ("patches_3rdparty", "patches_factory"):
        p = os.path.join(DATA, base, rel + ".fxp")
        if os.path.exists(p):
            return p
    raise FileNotFoundError(rel)

class Patch:
    def __init__(self, rel):
        self.rel = rel
        d = open(src(rel), "rb").read()
        p = d[60:]
        i = p.find(b"<?xml"); j = p.find(b"</patch>") + 8
        self.pre, self.xml, self.tail = p[:i], p[i:j].decode("utf-8"), p[j:]
        self.orig_len_xml = p[i:j]
        self.notes = []

    # ---- a parameter's value (as stored: Surge's own units) and its element
    def _m(self, name):
        return re.search(r'<%s type="(\d)" value="([^"]*)"' % re.escape(name), self.xml)
    def get(self, name):
        m = self._m(name)
        return float(m.group(2)) if m else None
    def set(self, name, v):
        m = self._m(name)
        if not m:
            raise KeyError(name)
        s = ("%d" % round(v)) if m.group(1) == "0" else ("%.6f" % v)
        self.xml = self.xml[:m.start(2)] + s + self.xml[m.end(2):]
    def add_mod(self, name, source, depth):
        m = re.search(r'<%s ([^>]*?)(/?)>' % re.escape(name), self.xml)
        r = '<modrouting source="%d" depth="%.6f" />' % (source, depth)
        if m.group(2):                                  # (<x .../>: opened)
            self.xml = self.xml[:m.start()] + '<%s %s>%s</%s>' % (name, m.group(1).rstrip(), r, name) + self.xml[m.end():]
        else:
            self.xml = self.xml[:m.end()] + r + self.xml[m.end():]

    def scenes(self):
        """the scenes that sound: both in split, dual and channel modes; the active one in single"""
        mode = int(self.get("scenemode"))
        return ["a", "b"] if mode else ["ab"[int(self.get("scene_active"))]]

    # ---- the edits
    def dry(self, keep=()):
        """the patch's delays and reverbs off (fx_disable's bit for each slot holding one)"""
        mask = int(self.get("fx_disable"))
        for n in range(1, 17):
            t = self.get("fx%d_type" % n)
            if t is not None and int(t) in TIME_FX and int(t) not in keep:
                mask |= 1 << (n - 1)
                self.notes.append("fx%d (type %d) off" % (n, int(t)))
        self.set("fx_disable", mask)
        return self
    GLOBAL = (7, 8, 15, 16)                         # (fx7, fx8, fx15, fx16: Surge's global slots G1..G4)
    def has(self, name):
        return self._m(name) is not None
    def tone_fx(self, cutoff=70.0):
        """the Skins' Tone: a Waveshaper in a free global FX slot, no shape, its (pre-)High Cut at cutoff (semitones from
        A 440; 70 is 14.9 kHz, open): a 12 dB low-pass on all the drum makes, after its own filters and effects.
        Returns the slot's name (G1..G4)"""
        free = lambda n: not self.has("fx%d_type" % n) or int(self.get("fx%d_type" % n)) == 0
        slots = [n for n in self.GLOBAL if free(n)][:1]
        if not slots:                               # (none free: each sounding scene's first free insert slot)
            for sc in self.scenes():
                ins = (1, 2, 9, 10) if sc == "a" else (3, 4, 11, 12)
                got = [n for n in ins if free(n)]
                if not got:
                    raise ValueError("%s: no FX slot free for the Tone" % self.rel)
                slots.append(got[0])
        self.tone_slots = slots
        names = []
        for n in slots:
            self._tone_one(n, cutoff)
            names.append(self.slot_name(n))
        return ",".join(names)
    @staticmethod
    def slot_name(n):
        order = {1: "A1", 2: "A2", 3: "B1", 4: "B2", 5: "S1", 6: "S2", 7: "G1", 8: "G2", 9: "A3", 10: "A4", 11: "B3",
                 12: "B4", 13: "S3", 14: "S4", 15: "G3", 16: "G4"}
        return order[n]
    def _tone_one(self, n, cutoff):
        byp = int(self.get("fx_bypass"))
        mask = int(self.get("fx_disable"))
        if byp in (2, 3):                           # (its effects bypassed: as it was, all but the Tone's slot off)
            for k in range(1, 17):
                if self.has("fx%d_type" % k) and int(self.get("fx%d_type" % k)) and (byp == 3 or k in (5, 6, 13, 14, 7, 8, 15, 16)):
                    mask |= 1 << (k - 1)
            self.set("fx_bypass", 0)
            self.notes.append("its FX bypass %d: off, the slots it bypassed disabled" % byp)
        mask &= ~(1 << (n - 1))
        self.set("fx_disable", mask)
        el = ('<fx{n}_type type="0" value="25" /><fx{n}_p0 type="2" value="-60.0" deactivated="1" />'
              '<fx{n}_p1 type="2" value="{c:.6f}" deactivated="0" /><fx{n}_p2 type="0" value="0" deactivated="0" />'
              '<fx{n}_p3 type="2" value="0.0" /><fx{n}_p4 type="2" value="0.0" extend_range="0" />'
              '<fx{n}_p5 type="2" value="-60.0" deactivated="1" /><fx{n}_p6 type="2" value="70.0" deactivated="1" />'
              '<fx{n}_p7 type="2" value="18.0" extend_range="0" /><fx{n}_p8 type="2" value="1.0" />'
              '<fx{n}_p9 type="0" value="0" /><fx{n}_p10 type="0" value="0" /><fx{n}_p11 type="0" value="0" />').format(n=n, c=cutoff)
        if self.has("fx%d_type" % n):               # (an Off slot written out: its elements replaced)
            self.xml = re.sub(r'<fx%d_(type|p\d+) [^>]*?(/>|>.*?</fx%d_\1>)' % (n, n), "", self.xml, flags=re.S)
        k = self.xml.index("</parameters>")
        self.xml = self.xml[:k] + el + self.xml[k:]

    # (its Gain 18: measured, a third of it in dB, so +6 dB, what the Waveshaper loses with no shape)
    def decay(self, factor):
        """the amp envelope's decay and release times, times factor (Surge's: log2 seconds, -8..5)"""
        for sc in self.scenes():
            for st in ("decay", "release"):
                k = "%s_env1_%s" % (sc, st)
                self.set(k, max(-8.0, min(5.0, self.get(k) + math.log2(factor))))
        return self
    def fdecay(self, factor):
        for sc in self.scenes():
            for st in ("decay", "release"):
                k = "%s_env2_%s" % (sc, st)
                self.set(k, max(-8.0, min(5.0, self.get(k) + math.log2(factor))))
        return self
    def bend(self, semis, ms):
        """a rise into the note: the pitch semis under, back over ms (voice LFO 6 as an envelope on the scene's
        pitch: Surge's source 22)"""
        for sc in self.scenes():
            for k, v in (("shape", 6), ("delay", -8), ("attack", -8), ("hold", -8), ("decay", math.log2(ms / 1000.0)),
                         ("sustain", 0.0), ("release", -8), ("magnitude", 1.0), ("unipolar", 1), ("trigmode", 1)):
                self.set("%s_lfo5_%s" % (sc, k), v)
            self.add_mod("%s_pitch" % sc, 22, -semis)
        return self
    def p(self, name, v):
        self.set(name, v)
        return self

    def write(self, path, name, category="NightClaw Kits"):
        x = re.sub(r'<meta name="[^"]*" category="[^"]*" comment="[^"]*" author="[^"]*"',
                   '<meta name="%s" category="%s" comment="NightClaw kit drum, from %s" author="NightClaw"'
                   % (name, category, self.rel.replace("&", "and")), self.xml, count=1)
        xb = x.encode("utf-8")
        pre = bytearray(self.pre)
        assert pre[:4] == b"sub3" and struct.unpack_from("<I", pre, 4)[0] == len(self.orig_len_xml)
        struct.pack_into("<I", pre, 4, len(xb))       # (the patch header's: the XML's size)
        chunk = bytes(pre) + xb + self.tail
        head = bytearray(60)
        head[0:4] = b"CcnK"
        head[8:12] = b"FPCh"
        struct.pack_into(">I", head, 12, 1)
        head[16:20] = b"cjs3"
        struct.pack_into(">I", head, 20, 1)
        struct.pack_into(">I", head, 24, 1)
        nm = name.encode("ascii", "replace")[:27]
        head[28:28 + len(nm)] = nm
        struct.pack_into(">I", head, 56, len(chunk))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "wb").write(bytes(head) + chunk)

def measure(path, note, vel):
    out = subprocess.run([DM, os.path.join(SURGE, "Surge XT.vst3"), path, str(note), str(vel)],
                         capture_output=True, text=True).stdout
    m = re.search(r"peak +([-\d.]+) +rms300 +([-\d.]+) +t40 +(\d+) ms +>2k +([-\d.]+) +<150 +([-\d.]+)", out)
    if not m:
        raise RuntimeError("%s: %s" % (path, out))
    return dict(peak=float(m.group(1)), rms=float(m.group(2)), t40=int(m.group(3)), hi=float(m.group(4)),
                lo=float(m.group(5)))
