# 06: Bestaande emulaties, open-source code, community en plugin-route

Labels: **[bevestigd]** primaire bron of broncode gezien, **[waarschijnlijk]** afgeleid of meerdere aanwijzingen, **[onbekend]** niet gevonden of tegenstrijdig.

## 0. Modelnaam
"PPS-480" bestaat niet. Bedoeld is de **Yamaha PortaSound PSS-480** (1988) [bevestigd]. De PSS-580 is dezelfde machine in een andere kleur [bevestigd: PSS-Revive-wiki, Reverb Machine, MAME]. PSS-680 en PSS-780 hebben dezelfde klankopwekking, plus 61 toetsen, pitch bend en drumpads [bevestigd: PSS-Revive-wiki].

## 1. Chips
| Chip | Naam | Wat | Bron |
|---|---|---|---|
| YM3420B(F) | OPU | 65C02-SoC met 2-op FM, 256 B RAM, 16 KB interne ROM, MIDI-UART, DAC | MAME `ympsr16.cpp`, dtech.lv |
| YM3419(B) | RYP7 | Drum-rompler met externe ROM, 8-bit en 12-bit packed samples, stereo-DAC | MAME, dtech.lv |
| XE418C0-077 | programma-ROM, 2 Mbit | gedumpt in MAME | MAME |
| XE402A0-611 | wave-ROM, 1 Mbit | gedumpt in MAME | MAME |

- De PSS-480 heeft geen OPLL; die zit in PSS-140/170/270 [bevestigd].
- Viens (Plogue), KVR, 1-6-2018: *"the PSS360 uses an OPL2 (Similar, a few differences) and the PSS480 has an OPU. Again similar, but not quite."* [bevestigd]
- De README van Yamaha-PortaSound-Studio noemt de chip "OPLL-P". OPLL-P is de YMF281, een andere chip [waarschijnlijk fout].
- MAME noteert een kristal van 5,5 MHz; de interne deler is daar gegokt [deler onbekend].
- Volgens dtech.lv klinkt de AD-versie iets beter dan de BF-versie [één bron].
- Voice-sysex volgens portasound-js (`src/portasound.js`). Per operator: fine detune, multiplier (16), TL (0-99), level key scaling hi/lo, rate key scaling (4), AR (64), AM-enable, coarse-detune-enable, D1R (64), golfvorm (4), D2R (64), D1L (16), RR (16), sustain release rate (16). Globaal: feedback (8), PMS (8), AMS (4), vibrato delay (128), vibrato enable, sustain enable. De envelope is van het OPM/OPZ-type en de golfvormen lijken op OPL2: een mengchip [waarschijnlijk, eigen afleiding].

## 2. Bestaande emulaties
- **Geen FM-emulatie van de PSS-480 of de OPU gevonden** [bevestigd voor zover zoekbaar: GitHub-zoeken op "YM3420" vindt alleen MAME en forks].
- **MAME `src/mame/yamaha/ympsr16.cpp`** (BSD-3, AJR): skelet met `MACHINE_NO_SOUND | MACHINE_NOT_WORKING`. Dekt PSR-16/36 en PSS-480/580/680/780. PSS-480 toegevoegd in juni 2022.
- **Reverb Machine PS-48:** 100 fabrieksklanken gesampled, USD 30, Kontakt 6+ en Decent Sampler. Opnamemethode onbekend.
- **Plogue chipsynth PortaFM** (2018, lanceerprijs USD 29,95):
  - Chips: OPLL plus de varianten OPLL-X en OPLL-P, sinds november 2022 ook OPL2 (YM3812) en OPK2 (YM7129), en een aparte drumcore.
  - Methode: "cycle-accurately emulated FM chip cores" en "Hardware-assisted systematic testing", geen samples. Modelleert DAC-onvolkomenheden en vertragingen van één sample; drie DAC-modi.
  - Formaten: VST3, CLAP en standalone voor Windows, macOS en Linux; AU; AAX.
  - Doelmodellen: PSS-140, PSS-270 en SHS-10, **niet de PSS-480**.
  - Kritiek in de review: maar één laag is vrij te bewerken.
  - CPU-gebruik onbekend.
- **Plogue OPS7 (DX7):** "exactly matching the digitally captured output of the original EGS and OPS chips", met compander en analoge filters apart gemodelleerd.
- **Overige:** GSS-370 (gratis klinkt-als van de PSS-370, Windows 32-bit) en Vintage Emulator Studio (JUCE met MAME erin, AGPL-3, bevat PSS-6/11/12/21/31 maar niet de PSS-480).
- Geen hardware-kloon gevonden.

