# Het OPU-model: wat vastligt en wat gegokt is

De YM3420 "OPU" heeft geen datasheet, geen chipfoto en geen bestaande emulatie. Het model in `src/core/OpuChip.cpp` en `src/core/Firmware.cpp` is opgebouwd uit vier bronnen:

1. **De firmware van de PSS-480** (ROM XE418C0, openbaar gedumpt): de disassembly, plus de firmware zelf draaiend in een emulator (zie onder).
2. **ymfm** (Aaron Giles, BSD-3). De FM-engine is gemeten aan andere Yamaha-chips: log-sinus- en exp-tabellen, envelope-stappen, feedback. Wij gebruiken die engine met een eigen registerklasse.
3. **Het schema** (MAMEdev-forum, jbevren), voor de analoge uitgangstrap.
4. **Opnames** (later, fase 3): de PS-48 samplepack, lokaal in `reference/`.

## De firmware in een emulator

`research/04-firmware/tools/fwemu.py` draait de originele 65C02-firmware op py65, met net genoeg hardware om MIDI te ontvangen: geheugenkaart, bankwisseling, de vier timers van de chip, de MIDI-UART, en het toetsenbord en de paneelknoppen (actief laag, uitgelezen op `$0318`). Alle schrijfacties naar `$0200-$02FF` worden gelogd. Met `call()` roep je een firmwareroutine rechtstreeks aan; `call(emu, 0xE815, {0x03: 1})` zet de MIDI-modus op 99.

`research/04-firmware/tools/compare_firmware.py` stuurt hetzelfde MIDI-script door de echte firmware en door `pss480-regtrace` (onze firmwarelaag) en vergelijkt de registers van alle gebruikte kanalen. **Stand 5 december: presets 1-99 komen register voor register overeen**, met noten, velocity, sustain (CC64), pitch bend en vibrato (CC1).

Gebruik (met een venv waarin `py65` staat):

```sh
python -I research/04-firmware/tools/compare_firmware.py <rom.bin> build/pss480-regtrace [voices]
```

## Vastgesteld (firmware en emulator)

| Onderdeel | Hoe het werkt | Bron |
|---|---|---|
| Presets | 100 × 32 bytes op `0x0EACB` | ROM |
| Standaard VIBRATO/SUSTAIN per preset | aparte tabel op `0x0C956` (bit 7 / bit 6) | ROM, `sub_C870` |
| Operatorregisters | `basis + slot`, slot = `(ch>>1) \| (oneven<<4) \| (carrier<<3)` | `sub_40A3` |
| Kanaalregisters `0x18`-`0x3F` | `basis + (ch>>1)`, databit 7 kiest het oneven kanaal | `sub_40D2`, `$4308` |
| Key-on `0x08` | bits 3/4 even kanaal, 5/6 oneven kanaal, bits 0-2 paar | `$C9C1` |
| Toonhoogte | 13-bit F-number + block; MIDI-noot n → block n/12-1; 32 fijnstappen per halve toon | `sub_4256` |
| Level key scaling | twee tabellen van 16 curves, verzadigend opgeteld bij TL | `sub_CBA1` |
| Velocity (mode 99) | tabel op `0x0B890`: 0 tot 31 TL-stappen op de carrier | emulator, daarna in ROM gevonden |
| MELODY VOL (mode 00) | carrier + (9 - vol) × 4 TL-stappen; tabel op bank 2 `$4008` | emulator |
| **REVERB** | **bit 7 van het TL-register**, op beide operators. De reverb zit in de chip. | emulator: paneelknop |
| SUSTAIN / CC64 | schakelt RR naar SRR, op alle kanalen zodra hij omgaat, en bij elke key-off. Een note-on zet alleen de carrier terug op de gewone RR. | emulator |
| VIBRATO / CC1 | schrijft PMS/AMS meteen op alle kanalen | emulator |
| Vibratovertraging | teller = 2 × VDT ticks van timer 3 (745 samples, 13 ms): ongeveer 26 ms per eenheid | `sub_C93B`, emulator |
| Pitch bend (mode 99) | alleen de MSB; stappen = (MSB - 64) × 6, MSB 127 telt als +64; bereik dus precies ±12 halve tonen | emulator |
| PORTAMENTO | per noot: een nieuwe noot glijdt vanaf de vorige noot, lineair in toonhoogte, 12 fijnstappen per update, ongeveer 1500 fijnstappen per seconde (snelheid 3) | emulator |
| Stemtoewijzing | laagste vrije kanaal (ook als het nog uitklinkt); als alle 12 bezet zijn, de oudste noot | emulator, alle presets |
| Registers `0x0A`-`0x0F` | vier timers: `0x0A` (bits 7-6 kiezen de timer) + `0x0B` = periode, `0x0C`-`0x0F` = bevestigen. Geen klank. | IRQ-handler `$EF30` |
| Timers tellen in samples | de tempotabel (bank 3 `$45E6`/`$46DE`) klopt bij 24 ticks per kwartnoot binnen 1,4% met eenheden van één FM-sample | ROM |
| LFO-registers | `0x16` = snelheid (0x2E), `0x17` = diepte met bit 7 als keuze PM/AM (AM 0x0B, PM 0x1F), `0x1E` = golfvorm (2). Zelfde adressen als LFO #2 van de OPZ. Eén keer gezet bij het opstarten. | init `$C8B4` |

