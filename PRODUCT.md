# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

The plugin UI itself will be built in JUCE (desktop plugin window inside a DAW: VST3, AU, LV2, standalone). Design mockups and documents are HTML.

## Users

Music producers working in a DAW who want a quick lo-fi FM sound: pick a preset, tweak a few things, move on. Recognising the Yamaha PSS-480 is a bonus, not a requirement. Confirmed by the owner (5 December 2026).

## Product Purpose

Thrift Store FM reproduces the FM sound of the Yamaha PortaSound PSS-480 (1988), a cheap home keyboard with a 2-operator FM chip, as a software instrument. Success: it sounds like the keyboard and is as quick to use as the keyboard's own panel.

## Positioning

No other emulation of this chip exists. The model is built from the keyboard's own firmware, which runs in an emulator and checks the plugin register by register, so the presets and the behaviour (velocity, vibrato delay, sustain, reverb, portamento, voice stealing) come from the instrument itself.

## Operating Context

Used inside a DAW plugin window next to other plugins, often while a track plays. The keyboard's own workflow is the reference: choose one of 100 numbered voices, switch VIBRATO / SUSTAIN / REVERB / PORTAMENTO, and edit the sound with the DIGITAL SYNTHESIZER section.

## Capabilities and Constraints

- 100 factory voices, 12-voice polyphony, 2 operators per voice, one fixed algorithm, four waveforms.
- Main screen: the controls of the real keyboard: voice selection, the nine DIGITAL SYNTHESIZER parameters (attack, decay and frequency per operator, feedback, modulation level, total level), and the VIBRATO, SUSTAIN, REVERB and PORTAMENTO switches. Confirmed by the owner.
- A second page holds every parameter of the sysex voice format that the keyboard panel hides (detune, waveforms, key scaling, D1R/D1L/D2R/RR/SRR, PMS/AMS, vibrato delay). Confirmed by the owner.
- Global settings: pitch bend range, tuning, analog output stage, output gain.
- FM sound only. No drums, no auto-accompaniment.
- Undecided: window size and resizing, sysex import/export placement, preset browser beyond the 100 voices.

## Brand Commitments

- Product name "Thrift Store FM", maker "Lloyd Stellar".
- Logo: `assets/logo.png`, by the owner: "Lloyd Stellar" in white above "Thrift Store FM" in glowing blue (#0077F5) with a small orange (#CF731F) triangle accent, on near-black navy (#08090E). The owner asked that the interface use the same background color as the logo.
- The owner modelled the logo loosely on Yamaha's Music Station logo and colors. The names "PSS-480", "PortaSound" and "Yamaha" stay out of product naming and branding; the PSS-480 may be named as the inspiration in texts.

## Evidence on Hand

- Logo: `assets/logo.png`.
- Panel screenshot of Martin Tarenskeen's Ctrlr editor and the decoded panel layout: `reference/ctrlr-panel/` (local only) and `docs/reference-material.md`.
- PSS-480 owner's manual with panel drawings: `research/05-features-midi/downloads/` (local only).
- Legowelt demo recordings: `reference/legowelt/demos/` (local only).
- No user testimonials, reviews or press exist. Do not invent any.

## Product Principles

1. The keyboard's own workflow comes first: a voice number and a few big switches, then the synth section.
2. Authenticity is the selling point: everything on screen corresponds to something the real chip or firmware does.
3. Fast for producers: the most used controls are visible without paging or menus.
4. Depth is available but out of the way.
