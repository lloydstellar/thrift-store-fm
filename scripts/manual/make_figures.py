#!/usr/bin/env python3
"""Draw the FM figures for the manual as SVG, from real renders of the chip model.

Usage: python3 -I scripts/manual/make_figures.py build/pss480-render docs/manual/img

Each figure plays one held note (C3 = MIDI 48, 130.8 Hz) on a test voice
through pss480-render --raw (chip output, no analog stage), then plots two
periods of the waveform and the strength of the partials.
"""
import math
import os
import subprocess
import sys
import tempfile
import wave

RENDER, OUT = sys.argv[1], sys.argv[2]
SR = 48000
NOTE = 48
F0 = 440 * 2 ** ((NOTE - 69) / 12)

INK = "#1b1e29"
DIM = "#6b7287"
RULE = "#d9dce5"
BLUE = "#0077f5"
ORANGE = "#cf731f"
FONT = "Barlow Condensed, Arial Narrow, sans-serif"


def voice(mod_mul=1, mod_tl=127, car_mul=1, fb=0, mod_dt2=0, mod_wave=0, car_wave=0):
    """A held two-operator voice: both envelopes jump to full and stay there."""
    b = [0] * 32
    b[0], b[1] = mod_mul, car_mul
    b[2], b[3] = mod_tl, 0
    b[6] = b[7] = 0x3F                       # attack 63
    b[8] = mod_dt2 << 6
    b[10], b[11] = mod_wave << 6, car_wave << 6
    b[12] = b[13] = 0x07                     # decay 1 level 0, release 7
    b[14] = 0x40 | (fb << 3)
    b[16:19] = [0x9F, 0x0B, 0x2E]
    b[19] = b[20] = 4
    return "".join(f"{x:02X}" for x in b)


def render(hexvoice):
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "v.wav")
        subprocess.run([RENDER, "--hex", hexvoice, "--note", str(NOTE), "--raw", "--out", path], check=True)
        w = wave.open(path)
        raw = w.readframes(w.getnframes())
    out = []
    for i in range(0, len(raw), 3):
        v = raw[i] | (raw[i + 1] << 8) | (raw[i + 2] << 16)
        out.append((v - (1 << 24) if v & 0x800000 else v) / 8388607.0)
    return out


def steady(x):
    return x[int(0.25 * SR):int(0.25 * SR) + 8192]


def partial(seg, f):
    """Amplitude at frequency f (Hann-windowed single-bin DFT)."""
    n = len(seg)
    re = im = 0.0
    for i, s in enumerate(seg):
        w = 0.5 - 0.5 * math.cos(2 * math.pi * i / (n - 1))
        a = 2 * math.pi * f * i / SR
        re += s * w * math.cos(a)
        im -= s * w * math.sin(a)
    return 4 * math.hypot(re, im) / n


def periods(seg, count=2):
    """Two periods of the note, starting at an upward zero crossing."""
    start = next(i for i in range(1, 2000) if seg[i - 1] < 0 <= seg[i])
    return seg[start:start + int(round(count * SR / F0))]


def wave_path(samples, x, y, w, h, peak):
    pts = []
    for i, s in enumerate(samples):
        px = x + w * i / (len(samples) - 1)
        py = y + h / 2 - (h / 2) * s / peak
        pts.append(f"{px:.1f},{py:.1f}")
    return "M" + " L".join(pts)


def text(x, y, s, size=13, color=INK, anchor="start", weight=500):
    return (f'<text x="{x}" y="{y}" font-family="{FONT}" font-size="{size}" fill="{color}" '
            f'text-anchor="{anchor}" font-weight="{weight}">{s}</text>')


def svg(w, h, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}">'
            + "".join(body) + "</svg>\n")


def save(name, content):
    with open(os.path.join(OUT, name + ".svg"), "w") as f:
        f.write(content)
    print(name)


def wave_and_bars(rows, title_left, max_harm=12):
    """One row per voice: waveform on the left, partials 1..max_harm on the right."""
    renders = [(label, sub, steady(render(v))) for label, sub, v in rows]
    peak = max(max(abs(s) for s in periods(seg)) for _, _, seg in renders)
    W, rowh = 720, 92
    body = [text(0, 14, title_left, 12, DIM, weight=600), text(400, 14, "PARTIALS (1 = THE NOTE)", 12, DIM, weight=600)]
    for r, (label, sub, seg) in enumerate(renders):
        y = 26 + r * rowh
        body.append(text(0, y + 30, label, 17, INK, weight=600))
        body.append(text(0, y + 50, sub, 13, DIM))
        body.append(f'<line x1="150" y1="{y + 38}" x2="380" y2="{y + 38}" stroke="{RULE}"/>')
        body.append(f'<path d="{wave_path(periods(seg), 150, y + 6, 230, 64, peak)}" fill="none" stroke="{BLUE}" stroke-width="1.6"/>')
        amps = [partial(seg, k * F0) for k in range(1, max_harm + 1)]
        top = max(amps)
        for k, a in enumerate(amps):
            bh = 60 * a / top if top > 0 else 0
            bx = 400 + k * 26
            body.append(f'<rect x="{bx}" y="{y + 68 - bh:.1f}" width="16" height="{bh:.1f}" fill="{ORANGE}"/>')
            if r == len(renders) - 1:
                body.append(text(bx + 8, y + 84, str(k + 1), 11, DIM, "middle"))
        body.append(f'<line x1="400" y1="{y + 68}" x2="{400 + max_harm * 26 - 10}" y2="{y + 68}" stroke="{RULE}"/>')
    return svg(W, 26 + len(rows) * rowh + 10, body)