Bijzonderheden die we bewust niet overnemen:
- Preset 0 (Synth Brass) gebruikt in mode 99 de kanalen om de beurt in plaats van het laagste vrije kanaal. Alleen die preset; een eigenaardigheid van de firmware.
- Vlak voor elke key-on zet de firmware de carrier-RR heel kort op 15. Wij schrijven alles in hetzelfde sample, dus dat korte moment valt weg.
- Registers `0x10`-`0x15` krijgen bij het opstarten de waarde 5. Functie onbekend.

## Afgeleid (waarschijnlijk)

**Samplerate 57.292 Hz** (5,5 MHz / 96). Met een fase-accumulator van 2^23 geeft MIDI-noot 69 (block 4, F-number 4027) 440,05 Hz. Bij de delers 64, 72 en 128 komt er geen macht van twee uit. Deler 96 past bij 24 operators × 4 klokken. De tempotabel bevestigt het onafhankelijk (timers in eenheden van een sample).

**Fase:** `(fnum << block) >> 3` in het 10.10-formaat van ymfm.

**Golfvormen:** de vier OPZ-golfvormen (sinus, sinus², halve sinus, halve sinus²); Yamaha's namen in de handleiding zijn die van de OPZ.

**Envelope:** OPM-stijl. Rates zijn 6 bits, dus effectieve rate = rate + KSR (de OPM verdubbelt een 5-bit rate). RR: 4 × RR + 2. Envelope-klokdeler 3.

**TL:** 7 bits, 0,75 dB per stap (OPM).

**DT2:** één stap van +600 cent, gelijk aan DT2=1 op de OPM.

**Somclipping:** kanalen (14 bits) opgeteld en verzadigd op 16 bits. Past bij de waarschuwing in de handleiding over vervorming bij TOTAL LEVEL ≥ 90.

## Gegokt (te kalibreren in fase 3)

| Onderdeel | Keuze nu | Waarom |
|---|---|---|
| LFO-snelheid | 5,6 Hz driehoek | het register bevat 0x2E, maar met de schaal van OPM/OPZ zou dat 0,006 Hz zijn; de schaal van de OPU is dus anders |
| LFO-diepte | PM zoals de OPN (vertaald naar 13 bits), AM zoals ymfm's OPQ | met OPM-schaling en PMD 0x1F zou vibrato maar ±3 tot ±6 cent zijn; meten aan opnames |
| REVERB-gedrag | OPQ-reverb van ymfm: vanaf -18 dB in de release een trage rate (5 × 4) | de vlag is vastgesteld, het effect in de chip niet |
| DT1 boven magnitude 3 | som van kleinere detunes, zoals ymfm voor de OPQ | OPU heeft teken + 3 bits, OPM maar 2 |
| Portamento bij andere snelheden | alleen snelheid 3 gemeten | de snelheid zit in het paneelmenu |
| DECAY-schuif op het paneel | werkt op D2R | niet nagegaan in de emulator |
| DAC | geen extra kwantisatie | resolutie en type onbekend |
| Absolute tijdsduur van timers | 1 tick = 1 sample van 57.292 Hz | afgeleid uit de tempotabel; samen met de samplerate te controleren aan opnames |

## Analoge trap (uit het schema)

`AnalogStage` draait op de chip-samplerate, vóór het resamplen:

- RC-laagdoorlaat 2,2 kΩ / 10 nF: 7,23 kHz
- koppelcondensator 1 µF in 47 kΩ: 3,4 Hz hoogdoorlaat
- mixer 47 kΩ // 220 pF: 15,4 kHz laagdoorlaat, inverterend
- koppeling naar de volumepot: ongeveer 16 Hz hoogdoorlaat

Nog niet gemodelleerd: de AN7148-eindtrap, clipping van de 4558-opamps op 5 V, ruis, de luidspreker.
