#!/bin/sh
# Builds the manual: screenshots, figures, docs/manual/manual.html and
# "docs/manual/Thrift Store FM Manual.pdf". Needs a Release build in build/,
# ImageMagick (magick) and Chromium.
#
#   scripts/manual/build_manual.sh
set -eu

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
SNAP="$ROOT/build/pss480-ui-snapshot_artefacts/Release/pss480-ui-snapshot"
IMG="$ROOT/docs/manual/img"
VERSION=$(sed -n 's/^project(ThriftStoreFM VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$IMG"

# a USER bank with a few voices, in a throw-away home folder
python3 -I scripts/make_techno_bank.py --hex research/08-techno-bank/patches.json > "$WORK/hex.txt"
python3 -I - "$WORK/hex.txt" "$WORK/home/.config/Lloyd Stellar/Thrift Store FM/User Bank.json" <<'EOF'
import json, os, sys
voices = {int(l.split()[0]): l.split()[1] for l in open(sys.argv[1])}
b = [0] * 32  # the INIT voice, as pss::voice::initVoice()
b[0] = b[1] = 1; b[2] = 0x7F; b[6] = b[7] = 0x3F; b[12] = b[13] = 7; b[14] = 0x40; b[15] = 0x20
b[16:19] = [0x9F, 0x0B, 0x2E]; b[19] = b[20] = 4
init = "".join(f"{x:02X}" for x in b)
names = {0: ("MY ACID LINE", 1), 1: ("WARM REESE", 3), 2: ("DUB STAB", 22), 3: ("NIGHT PAD", 76), 5: ("ZAP FX", 95)}
slots = []
for i in range(100):
    name, src = names.get(i, ("INIT", None))
    slots.append({"name": name, "voice": voices[src] if src is not None else init,
                  "reverb": False, "portamento": False, "sub": 0})
os.makedirs(os.path.dirname(sys.argv[2]), exist_ok=True)
json.dump({"format": "Thrift Store FM user bank", "version": 1, "slots": slots}, open(sys.argv[2], "w"))
EOF

shot() { # out program mode
    (cd "$WORK" && HOME="$WORK/home" XDG_CONFIG_HOME="$WORK/home/.config" "$SNAP" "$1.png" "$2" "$3" 2 > /dev/null 2>&1)
}
crop() { # name x y w h (window units)
    magick "$WORK/$1.png" -crop "$(($4 * 2))x$(($5 * 2))+$(($2 * 2))+$(($3 * 2))" +repage "$IMG/$6.png"
}
shot overview 0 panel
cp "$WORK/overview.png" "$IMG/overview.png"
crop overview 0 600 960 64 filteroff
shot techno 103 panel && crop techno 16 108 588 400 chart
shot save 3 save && crop save 300 290 360 242 save
shot user 201 panel && crop user 16 108 588 400 user
shot panel 0 panel && crop panel 620 108 324 400 panel
shot deep 103 deep && crop deep 620 108 324 400 deep
shot bar 103 filteron && crop bar 0 520 960 80 bar && crop bar 0 600 960 64 filter
shot update 0 update && crop update 0 0 540 92 update

python3 -I scripts/manual/make_figures.py build/pss480-render "$IMG" \
    build/pss480-filter-response_artefacts/Release/pss480-filter-response > /dev/null

# assemble: figures inline (so they get the page's fonts), screenshots, version
python3 -I - "$ROOT/docs/manual" "$VERSION" <<'EOF'
import os, re, sys
d, version = sys.argv[1], sys.argv[2]
src = open(os.path.join(d, "manual.src.html")).read()
captions = {
    "chart": "The TECHNO/ELECTRO bank. The voice that plays is marked in orange.",
    "save": "SAVE: a name and a slot in the USER bank.",
    "user": "The USER bank with a few saved voices. The buttons below work on the selected voice.",
    "panel": "The nine panel parameters, as numbered on the PSS-480, with the envelopes of both operators.",
    "deep": "DEEP EDIT: the modulator on the left, the carrier on the right, shared settings below.",
    "bar": "The switches, SUB LEVEL and the global settings.",
    "filter": "The vintage filter module, here on TB-303 with some resonance.",
    "filteroff": "The same module with TYPE on OFF: the other controls are greyed out.",
    "update": "A newer version is on lloydstellar.nl. Click the notice to go to the download page.",
}
def shot(m):
    name = m.group(1)
    return (f'<figure class="shot"><img src="img/{name}.png" alt="">'
            f'<figcaption>{captions[name]}</figcaption></figure>')
def svg(m):
    return open(os.path.join(d, "img", m.group(1) + ".svg")).read()
# callouts on the overview, in window units (960 x 827)
dots = [(1, 489, 56, "VOICE: the voice number in the bank that plays"),
        (2, 712, 56, "Display of the selected panel parameter"),
        (3, 165, 122, "Bank tabs: FACTORY, TECHNO/ELECTRO, USER"),
        (4, 300, 300, "Voice list: click a name to play it"),
        (5, 562, 122, "SAVE to the USER bank"),
        (6, 905, 122, "PANEL and DEEP EDIT"),
        (7, 780, 300, "The nine panel parameters"),
        (8, 300, 560, "VIBRATO, SUSTAIN, REVERB, PORTAMENTO, SUB"),
        (9, 796, 560, "SUB LEVEL, TUNE, BEND, VOLUME"),
        (10, 110, 632, "The vintage filter module"),
        (11, 480, 745, "On-screen keyboard: click to play")]
tour = '<figure class="shot tour"><img src="img/overview.png" alt="">'
tour += "".join(f'<span class="dot" style="left:{x / 960 * 100:.2f}%;top:{y / 827 * 100:.2f}%">{n}</span>' for n, x, y, _ in dots)
tour += '</figure><div class="legend">' + "".join(f"<div><b>{n}</b>{t}</div>" for n, _, _, t in dots) + "</div>"
out = src.replace("<!-- tour -->", tour).replace("@VERSION@", version)
out = re.sub(r"<!-- shot:([a-z]+) -->", shot, out)
out = re.sub(r"<!-- svg:([a-z-]+) -->", svg, out)
out = out.replace("Edit this file, not manual.html.", "Generated from manual.src.html; do not edit.")
open(os.path.join(d, "manual.html"), "w").write(out)
EOF

chromium --headless=new --no-sandbox --disable-gpu --no-pdf-header-footer \
    --print-to-pdf="$ROOT/docs/manual/Thrift Store FM Manual.pdf" \
    "file://$ROOT/docs/manual/manual.html" 2> /dev/null
echo "docs/manual/Thrift Store FM Manual.pdf"