## 3. Open-source cores
| Project | Licentie | Nauwkeurigheid / CPU | Bruikbaar? |
|---|---|---|---|
| ymfm | BSD-3 | Klinkt gelijk aan het origineel, niet pipeline-exact; licht | **Ja, als basis.** Heeft OPL/OPL2/OPLL/OPQ/OPZ; een nieuwe OPU-familie past in de opzet |
| Nuked-OPLL | GPL-2.0+ | Cycle-accurate op basis van die-shots, zwaar; ook YM2420/YMF281/YM2423 | Alleen als referentie |
| Nuked-OPL3 / Nuked-OPM | LGPL-2.1+ | Cycle-accurate | Referentie voor golfvormen en OPM-envelope |
| emu2413 | MIT | Benaderend | Verkeerde chip |
| MAME W65C02 (`src/devices/cpu/m6502/`), `ymopq.cpp` | BSD-3 | De CPU-core is exact | Voor een eventuele route met de originele firmware |
| Dexed | GPL-3 (MSFA Apache-2.0) | Rekent op de samplerate van de DAW; engines Modern / Mark I / OPL | Voorbeeld van een plugin |
| ADLplug | Eigen code BSL-1.0, onderdelen GPL/LGPL | Keuze tussen snelle en nauwkeurige emulator | Voorbeeld van een plugin |

Geen decap of reverse engineering van de YM3420 of YM3419 gevonden.

PSS-tools:
- **portasound-js** (geen licentiebestand): complete bit-indeling van de voice-sysex.
- **PSS-Revive** (LGPL-variant): voice-units, een wiki en een ROM-voicedump van de PSS-780.
- **Yamaha-PortaSound-Studio** (MIT): `docs/PSS680_SYSEX_SPEC.md`; kritisch lezen.
- artaslove/PSS-680 (MIT) en de Ctrlr-panels van Martin Tarenskeen.
- Patches van Lee Borell, Alfonse en Kéri Ferenc.

