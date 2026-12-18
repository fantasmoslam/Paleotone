#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# DINOBOX: its own sample material, synthesized (no recordings: everything here is made by this script, CC0 like
# the rest of assets/samples-cc0). Writes three of the four sets that took GHOULBOX's recordings' places (SAMPLE sets 5..8,
# tools/gen_samples.py CC0_SETS / DINO_SETS), each WAV at the rate and level it is kept at:
#   JUNGLE  a night jungle, a seamless 3 s loop: insects, crickets, tree frogs, a bullfrog, a far bird, drips
#   (STEPS, the encounter kit, was here: PALEOTONE synthesises it in the firmware now, eng_sfx.c SOUND ENCNTR)
#   STONE   a lithophone (tuned stone bars), two zones
#   STORM   a tropical downpour with a low rumble, a seamless 2.6 s loop
# Deterministic (fixed seeds): run it again and the files are the same. Needs numpy and scipy (not the build: the
# WAVs are committed).
#   python3 tools/gen_dino_samples.py [OUTDIR]       (default assets/samples-cc0)
import sys
import wave
from pathlib import Path

import numpy as np
from scipy import signal

ROOT = Path(__file__).resolve().parent.parent
TAU = 2 * np.pi


# ---------------------------------------------------------------- tools

def rng(seed):
    return np.random.default_rng(seed)


def bp(x, sr, lo, hi, order=2):
    return signal.sosfilt(signal.butter(order, [lo, hi], "bandpass", fs=sr, output="sos"), x)


def lp(x, sr, f, order=2):
    return signal.sosfilt(signal.butter(order, f, "lowpass", fs=sr, output="sos"), x)


def hp(x, sr, f, order=2):
    return signal.sosfilt(signal.butter(order, f, "highpass", fs=sr, output="sos"), x)


def reso(x, sr, f, q):
    """a two-pole resonator (a ringing mode) at f Hz"""
    b, a = signal.iirpeak(f, q, fs=sr)
    return signal.lfilter(b, a, x)


def circ_noise(n, sr, shape, r):
    """noise of length n that loops seamlessly: white noise shaped in the frequency domain by shape(f)"""
    spec = np.fft.rfft(r.standard_normal(n))
    f = np.fft.rfftfreq(n, 1 / sr)
    spec *= shape(np.maximum(f, 1.0))
    y = np.fft.irfft(spec, n)
    return y / (np.std(y) + 1e-12)


def tilt(f, lo, hi, slope=1.0):
    """a band from lo to hi Hz with gentle skirts, falling slope dB/oct-ish (pink for 1)"""
    g = (f / lo) ** 2 / (1 + (f / lo) ** 2) / (1 + (f / hi) ** 4)
    return g / f ** (slope * 0.5) * np.sqrt(lo)


def env_ad(n, sr, a, d, curve=1.0):
    t = np.arange(n) / sr
    e = np.where(t < a, t / max(a, 1e-6), np.exp(-(t - a) / max(d, 1e-6) * curve))
    return e


def ir(sr, t60, r, damp=4000.0, pre=0.012, dens=1.0):
    """a reverb impulse response: decaying noise, darker as it goes"""
    n = int(sr * t60 * 1.1)
    t = np.arange(n) / sr
    x = r.standard_normal(n) * np.exp(-6.9 * t / t60)
    lo = lp(x, sr, min(damp, sr * 0.45))
    k = np.clip(t / t60, 0, 1)
    y = x * (1 - k) + lo * k
    y = np.concatenate([np.zeros(int(pre * sr)), y])
    return y / np.sqrt(np.sum(y ** 2))


def verb(x, sr, t60, wet, r, damp=4000.0, pre=0.012):
    w = signal.fftconvolve(x, ir(sr, t60, r, damp, pre))
    out = np.zeros(len(w))
    out[:len(x)] += x * (1 - wet)
    out += w * wet
    return out


def fold(x, n):
    """a render longer than the loop wrapped onto the loop: what runs past the end sounds at the start"""
    out = np.zeros(n)
    for k in range(0, len(x), n):
        seg = x[k:k + n]
        out[:len(seg)] += seg
    return out


def place(buf, ev, at):
    """mix ev into buf (a circle: the end wraps to the start)"""
    n = len(buf)
    idx = (np.arange(len(ev)) + at) % n
    np.add.at(buf, idx, ev)


def fade_out(x, sr, s):
    k = min(len(x), int(s * sr))
    x[-k:] *= 0.5 + 0.5 * np.cos(np.linspace(0, np.pi, k))
    return x


