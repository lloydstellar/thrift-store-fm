#!/usr/bin/env python3
"""Writes packaging/THIRD-PARTY-NOTICES.txt: the licences of all code and fonts
that end up in the plug-in, for the release packages.

Usage (after a configure, so JUCE and ymfm are in build/_deps):
  python3 scripts/make_notices.py build/_deps packaging/THIRD-PARTY-NOTICES.txt
"""
import os
import sys

DEPS, OUT = sys.argv[1], sys.argv[2]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JUCE = os.path.join(DEPS, "juce-src", "modules")

# (title, what it is used for, licence file or None)
ENTRIES = [
    ("JUCE 9.0.6", "plug-in framework, AGPL-3.0 (see LICENSE.txt)", None),
    ("ymfm", "FM engine of the chip model", os.path.join(DEPS, "ymfm-src", "LICENSE")),
    ("jc303 (David Lowenfels)", "TB-303, Wasp and MS-20 filters, AGPL-3.0-or-later (see LICENSE.txt)", None),
    ("Open303 (Robin Schmidt), via jc303", "helper functions of the jc303 filters", os.path.join(ROOT, "third_party/jc303/LICENSE")),
    ("math_approx (Jatin Chowdhury), via jc303", "fast maths for the diode ladder", os.path.join(ROOT, "third_party/jc303/LICENSE-math_approx")),
    ("Mz101 (Simon Moscrop)", "SH-101 filter, AGPL-3.0 (see LICENSE.txt)", None),
    ("MoogLadders (Dimitri Diakopoulos)", "Moog ladder filter", os.path.join(ROOT, "third_party/moogladders/LICENSE")),
    ("Barlow and Barlow Condensed fonts", "interface lettering", os.path.join(ROOT, "assets/fonts/OFL.txt")),
    ("VST3 SDK (Steinberg), via JUCE", "VST3 format", os.path.join(JUCE, "juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt")),
    ("Audio Unit SDK (Apple), via JUCE", "Audio Unit format (macOS)", os.path.join(JUCE, "juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt")),
    ("LV2", "LV2 format (Linux)", os.path.join(JUCE, "juce_audio_processors_headless/format_types/LV2_SDK/lv2/COPYING")),
    ("lilv", "LV2 hosting library in JUCE", os.path.join(JUCE, "juce_audio_processors_headless/format_types/LV2_SDK/lilv/COPYING")),
    ("serd", "LV2 hosting library in JUCE", os.path.join(JUCE, "juce_audio_processors_headless/format_types/LV2_SDK/serd/COPYING")),
    ("sord", "LV2 hosting library in JUCE", os.path.join(JUCE, "juce_audio_processors_headless/format_types/LV2_SDK/sord/COPYING")),
    ("sratom", "LV2 hosting library in JUCE", os.path.join(JUCE, "juce_audio_processors_headless/format_types/LV2_SDK/sratom/COPYING")),
    ("zlib, via JUCE", "compression", os.path.join(JUCE, "juce_core/zip/zlib/LICENSE")),
    ("libpng, via JUCE", "PNG images", os.path.join(JUCE, "juce_graphics/image_formats/pnglib/LICENSE")),
    ("libjpeg, via JUCE", "JPEG images. This software is based in part on the work of the Independent JPEG Group.", None),
    ("libwebp, via JUCE", "WebP images", os.path.join(JUCE, "juce_graphics/image_formats/libwebp/COPYING")),
    ("HarfBuzz, via JUCE", "text shaping", os.path.join(JUCE, "juce_graphics/fonts/harfbuzz/COPYING")),
    ("SheenBidi, via JUCE", "bidirectional text", os.path.join(JUCE, "juce_graphics/unicode/sheenbidi/LICENSE")),
    ("LunaSVG, via JUCE", "SVG drawing", os.path.join(JUCE, "juce_graphics/drawables/lunasvg/LICENSE")),
    ("PlutoVG, via JUCE", "SVG drawing", os.path.join(JUCE, "juce_graphics/drawables/lunasvg/plutovg/LICENSE")),
    ("FLAC, via JUCE", "audio file support", os.path.join(JUCE, "juce_audio_formats/codecs/flac/Flac Licence.txt")),
    ("Ogg, via JUCE", "audio file support", os.path.join(JUCE, "juce_audio_formats/codecs/ogg/COPYING")),
    ("Vorbis, via JUCE", "audio file support", os.path.join(JUCE, "juce_audio_formats/codecs/vorbis/COPYING")),
    ("Opus, via JUCE", "audio file support", os.path.join(JUCE, "juce_audio_formats/codecs/opus/opus/COPYING")),
    ("libopusenc, via JUCE", "audio file support", os.path.join(JUCE, "juce_audio_formats/codecs/opus/libopusenc/COPYING")),
    ("opusfile, via JUCE", "audio file support", os.path.join(JUCE, "juce_audio_formats/codecs/opus/opusfile/COPYING")),
    ("CHOC (Julian Storer), via JUCE", "JUCE helper library", os.path.join(JUCE, "juce_javascript/choc/LICENSE.md")),
]

parts = ["""THRIFT STORE FM - THIRD-PARTY NOTICES
=====================================

Thrift Store FM is licensed under the GNU Affero General Public License v3
(LICENSE.txt). It contains code and fonts from the projects below. Their
copyright notices and licences follow.
"""]
for title, use, path in ENTRIES:
    parts.append("\n\n" + "-" * 76 + f"\n{title}\n{use}\n" + "-" * 76 + "\n")
    if path:
        with open(path, encoding="utf-8", errors="replace") as f:
            parts.append("\n" + f.read().strip() + "\n")
with open(OUT, "w", encoding="utf-8", newline="\n") as f:
    f.write("".join(parts))
print(OUT)