def spectrum_rows(rows):
    """Partials on a continuous frequency axis (0 to 8 x the note), for any ratio."""
    W, rowh, x0, unit = 720, 78, 230, 60
    body = [text(x0, 14, "FREQUENCY, IN MULTIPLES OF THE NOTE", 12, DIM, weight=600)]
    steps = [i * 0.02 for i in range(1, 401)]
    for r, (label, sub, v) in enumerate(rows):
        seg = steady(render(v))
        amps = [partial(seg, s * F0) for s in steps]
        top = max(amps)
        y = 26 + r * rowh
        body.append(text(0, y + 30, label, 17, INK, weight=600))
        body.append(text(0, y + 50, sub, 13, DIM))
        # one line per partial: the local maxima of the scan
        for i in range(1, len(steps) - 1):
            a = amps[i]
            if a >= amps[i - 1] and a > amps[i + 1] and a > 0.02 * top:
                bh = 56 * a / top
                body.append(f'<rect x="{x0 + steps[i] * unit - 2:.1f}" y="{y + 62 - bh:.1f}" width="4" height="{bh:.1f}" fill="{ORANGE}"/>')
        body.append(f'<line x1="{x0}" y1="{y + 62}" x2="{x0 + 8 * unit}" y2="{y + 62}" stroke="{RULE}"/>')
        for k in range(1, 9):
            body.append(f'<line x1="{x0 + k * unit}" y1="{y + 62}" x2="{x0 + k * unit}" y2="{y + 66}" stroke="{DIM}"/>')
            if r == len(rows) - 1:
                body.append(text(x0 + k * unit, y + 80, str(k), 11, DIM, "middle"))
    return svg(W, 26 + len(rows) * rowh + 14, body)


def waveforms():
    names = ["0  SINE", "1  SINE SQUARED", "2  HALF SINE", "3  HALF SINE SQUARED"]
    body = []
    for i, name in enumerate(names):
        x = i * 180
        body.append(f'<rect x="{x}" y="0" width="166" height="96" rx="4" fill="none" stroke="{RULE}"/>')
        body.append(f'<line x1="{x + 10}" y1="48" x2="{x + 156}" y2="48" stroke="{RULE}"/>')
        pts = []
        for k in range(121):
            s = math.sin(2 * math.pi * k / 120)
            if i in (1, 3):
                s = math.copysign(s * s, s)
            if i in (2, 3) and s < 0:
                s = 0.0
            pts.append(f"{x + 10 + 146 * k / 120:.1f},{48 - 34 * s:.1f}")
        body.append(f'<path d="M{" L".join(pts)}" fill="none" stroke="{BLUE}" stroke-width="2"/>')
        body.append(text(x, 118, name, 14, INK, weight=600))
    return svg(720, 126, body)


os.makedirs(OUT, exist_ok=True)
save("fm-index", wave_and_bars([
    ("MOD LEVEL 0", "no modulation: a sine", voice(mod_tl=127)),
    ("MOD LEVEL 39", "a little: soft, round", voice(mod_tl=60)),
    ("MOD LEVEL 59", "more: brighter", voice(mod_tl=40)),
    ("MOD LEVEL 79", "a lot: hard and buzzy", voice(mod_tl=20)),
], "MODULATOR 1 : CARRIER 1"))
save("fm-ratio", spectrum_rows([
    ("1 : 1", "all harmonics", voice(mod_tl=22)),
    ("2 : 1", "odd harmonics only", voice(mod_mul=2, mod_tl=22)),
    ("3 : 1", "no 3, 6, 9", voice(mod_mul=3, mod_tl=22)),
    ("1.41 : 1", "between the harmonics", voice(mod_dt2=1, mod_tl=22)),
]))
save("fm-feedback", wave_and_bars([
    ("FEEDBACK 0", "modulator is a sine", voice(mod_tl=26, fb=0)),
    ("FEEDBACK 4", "more upper partials", voice(mod_tl=26, fb=4)),
    ("FEEDBACK 7", "a spiky buzz with some grit", voice(mod_tl=26, fb=7)),
], "MODULATOR 1 : CARRIER 1, MOD LEVEL 73"))
save("waveforms", waveforms())