## 4. Community
- Het service manual van de PSS-480 bestaat (Engels en Japans, blokschema's, geen volledig schema). Volgens een forumpost begint het sysex-formaat op pagina 16.
- Circuitbenders: de PSS-480 heet daar "unbendable" omdat de DAC in de OPU zit. De rol van pinnen 42 en 46-50 is speculatie en niet bevestigd.
- Geen line-out-mod gevonden.
- Testmodus: B5 + C6 vasthouden bij aanzetten. Test E1-E3, daarna verschijnt "480 04".
- Meningen over het geluid: sterk in bas en pads, "gritty", "noisy"; de drums worden zwakker gevonden dan de FM. Reverb Machine nam opnieuw op vanwege ruis.

## 5. Lessen van andere chip-plugins
1. Laat de chip op zijn eigen samplerate lopen en zet daarna om (ymfm is zo ontworpen; zie `examples/vgmrender`). Gebruik r8brain (MIT) of libsamplerate (BSD-2).
2. Houd de digitale kern en de DAC/analoge uitgang gescheiden, met DAC-modi (Plogue).
3. Ijk tegen echte hardware door testpatches via sysex te sturen en op te nemen (zoals Plogue).
4. Een MIDI-laag boven de chip (ADLplug, PortaFM). Of de originele firmware draaien (VES/MAME), wat de ROM vereist.
5. Presets importeren en exporteren in het originele sysex-formaat (zoals Dexed met .syx).
6. Een snelle en een nauwkeurige core naast elkaar laten kiezen (ADLplug).

## 6. Frameworks
- **JUCE 9:** AGPLv3 of commercieel. Starter is gratis tot USD 20k omzet, Indie kost USD 800 tot 300k, Pro USD 3.500. Levert VST3, AU, AAX, LV2 en standalone; CLAP via clap-juce-extensions (MIT).
- **CLAP + clap-wrapper:** beide MIT. Levert VST3, AUv2/v3, AAX en standalone.
- **iPlug2:** zlib-achtige licentie; Linux-ondersteuning zwakker [waarschijnlijk].
- **DPF:** ISC. Levert LV2, VST2, VST3 en CLAP, maar geen AU.
- De VST3 SDK is sinds v3.8 MIT; GPLv3 of de oude Steinberg-licentie bestaan niet meer.
- Validatie: pluginval (GPL-3, alleen als tool), de Steinberg-validator, clap-validator (MIT).
- Bouwen: CMake + Ninja. Een bouwscript en `docs/BUILD_WINDOWS.md` in de repo voor de Windows-pc; GitHub-workflows hooguit met de hand.

## 7. Aanbeveling
**Core:** eigen OPU-model in ymfm-stijl (BSD-3), als nieuwe chipfamilie naast OPL en OPZ. Nuked-cores alleen als leesreferentie, zodat commercieel uitbrengen mogelijk blijft.
- Core op eigen samplerate (afgeleid van het 5,5 MHz-kristal, deler nog onbekend), daarna resamplen met r8brain (MIT).
- DAC en analoge uitgang als aparte trap.
- Kalibreren tegen de echte PSS-480: testpatches via sysex, opnemen.
- Eerst een eigen MIDI-laag; de originele firmware draaien op MAME's W65C02-core kan later, voor de begeleiding.
- Drum-ROM is van Yamaha: zelf opnemen of de gebruiker zijn eigen dump laten leveren.

**Framework:** JUCE met CMake plus clap-juce-extensions, of volledig permissief CLAP + clap-wrapper + VST3 SDK (alle drie MIT).

Open vragen: open source / gratis closed-source / commercieel? macOS/AU nodig? Alleen klanken of ook begeleiding? Mag de echte PSS-480 via MIDI aangestuurd en opgenomen worden voor kalibratie?

## 8. Bronnen
- MAME-driver: https://github.com/mamedev/mame/blob/master/src/mame/yamaha/ympsr16.cpp
- MAME-licentie: https://github.com/mamedev/mame/blob/master/COPYING
- Chiplijst: http://dtech.lv/techarticles_yamaha_chips.html
- Plogue PortaFM: https://plogue.com/products/chipsynth-portafm.html
- Viens over de OPU op KVR: https://www.kvraudio.com/forum/viewtopic.php?p=7090840
- PortaFM-update 2022: https://sonicstate.com/news/2022/11/22/chipsynth-portafm-updated/
- PortaFM-review: https://www.musicradar.com/reviews/plogue-chipsynth-portafm
- Plogue OPS7: https://synthtopia.com/?p=126197 en https://cdm.link/2021/09/plogue-has-made-a-chip-perfect-emulation-of-the-yamaha-fm-synth-line/
- Circuitbenders YM3420-thread: https://www.circuitbenders.co.uk/forum/index.php?msg=15132
- Reverb Machine PS-48: https://reverbmachine.com/sounds/ps48-yamaha-pss-480-samples/
- Vintage Emulator Studio: https://github.com/antoniograzioli/VintageEmulatorStudio
- portasound-js: https://github.com/mmontag/portasound-js
- PSS-Revive en wiki: https://github.com/BobanSpasic/PSS-Revive en https://github.com/BobanSpasic/PSS-Revive/wiki
- Yamaha-PortaSound-Studio: https://github.com/Gouldin84/Yamaha-PortaSound-Studio
- Service manual-thread: https://yamahamusicians.com/forum/threads/yamaha-pss-480-and-pss-580-service-manual.13194/
- ymfm: https://github.com/aaronsgiles/ymfm
- Nuked-cores: https://github.com/nukeykt/Nuked-OPLL , https://github.com/nukeykt/Nuked-OPL3 , https://github.com/nukeykt/Nuked-OPM
- emu2413: https://github.com/digital-sound-antiques/emu2413
- Dexed: https://github.com/asb2m10/dexed
- ADLplug: https://github.com/jpcima/ADLplug
- JUCE-licentie: https://github.com/juce-framework/JUCE/blob/master/LICENSE.md en https://juce.com/get-juce/
- VST3 SDK: https://github.com/steinbergmedia/vst3sdk
- clap-wrapper: https://github.com/free-audio/clap-wrapper
- DPF: https://github.com/DISTRHO/DPF
- pluginval: https://github.com/Tracktion/pluginval
- clap-validator: https://github.com/free-audio/clap-validator
- r8brain: https://github.com/avaneev/r8brain-free-src
- Keen On Keys over de PSS-480: https://www.matrixsynth.com/2021/05/yamaha-pss-480-part-1-fm-synthesizer.html
- Meningen over het geluid: https://bandpass.substack.com/p/lost-in-the-dream-the-beauty-of-yamahas
