# Onderzoek 01: de FM-geluidschip van de Yamaha PSS-480

Stand: 5 december 2026. Labels: **[B] Bevestigd** (primaire bron, of twee onafhankelijke bronnen), **[W] Waarschijnlijk** (afgeleid, met de redenering erbij), **[O] Onbekend**. Downloads staan in `downloads/`.

## 0. Modelnaam
[B] Het model heet **PSS-480** (PortaSound). "PPS-480" is een typfout. [B] De PSS-580 is hetzelfde instrument in een andere kleur: MAME noemt de machine "PortaSound PSS-480 / PSS-580" met dezelfde ROM.
Bronnen: https://github.com/mamedev/mame/blob/master/src/mame/yamaha/ympsr16.cpp (`downloads/mame_ympsr16.cpp`) en https://yamahamusicians.com/forum/threads/yamaha-pss-480-and-pss-580-service-manual.13194/

## 1. Welke chips maken het geluid

### 1.1 YM3420 "OPU"
[B] Yamaha omschrijft de chip als "CPU and FM Tone Generator". In één behuizing zitten een 65C02-achtige CPU, 256 B RAM, 16 KB interne ROM (volgens MAME mogelijk alleen gebruikt op de PSR-36), een MIDI-UART, een DAC en de FM-generator.
Bronnen: MAME `ympsr16.cpp` (AJR, commit eb41b73) en https://www.dtech.lv/techarticles_yamaha_chips.html

