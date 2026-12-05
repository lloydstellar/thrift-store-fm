#!/usr/bin/env python3
"""Draw the FM figures for the manual as SVG, from real renders of the chip model.

Usage: python3 -I scripts/manual/make_figures.py build/pss480-render docs/manual/img [pss480-filter-response]

Each FM figure plays one held note (C3 = MIDI 48, 130.8 Hz) on a test voice
through pss480-render --raw (chip output, no analog stage), then plots two
periods of the waveform and the strength of the partials. The SUB figure uses
the full output, with the analog stage. With the third argument, the filter
figure is measured with sines through the filter module.
"""
import math
import os
import subprocess
import sys
import tempfile
import wave

RENDER, OUT = sys.argv[1], sys.argv[2]
FILTER_RESPONSE = sys.argv[3] if len(sys.argv) > 3 else None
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


def render(hexvoice, sub=None):
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "v.wav")
        args = ["--raw"] if sub is None else ["--sub", str(sub)]
        subprocess.run([RENDER, "--hex", hexvoice, "--note", str(NOTE), *args, "--out", path], check=True)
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


def sub_rows(rows):
    """Four periods of the note (one period of SUB -2) and the partials from 1/4 to 4 x the note."""
    # 0.2 s of the held note: a longer window than steady(), for the low partials
    renders = [(label, desc, render(v, sub)[int(0.2 * SR):int(0.4 * SR)]) for label, desc, v, sub in rows]
    peak = max(max(abs(s) for s in periods(seg, 4)) for _, _, seg in renders)
    W, rowh, x0, unit = 720, 92, 400, 72
    body = [text(0, 14, "FOUR PERIODS OF THE NOTE", 12, DIM, weight=600),
            text(x0, 14, "PARTIALS, IN MULTIPLES OF THE NOTE", 12, DIM, weight=600)]
    marks = [(0.25, "\u00bc"), (0.5, "\u00bd"), (1, "1"), (2, "2"), (3, "3"), (4, "4")]
    for r, (label, desc, seg) in enumerate(renders):
        y = 26 + r * rowh
        body.append(text(0, y + 30, label, 17, INK, weight=600))
        body.append(text(0, y + 50, desc, 13, DIM))
        body.append(f'<line x1="150" y1="{y + 38}" x2="380" y2="{y + 38}" stroke="{RULE}"/>')
        body.append(f'<path d="{wave_path(periods(seg, 4), 150, y + 6, 230, 64, peak)}" fill="none" stroke="{BLUE}" stroke-width="1.6"/>')
        amps = [(f, partial(seg, f * F0)) for f in (0.25, 0.5, 1, 2, 3, 4)]
        top = max(a for _, a in amps)
        for f, a in amps:
            bh = 60 * a / top
            if bh >= 1:
                body.append(f'<rect x="{x0 + f * unit - 8:.1f}" y="{y + 68 - bh:.1f}" width="16" height="{bh:.1f}" fill="{ORANGE}"/>')
        body.append(f'<line x1="{x0}" y1="{y + 68}" x2="{x0 + 4 * unit + 20}" y2="{y + 68}" stroke="{RULE}"/>')
        if r == len(renders) - 1:
            for f, name in marks:
                body.append(text(x0 + f * unit, y + 84, name, 11, DIM, "middle"))
    return svg(W, 26 + len(rows) * rowh + 10, body)


def filter_curves():
    """The measured response of each type at CUTOFF 1 kHz, RESONANCE 0 and 80%."""
    data = {}
    for res in ("0", "0.8"):
        out = subprocess.run([FILTER_RESPONSE, "1000", res], check=True, capture_output=True, text=True).stdout
        for line in out.split("\n"):
            if line:
                t, mode, hz, db = line.split()
                data.setdefault((int(t), mode, res), []).append((float(hz), float(db)))
    names = ["MOOG", "TB-303", "SH-101", "WASP", "MS-20"]
    cw, ch, top_db, bot_db = 220, 118, 18.0, -36.0
    lf0, lf1 = math.log10(20), math.log10(20000)
    body = []
    for i, name in enumerate(names):
        cx, cy = (i % 3) * 250, 6 + (i // 3) * 170
        px = lambda hz: cx + cw * (math.log10(hz) - lf0) / (lf1 - lf0)
        py = lambda db: cy + 20 + ch * (top_db - max(bot_db, min(top_db, db))) / (top_db - bot_db)
        body.append(text(cx, cy + 12, name, 15, INK, weight=600))
        for db in (12, 0, -12, -24, -36):
            body.append(f'<line x1="{cx}" y1="{py(db):.1f}" x2="{cx + cw}" y2="{py(db):.1f}" stroke="{RULE}"/>')
            body.append(text(cx + cw + 4, py(db) + 4, f"{db:+d}" if db else "0 dB", 10, DIM))
        body.append(f'<line x1="{px(1000):.1f}" y1="{py(top_db):.1f}" x2="{px(1000):.1f}" y2="{py(bot_db):.1f}" stroke="{DIM}" stroke-dasharray="3 3"/>')
        for hz, lab in ((100, "100"), (1000, "1k"), (10000, "10k")):
            body.append(text(px(hz), py(bot_db) + 14, lab, 10, DIM, "middle"))
        for mode, color in (("lp", BLUE), ("hp", ORANGE)):
            for res, width, opacity in (("0", 1.2, 0.55), ("0.8", 2.2, 1)):
                pts = " L".join(f"{px(hz):.1f},{py(db):.1f}" for hz, db in data[(i + 1, mode, res)])
                body.append(f'<path d="M{pts}" fill="none" stroke="{color}" stroke-width="{width}" stroke-opacity="{opacity}"/>')
    # legend in the sixth cell
    lx, ly = 500, 196
    for k, (label, color, width, opacity) in enumerate((("LPF", BLUE, 2.2, 1), ("HPF", ORANGE, 2.2, 1),
                                                        ("RESONANCE 80%", INK, 2.2, 1), ("RESONANCE 0%", INK, 1.2, 0.55))):
        y = ly + k * 22
        body.append(f'<line x1="{lx}" y1="{y}" x2="{lx + 28}" y2="{y}" stroke="{color}" stroke-width="{width}" stroke-opacity="{opacity}"/>')
        body.append(text(lx + 38, y + 5, label, 13, INK, weight=600))
    body.append(text(lx, ly + 100, "CUTOFF 1 kHz (dashed line)", 12, DIM))
    return svg(750, 346, body)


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
save("sub", sub_rows([
    ("SUB OFF", "the voice alone", voice(mod_tl=40), 0),
    ("SUB \u22121", "a sine one octave down", voice(mod_tl=40), 1),
    ("SUB \u22122", "a sine two octaves down", voice(mod_tl=40), 2),
]))
if FILTER_RESPONSE:
    save("filter-curves", filter_curves())
