# Het OPU-model: wat vastligt en wat gegokt is

De YM3420 "OPU" heeft geen datasheet, geen chipfoto en geen bestaande emulatie. Het model in `src/core/OpuChip.cpp` en `src/core/Firmware.cpp` is opgebouwd uit drie bronnen:

1. **De firmware van de PSS-480** (ROM XE418C0, openbaar gedumpt). Daaruit komt wat de chip krijgt: registeradressen, presets, de F-number-tabel en de key scaling. Dit deel is exact.
2. **ymfm** (Aaron Giles, BSD-3). De FM-engine is gemeten aan andere Yamaha-chips: log-sinus- en exp-tabellen, envelope-stappen, feedback. Die aanpak hebben we overgenomen, met een eigen registerklasse.
3. **Het schema** (MAMEdev-forum, jbevren). Daar komen de waarden voor de analoge uitgangstrap vandaan.

Wat niet uit die drie te halen is, is ingevuld met de meest verwante chip. Hieronder staat per onderdeel hoe zeker het is. Kalibratie gebeurt later tegen de PS-48 samplepack van Reverb Machine (lokaal in `reference/`, nooit in git).

## Uit de firmware (zeker)

| Onderdeel | Bron in de ROM |
|---|---|
| 100 presets, 32 bytes per voice | tabel op file-offset `0x0EACB` |
| Registerindeling operators: `basis + slot`, slot = `(ch>>1) \| (oneven<<4) \| (carrier<<3)` | `sub_40A3` |
| Kanaalregisters `0x18`-`0x3F`: `basis + (ch>>1)`, databit 7 kiest het oneven kanaal | `sub_40D2`, `$4308` |
| Key-on via `0x08`: bits 3/4 even kanaal, bits 5/6 oneven kanaal, bits 0-2 paar | `$C9C1`-`$CA16` |
| F-number: 13 bits, verdeeld over `0x28` (bits 6-10), `0x30` (bits 0-5), `0x38` (bits 11-12 en block) | `sub_4256`, `$4308` |
| Toonhoogte: MIDI-noot n heeft block n/12-1, 32 fijnstappen per halve toon | notentabel `$4012`, F-number-tabel `$5D7B` |
| Level key scaling: twee tabellen van 16 curves, verzadigend opgeteld bij TL | `sub_CBA1`, `sub_CC2C` |
| PMS/AMS pas schrijven na de vibrato delay | lus `$43B7` |
| Feedback-register: `(FB & 0x38) \| 0x40` | `sub_C785` |

## Afgeleid (waarschijnlijk)

**Samplerate 57.292 Hz** (5,5 MHz / 96). Met een fase-accumulator van 2^23 geeft MIDI-noot 69 (block 4, F-number 4027) 440,05 Hz. Bij de delers 64, 72 en 128 komt er geen macht van twee uit. Deler 96 past bij 24 operators (12 stemmen × 2) met 4 klokken per operator, zoals bij de OPLL.

**Fase:** `(fnum << block) >> 3` in het 10.10-formaat van ymfm. Dat volgt rechtstreeks uit de samplerate hierboven.

**Golfvormen:** de vier OPZ-golfvormen (sinus, sinus², halve sinus, halve sinus²). Yamaha's namen in de handleiding zijn precies die van de OPZ; de vorm komt uit ymfm's OPZ-code.

**Envelope:** OPM-stijl (AR, D1R, D1L, D2R, RR). De rates zijn 6 bits, dus effectieve rate = rate + KSR in plaats van 2 × rate + KSR zoals bij de OPM. RR is 4 bits: 4 × RR + 2. Envelope-klokdeler 3, zoals OPM en OPQ.

**TL:** 7 bits, 0,75 dB per stap (OPM).

**DT2:** één stap van +600 cent, gelijk aan DT2=1 op de OPM.

**SUSTAIN:** bij het loslaten van een toets schrijft de firmware SRR in plaats van RR, als SUSTAIN of CC64 aan staat. De handleiding noemt CC64 in mode 99 "sustain on/off"; dat is dus dezelfde schakelaar, geen houdpedaal.

**Somclipping:** de kanalen (elk 14 bits) worden opgeteld en verzadigd op 16 bits. Bij 12 luide stemmen clipt dat. Dat past bij de waarschuwing in de handleiding dat akkoorden vervormen bij TOTAL LEVEL ≥ 90 en MELODY VOL 9.

## Gegokt (instelbaar, te kalibreren)

| Onderdeel | Keuze nu | Waarom |
|---|---|---|
| DT1 boven magnitude 3 | som van kleinere detunes, zoals ymfm voor de OPQ | OPU heeft teken + 3 bits, OPM maar 2 bits |
| LFO-snelheid | 5,6 Hz driehoek | onbekend register; vibrato van PortaSound-keyboards ligt rond 5-6 Hz |
| LFO-diepte | PM zoals de OPN (vertaald naar 13-bit F-number), AM zoals ymfm's OPQ | verwante chips |
| Vibrato delay | 10 ms per eenheid | de timer van de firmware is niet nagerekend |
| Velocity | carrier-TL + (127 - velocity) / 4 | de volumeterm van de firmware is nog niet ontleed |
| REVERB | OPQ-reverb van ymfm: vanaf -18 dB in de release een trage rate (5 × 4) | er is geen effectchip, en de OPQ heeft precies zo'n trap; het echte register is onbekend |
| DECAY-schuif op het paneel | werkt op D2R | in bijna alle presets is D1L = 0, dus D2R is de decay die je hoort |
| DAC | geen extra kwantisatie | resolutie en type onbekend |
| Registers `0x0A`-`0x0F` | genegeerd | `0x0A`/`0x0B` komen uit tabellen, `0x0C`-`0x0F` krijgen 7; functie onbekend (mogelijk niveaus van CHA-CHD) |
| Bit 6 van `0x20` | uitgang aan | de firmware zet hem altijd |

## Analoge trap (uit het schema)

`AnalogStage` draait op de chip-samplerate, vóór het resamplen:

- RC-laagdoorlaat 2,2 kΩ / 10 nF: 7,23 kHz
- koppelcondensator 1 µF in 47 kΩ: 3,4 Hz hoogdoorlaat
- mixer 47 kΩ // 220 pF: 15,4 kHz laagdoorlaat, inverterend
- koppeling naar de volumepot: ongeveer 16 Hz hoogdoorlaat

Nog niet gemodelleerd: de AN7148-eindtrap, clipping van de 4558-opamps op 5 V, ruis, de luidspreker.