def fade_in(x, sr, s):
    k = int(s * sr)
    x[:k] *= np.linspace(0, 1, k)
    return x


def chirp_sine(n, sr, f0, f1, curve="exp"):
    t = np.linspace(0, 1, n)
    f = f0 * (f1 / f0) ** t if curve == "exp" else f0 + (f1 - f0) * t
    return np.sin(np.cumsum(TAU * f / sr))


def write(path, x, sr, level):
    """x scaled so its peak is `level` (of full scale), 16-bit mono"""
    x = np.asarray(x, float)
    x = x - np.mean(x) if len(x) > 2 * sr else x
    x = x / (np.max(np.abs(x)) + 1e-12) * level
    pcm = np.round(np.clip(x, -1, 1) * 32767).astype("<i2")
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(pcm.tobytes())
    print(f"dino samples: {path.relative_to(path.parents[1])}  {len(x) / sr:.2f} s at {sr} Hz, peak {level:.2f}")


# ---------------------------------------------------------------- JUNGLE: a night jungle loop

def jungle(sr=16000, secs=3.0):
    r = rng(1993)
    n = int(sr * secs)
    t = np.arange(n) / sr
    out = np.zeros(n)
    # the bed: warm air and far leaves, pink below 1.4 kHz
    out += 0.10 * circ_noise(n, sr, lambda f: tilt(f, 60, 1400, 1.0), r)
    # cicadas: a buzzing band, pulsed at ~40 Hz, swelling (whole cycles per loop: seamless)
    for fc, bw, rate, cyc, ph, g in ((5100, 900, 40.0, 1, 0.0, 0.09), (6200, 700, 47.0, 2, 1.7, 0.05)):
        b = circ_noise(n, sr, lambda f, fc=fc, bw=bw: np.exp(-0.5 * ((f - fc) / bw) ** 2), r)
        rate = round(rate * secs) / secs
        pulse = (0.5 + 0.5 * np.sin(TAU * rate * t)) ** 3
        swell = 0.55 + 0.45 * np.sin(TAU * cyc * t / secs + ph)
        out += g * b * pulse * swell
    # crickets: three-pulse chirps of a pure tone, two of them, each on its own beat (whole beats per loop)
    for f0, per, off, g in ((4300.0, secs / 6, 0.07, 0.11), (3700.0, secs / 5, 0.29, 0.07)):
        pl = int(0.016 * sr)
        pe = np.sin(np.linspace(0, np.pi, pl)) ** 2
        tone = np.sin(TAU * f0 * np.arange(pl) / sr) * pe
        k = 0
        while k * per < secs:
            for p in range(3):
                place(out, g * tone * (1 - 0.15 * p), int((off + k * per + p * 0.032) * sr))
            k += 1
    # tree frogs: a rasping "kreck": a few fast pulses of a buzzy tone through a nasal band
    for at, f0 in ((0.40, 1900), (0.47, 1900), (1.62, 2150), (2.38, 1800), (2.45, 1800)):
        m = int(0.07 * sr)
        tt = np.arange(m) / sr
        buzz = signal.sawtooth(TAU * 260 * tt) * (0.5 + 0.5 * np.sign(np.sin(TAU * 55 * tt)))
        ev = reso(buzz, sr, f0, 6) + 0.5 * reso(buzz, sr, f0 * 1.9, 8)
        ev *= np.sin(np.linspace(0, np.pi, m)) * 0.10
        place(out, ev, int(at * sr))
    # a bullfrog, low and far: "brr-ummm"
    m = int(0.42 * sr)
    tt = np.arange(m) / sr
    f = 118 * (1 - 0.12 * tt / tt[-1])
    src = signal.sawtooth(np.cumsum(TAU * f / sr), 0.3) * (0.7 + 0.3 * np.sin(TAU * 22 * tt))
    ev = reso(src, sr, 260, 4) + 0.6 * reso(src, sr, 520, 5)
    ev = lp(ev, sr, 900) * np.sin(np.linspace(0, np.pi, m)) ** 0.7 * 0.18
    place(out, ev, int(1.05 * sr))
    # a far bird: a long falling whistle with a warble, answered by two soft hoots
    m = int(0.62 * sr)
    tt = np.arange(m) / sr
    fq = 2300 * (1500 / 2300) ** (tt / tt[-1]) * (1 + 0.025 * np.sin(TAU * 13 * tt))
    ev = np.sin(np.cumsum(TAU * fq / sr)) * np.sin(np.linspace(0, np.pi, m)) ** 1.5 * 0.07
    place(out, verb(ev, sr, 1.6, 0.6, r), int(0.15 * sr))
    for at in (1.95, 2.22):
        m = int(0.2 * sr)
        tt = np.arange(m) / sr
        ev = np.sin(TAU * 430 * tt * (1 - 0.04 * tt / tt[-1])) * np.sin(np.linspace(0, np.pi, m)) ** 2 * 0.07
        place(out, verb(ev, sr, 1.8, 0.65, r, 2500), int(at * sr))
    # drips: a drop's rising "bloop"
    for at, f0 in ((0.85, 900), (2.0, 1250), (2.72, 1050)):
        m = int(0.06 * sr)
        ev = chirp_sine(m, sr, f0, f0 * 2.2) * np.exp(-np.arange(m) / (0.012 * sr)) * 0.10
        place(out, verb(ev, sr, 0.9, 0.35, r), int(at * sr))
    # the whole night through a small damp space, the tails wrapped round
    out = fold(verb(out, sr, 1.1, 0.25, r, 3500), n)
    return out