[B] Twee uitvoeringen: **YM3420AD** en **YM3420BF** (QFP100; BF heeft code XE032A00). Pinouts verschillen iets. Volgens d-tech "seems to have slightly higher audio quality" de AD-versie (indruk, geen meting). Op een PSS-480 uit het circuitbenders-forum stond "YM 3420B" (https://www.circuitbenders.co.uk/forum/index.php?topic=689.0).

[B] Pinout van de BF, nagetekend door d-tech (`downloads/dtech_YM3420_OPU_pinout.png`):

| Pin | Naam | Functie |
|---|---|---|
| 93/94 | XI/XO | kristal, **5,5 MHz** in de PSS-480 |
| 42 | TB | analoge mono-uitgang naar een externe opamp |
| 46 | FB | feedback, hoort bij die opamp |
| 41/43 | AVDD/AGND | aparte analoge voeding |
| 47-50 | CHD, CHC, CHB, CHA | "Outputs", functie onbekend |
| 58 | MUTE | muting-uitgang |
| 30/31 | MIDI IN/OUT | ingebouwde UART |

MAME noemt ook 5,5 MHz ("XTAL value from PSS-480"). De CPU-deler /4 is daar een gok.

[O] Wat CHA t/m CHD doen, is onduidelijk. Op het forum (https://www.circuitbenders.co.uk/forum/index.php?topic=2409.0) noemt de een ze "4 separate outputs", de ander "individual outputs for each carrier operator". In het d-tech-schema lijken ze los te hangen.

### 1.2 Andere instrumenten met de YM3420
[B] PSS-480, 580, 680, 780, PSR-16, PSR-36 en DSR-500 (d-tech, MAME, PSS-Revive-wiki: https://github.com/BobanSpasic/PSS-Revive/wiki/PSS-x80-hardware-and-software).
[W] Een forumpost beweert dat de PSR-16 een YM7137 (OPJ) heeft, maar MAME en d-tech zeggen YM3420AD.
[B] Andere chips in andere PSS-modellen:
- PSS-140, 170 en 270: YM2413 (OPLL)
- PSS-460, 470, 560 en 570: YM3812 (OPL2)
- PSS-280, 290, 380 en 390: YM7116 of YM7129 (OPK/OPK2)
- PSS-80, 100 en 125: YM3427

Zie ook https://github.com/tildearrow/furnace/discussions/2203. De claim "OPLL-P" in Gouldin84/Yamaha-PortaSound-Studio heeft geen bron en past niet bij de parameterset.

### 1.3 Drums: YM3419 "RYP7"
[B] De drums zijn PCM uit een aparte chip met een eigen ROM:
- MAME: "YM3419AD (XE193A00) or YM3419BF (XF026A00) RYP7 rhythm generator, which has its own external ROM".
- d-tech: 8-bit lineair of 12-bit packed, stereo panning, maximaal 63 golfvormen, interne stereo-DAC.
- Handleiding PSS-480: maximaal 8 drumklanken tegelijk. Alleen de drums staan in stereo; "the FM voices are all centered".

[B] ROM's volgens MAME:
- Drums: xe402a0-611 (uPD23C1000C, 128 KB, CRC32 e0f6f612)
- Programma: xe418c0-077 (uPD23C2001C, 256 KB, CRC32 1e9a1933)

[O] Samplerate en het exacte "12bit packed"-formaat van de RYP7 niet gevonden. "Ongeveer 22 kHz" (Stereo Ninja) is een vermoeden. Referentie: de YM2154 "RYP4", die MAME wel emuleert (`src/devices/sound/ym2154.cpp`).

## 2. Architectuur van de FM-generator
Primaire bron: de tabel "Exclusive Data Format, FM 2OPERATOR VOICE DATA" in de handleidingen van de PSS-480 (pagina "Add-1") en de PSS-680 (pagina 41). Scan: `downloads/pss680_manual_p45_sysex_voice_format.png`. Let op: dit is het dataformaat van de firmware, niet per se de registermap van de chip.

### 2.1 Operators en polyfonie
- [B] 2 operators per stem: op1 (modulator, met feedback) stuurt op2 (carrier). Eén vast algoritme.
- [B] 12 stemmen; in Sound Source mode multitimbraal over MIDI-kanaal 1-15.
- [B] De FM-uitgang is mono.
- [O] Of de chip meer kanalen heeft dan de firmware gebruikt, is onbekend.

### 2.2 Parameters
Per operator:

| Veld | Bits | Opmerking |
|---|---|---|
| MUL | 4 | 0 = een octaaf lager, 1 = normale toonhoogte |
| DT1 | teken + 3 | fijne detune |
| DT2 | 1 | +600 cent |
| TL | 7 | 0 = paneelwaarde 99; 99 en hoger = paneelwaarde 00 |
| AR, D1R, D2R | elk 6 | 0-63 |
| D1L, RR, SRR | elk 4 | SRR is de release als sustain aan staat |
| RKS | 2 | rate key scaling |
| LKS(LO), LKS(HI) | elk 4 | 16 curves, onder en boven C3 |
| AMEN | 1 | AM aan/uit |
| SIN TBL | 2 | golfvorm, zie 2.4 |

Per voice: FB (3 bits), PMS (3), AMS (2), VDT (7), V (vibrato aan/uit) en S (sustain aan/uit).

[B] Op het paneel alleen ATTACK, DECAY en FREQUENCY per operator, plus FEEDBACK, MOD. LEVEL (0-99) en TOTAL LEVEL (0-99). Handleiding: "the preset voices use other internal parameters ... (whose values cannot be altered)". [O] Of DECAY op D1R, D2R of allebei werkt.

### 2.3 Vergelijking met OPM/OPZ

| PSS-byte | Indeling PSS | OPM/OPZ-register | Indeling OPM/OPZ |
|---|---|---|---|
| 1/2 | DT1(7-4) MUL(3-0) | $40 | DT1(6-4) MUL(3-0) |
| 3/4 | x TL(6-0) | $60 | x TL(6-0) |
| 7/8 | RKS(7-6) AR(5-0) | $80 | KS(7-6) AR(4-0) |
| 9/10 | AMEN DT2 D1R(5-0) | $A0 | AMEN D1R(4-0) |
| 11/12 | SINTBL(7-6) D2R(5-0) | $C0 | DT2(7-6) D2R(4-0) |
| 13/14 | D1L RR | $E0 | D1L RR |
| 15 | x x FB(5-3) x x x | $20 | RL FB(5-3) CON |
| 16 | x PMS(6-4) x x AMS | $38 | x PMS(6-4) x x AMS |

[W] Waarschijnlijk een operator in OPM/OPZ-stijl. Verschillen:
- Rates 6 bits. Ook bij OPM is de interne effectieve rate 6 bits (2 x R + KS).
- DT1 heeft een groter bereik; de OPQ ook (volgens ymfm).
- DT2 heeft maar 1 stap.
- LKS, VDT en SRR zijn waarschijnlijk firmwarefuncties (niet bevestigd; zie rapport 04, dat LKS in firmware bevestigt).

### 2.4 Golfvormen
[B] Volgens Yamaha: 0 sine, 1 squared sine, 2 sine half wave, 3 squared sine half wave.
[W] Exact de namen en volgorde van W1 t/m W4 van de OPZ. In nukeykt's YM2414-LLE (https://github.com/nukeykt/YM2414-LLE, `opz_lle.c`, op basis van een die-shot) is "squared" de log-sinus verdubbeld, dus sign·sin² lineair. "Half" is stilte in de tweede halve periode. ymfm (`ymfm_opz.cpp`) doet hetzelfde. Andere vormen dan die van de OPL2.

### 2.5 Envelope
[B] AR naar maximum, D1R naar niveau D1L, dan D2R zolang de toets is ingedrukt, RR na loslaten. Met sustain aan geldt SRR. RKS maakt hogere noten sneller.
[O] Interne resolutie en rate-tabellen. [W] De ymfm-kern is een goed startpunt.

### 2.6 LFO
[B] PMS, AMS, AM per operator, vibratovertraging per voice.
[O] LFO-frequentie en -golfvorm. "Fixed triangle" (Stereo Ninja) is niet gemeten.

### 2.7 Toonhoogte, klok en samplerate
- [B] MUL werkt zoals bij OPM; A = 440 Hz. Pitch bend in Sound Source mode is 1 octaaf (PSS-680). Portamento 5 snelheden. Kristal 5,5 MHz.
- [O] Interne samplerate en DAC-resolutie. (Rapport 04 vond een F-number-tabel in de firmware.)

### 2.8 Totaalniveau
[B] TL 7 bits; paneel dekt TL 0-99. [W] Bij 0,75 dB per stap, zoals OPM, ongeveer 74 dB. Niet gemeten.

### 2.9 Reverb zonder DSP
[B] De PSS-480 heeft VIBRATO, SUSTAIN, REVERB en PORTAMENTO, maar geen effectchip.
[W] Reverb is waarschijnlijk een envelopetruc. De OPQ heeft zo'n reverb-fase in hardware: ymfm `EG_HAS_REVERB` schakelt op -18 dB over naar rate 5×4. [O] Hardware of firmware in de OPU.

### 2.10 Verborgen bytes in de fabrieksklanken
PSS-780-presets uit PSS-Revive (`voices/PSS-780 ROM voices.zip`, uit 2002) gedecodeerd met `tools/decode_pss_voice_syx.py`. Resultaat in `pss780_rom_voices_decoded.txt`; alle 100 checksums kloppen.

[B] Alle 100 klanken hebben waarden in bytes die Yamaha "X: does not matter" noemt:

| Byte/bits | Waarden over 100 klanken |
|---|---|
| byte 15, bits 7-6 | altijd 01 |
| byte 16, bits 3-2 | altijd 10 |
| byte 17 | 0x9F (99x), 0xAE (1x) |
| byte 18 | 0x0B (90x), 0x17 (9x), 0x00 (1x) |
| byte 19 | 0x2D, 0x2E, 0x6D, 0x6E, 0xEE of 0xEF |
| bytes 20/21, hoge nibble | meestal 5, soms 15 |
| byte 23 | meestal 0 |
| bytes 25-32 | altijd 0 |

Golfvormgebruik (sine, squared, half, squared half): modulator 46/22/8/24, carrier 56/15/11/18.
[W] Waarschijnlijk de "other internal parameters" uit de handleiding. [O] Wat ze doen.

## 3. Registermap, datasheet en die-shots
- [O] Geen datasheet of registermap gevonden (gezocht bij d-tech, nanase/opxdata, Furnace, diyelectromusic).
- [O] Geen die-shots. nukeykt heeft geen OPU-repo. Siliconpr0n gaf HTTP 403.
- [B] MAME heeft de PSS-480 alleen als skeleton (`MACHINE_NO_SOUND | MACHINE_NOT_WORKING`). Nuttig uit de driver:
  - geheugenkaart: interne RAM $0000-$00FF, externe RAM $2000-$3FFF, ROM-bank $4000-$7FFF (bankregister $1800), vaste ROM $8000-$FFFF;
  - AJR: "Code waits for bit 7 of $0200 to go low before writing to $02XX".
  - FM-registers dus op $0200-$02FF met busy-bit zoals de YM2151 (bevestigd in rapport 04).
- [B] De OPK/OPK2 (YM7116/YM7129) is volgens d-tech "otherwise similar" aan de OPU: 8 kanalen 2-op met drum-extensie. Complete buslog van de PSS-26-demosong: https://www.dtech.lv/techarticles_yamaha_opk.html (`downloads/dtech_pss26_opk_demo_data/`). d-tech: "you have to do additional LFO and envelope generators in software".

## 4. Hoe ymfm de onderdelen implementeert
Bron: https://github.com/aaronsgiles/ymfm, commit 81aec25.
- **Log-sinus:** `abs_sin_attenuation()`, 256 waarden voor een kwart periode in 4.8 fixed point, "extracted from the die" van de OPN.
- **Exponentieel:** `attenuation_to_volume()`, 256 mantissa's van 10 bits met shift; uitkomst 13 bits lineair.
- **Envelope:** 10-bit attenuatie, 64 rates, stappatronen in `attenuation_increment()`. Attack exponentieel, decay en release lineair in het log-domein.
- **Fase:** OPM/OPZ gebruiken keycode met `opm_key_code_to_phase_step()` (768 waarden); OPQ gebruikt een F-number.
- **Detune:** `detune_adjustment()` dekt alleen DT1 0-3; voor de OPU te klein.
- **Cycle-exacte referenties van nukeykt:** YM2151-LLE en Nuked-OPM, YM2414-LLE en Nuked-OPZ, Nuked-OPLL, YM3812-LLE.

## 5. Verwante chips als model

| Chip | Match met de OPU |
|---|---|
| OPM YM2151 | Beste structurele match (veldnamen en bitposities); mist de golfvormen. |
| OPZ YM2414 | Beste match voor golfvormen; die-shot-emulatie beschikbaar. |
| OPQ YM3806/YM3533 | Keyboardneef uit dezelfde tijd (PSR-60/70, in MAME); reverb-EG en grote detune. |
| OPK YM7116/7129 | "Otherwise similar" volgens d-tech, slecht gedocumenteerd. |
| OPLL YM2413 / OPL2 YM3812 | Wel 2-op, maar te grof (4-bit rates, 6-bit TL) en andere golfvormen. |

Advies: OPM/OPZ-operator uit ymfm of een LLE-kern als basis, beperkt tot 2 operators en 12 kanalen, vast algoritme "op1 met FB → op2", OPZ-golfvormen 0-3, en DT1, DT2, rate-resolutie en samplerate instelbaar. Kalibreren tegen opnames.

## 6. Open vragen
1. Samplerate en klokdeling.
2. DAC-formaat en -resolutie.
3. Zijn de 6-bit rates native in de chip?
4. Hoeveel dB is één TL-stap?
5. Klopt het OPZ-model voor de golfvormen?
6. Welke stappen hebben DT1 en DT2?
7. LFO: frequentie, golfvorm, diepten. Globaal of per stem?
8. Doet de chip LKS, VDT, SRR en portamento, of de firmware?
9. Wat betekenen de verborgen bytes?
10. Hoe werkt REVERB?
11. Wat leveren CHA t/m CHD?
12. Formaat en samplerate van de RYP7.
13. Hoe stuurt de firmware de FM-registers aan?
14. AD- of BF-versie in het eigen exemplaar?

## 7. Meten en dumpen aan een echt exemplaar

**Dumps (eerst):**
- IC4 (256 KB, CRC32 1e9a1933) en IC3 (128 KB, CRC32 e0f6f612) uitlezen en met MAME vergelijken.
- In MAME alle schrijfacties naar $0200-$02FF loggen terwijl er noten spelen: registermap plus echte voicetabel.
- Gebruikersbanken via SysEx dumpen.

**Audio** (lijnuitgang, 96 of 192 kHz / 24 bit, ritme uit):
- Sinus (voice 99, MOD 0) op de hoogste noten plus glissando: aliasing → samplerate en eventuele interpolatie.
- Zachte noot: ruisvloer en stapgrootte; op pin 42 met scoop de trapjes en hun duur.
- De vier golfvormen via SysEx op de carrier, modulator uit.
- TL-sweep van 99 naar 0, niveau per stap.
- AR, D1R, D2R, RR en SRR bij 0, 8, … 63, op 2 of 3 toonhoogtes.
- Feedback 0-7 en MOD. LEVEL 0-99: spectra.
- Alle toetsen, MUL 0-15, DT1 -7 t/m +7 en DT2: toonhoogte.
- Vibrato en tremolo per PMS/AMS, vertraging per VDT.
- REVERB en SUSTAIN aan/uit: staart vergelijken.
- Verborgen bytes variëren via SysEx.
- 13e noot: voice stealing; fasereset of klik bij key-on.

**Print:** opdruk OPU en RYP7; pin 69 (φB) en SYNC meten; CHA t/m CHD met scoop of logic analyzer.

**Duur:** decap en die-shot van de YM3420, alleen als het bovenstaande niet genoeg oplevert.

## Bestanden
- `downloads/`: `mame/` (sparse clone), `mame_ympsr16.cpp`, `aaronsgiles_ymfm/`, `dtech_yamaha_chips.html`, `dtech_YM3420_OPU_pinout.png`, `dtech_yamaha_opk.html/.txt`, `dtech_pss26_opk_demo_data(.zip)`, `pss480_owners_manual.pdf` + `_ocr.txt`, `pss680_manual_ocr.txt`, `pss680_manual_p45_sysex_voice_format.png`, `BobanSpasic_PSS-Revive/` + `.wiki/`, `artaslove_PSS-680/`, `mmontag_portasound-js/`, `Gouldin84_Yamaha-PortaSound-Studio/`, `nanase_opxdata_comparison.html`
- `tools/decode_pss_voice_syx.py`, `tools/stats_pss_voice_syx.py`
- `pss780_rom_voices_decoded.txt`

## Bronnen
- PSS-480 Owner's Manual: https://nurykabe.com/dump/docs/PSS/manuals/PSS-480_00.pdf
- PSS-680 Owner's Manual: https://github.com/artaslove/PSS-680
- MAME: `ympsr16.cpp`, `ympsr60.cpp`, `ym2154.cpp`, `ymopq/ymopz.cpp`
- ymfm: https://github.com/aaronsgiles/ymfm
- YM2414-LLE: https://github.com/nukeykt/YM2414-LLE
- d-tech: https://www.dtech.lv/techarticles_yamaha_chips.html , https://www.dtech.lv/techarticles_yamaha_opk.html , https://www.dtech.lv/files_ym/YM3420_OPU_pinout.png
- PSS-Revive: https://github.com/BobanSpasic/PSS-Revive
- portasound-js: https://github.com/mmontag/portasound-js
- Furnace-discussie: https://github.com/tildearrow/furnace/discussions/2203
- diyelectromusic: https://diyelectromusic.com/2023/08/02/arduino-pss-680-synth-editor-part-1/
- circuitbenders: https://www.circuitbenders.co.uk/forum/index.php?topic=689.0 en https://www.circuitbenders.co.uk/forum/index.php?topic=2409.0
- Stereo Ninja: https://stereoninjamusic.weebly.com/yamaha-pss-580-specifications.html
- nanase/opxdata: https://github.com/nanase/opxdata
- Gouldin84: https://github.com/Gouldin84/Yamaha-PortaSound-Studio