# ---------------------------------------------------------------- STORM: a tropical downpour loop

def storm(sr=11025, secs=2.6):
    r = rng(1990)
    n = int(sr * secs)
    t = np.arange(n) / sr
    rain = circ_noise(n, sr, lambda f: tilt(f, 300, 4200, 0.6), r)
    out = 0.55 * rain
    # drops on leaves: many short bright ticks of noise
    for _ in range(int(220 * secs)):
        m = int(r.uniform(0.004, 0.012) * sr)
        ev = r.standard_normal(m) * np.exp(-np.arange(m) / (m / 4)) * r.uniform(0.15, 0.7)
        place(out, hp(ev, sr, 1500), r.integers(n))
    # heavier drops on broad leaves: a little pitched "plap"
    for _ in range(int(14 * secs)):
        m = int(0.05 * sr)
        f0 = r.uniform(380, 900)
        ev = np.sin(TAU * f0 * np.arange(m) / sr * (1 + 0.6 * np.arange(m) / m)) * np.exp(-np.arange(m) / (0.01 * sr))
        place(out, ev * r.uniform(0.3, 0.6), r.integers(n))
    # the low rumble under it: distant thunder that never quite stops (one slow swell per loop)
    rum = circ_noise(n, sr, lambda f: 1 / (1 + (f / 70) ** 4) * (f > 18), r)
    out += 0.9 * rum * (0.65 + 0.35 * np.cos(TAU * t / secs))
    return fold(verb(out, sr, 0.8, 0.2, r, 2500), n)


# ---------------------------------------------------------------- STONE: a lithophone

def stone_note(sr, f0, secs, r):
    n = int(sr * secs)
    t = np.arange(n) / sr
    x = np.zeros(n)
    # a stone bar's modes: inharmonic, the higher ones short; slightly detuned pairs (an uneven slab) beat
    for ratio, amp, dec in ((1.0, 1.0, 0.55), (2.72, 0.42, 0.22), (5.18, 0.22, 0.09), (8.4, 0.12, 0.05), (12.1, 0.06, 0.03)):
        f = f0 * ratio
        if f > sr * 0.45:
            continue
        for det, w in ((1.0, 1.0), (1.004, 0.35)):
            x += amp * w * np.sin(TAU * f * det * t + r.uniform(0, TAU)) * np.exp(-t / dec)
    # the strike: a hard mallet click, a short gritty burst through the upper modes
    m = int(0.006 * sr)
    click = r.standard_normal(m) * np.exp(-np.arange(m) / (m / 5))
    click = bp(np.concatenate([click, np.zeros(n - m)]), sr, min(f0 * 4, 6000), min(f0 * 12, sr * 0.45))
    x += 0.9 * click
    x *= np.minimum(1, t / 0.0015)
    return fade_out(x, sr, secs * 0.35)


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "assets/samples-cc0"
    write(out / "JUNGLE/00_JungleNight_C3.wav", jungle(), 16000, 0.75)
    write(out / "STORM/00_TropicStorm_C3.wav", storm(), 11025, 0.8)
    for name, f0, root in (("00_Lithophone_C2", 130.81, 48), ("01_Lithophone_C4", 523.25, 72)):
        write(out / f"STONE/{name}.wav", stone_note(22050, f0, 0.7, rng(root)), 22050, 0.9)


if __name__ == "__main__":
    main()
