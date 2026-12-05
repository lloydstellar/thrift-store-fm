# PSS-480: service manual, schema's en IC-lijst

Labels: **[B]** bevestigd (staat in de service manual of een primaire bron), **[W]** waarschijnlijk (afgeleid of uit een goed onderbouwde secundaire bron), **[O]** onbekend.

## 1. Modelnaam
"PPS-480" is een typfout. Het model heet **Yamaha PortaSound PSS-480** [B]. De **PSS-580** is dezelfde hardware in een andere kleur [W]: de uploader van de SM op yamahamusicians.com zegt het, en MAME noemt de machine "PortaSound PSS-480 / PSS-580" met dezelfde ROM-set.

De **PSS-680/780** gebruiken dezelfde chipset (OPU + RYP7). Ze hebben wel 61 toetsen, drumpads, pitch bend, print XE421 en een BBD-chorus [B].

## 2. Gevonden documenten
| Document | Status | Bron |
|---|---|---|
| PSS-480 Service Manual (3.42K-251, '88.7, 24 p., EN/JP, 300 dpi 1-bit scan, geen tekstlaag) | gedownload | https://static.wikitide.net/circuitbendingwiki/f/f3/Yamaha_PSS-480_Service_Manual.pdf. Zelfde SM ook op https://elektrotanya.com/yamaha_pss-480.pdf/download.html (Turnstile) en https://yamahamusicians.com/forum/threads/yamaha-pss-480-and-pss-580-service-manual.13194/ (login) |
| PSS-480 Owner's Manual | gedownload | https://static.wikitide.net/circuitbendingwiki/d/db/Yamaha_PSS-480_Owners_Manual.pdf |
| PSS-780 Service Manual (12 p., OCR) | gedownload | https://static.wikitide.net/circuitbendingwiki/6/6b/Yamaha_PSS-780_Service_Manual.pdf |
| AN7148 datasheet | gedownload | https://static.chipdip.ru/lib/073/DOC001073773.pdf |
| MAME `ympsr16.cpp` | gedownload | https://github.com/mamedev/mame/blob/master/src/mame/yamaha/ympsr16.cpp |

**De SM bevat geen elektrisch schema** [B]. Hij bevat wel:
- specs en panel layout
- board layout en blokdiagram
- printtekeningen
- LSI-pinouts van OPU en RYP7
- 74HC02/4558-pinouts
- demontage, testprogramma, sysex-formaat, MIDI-chart en onderdelenlijst

Er bestaat een apart "Overall Circuit Diagram" (vouwblad):
- jbevren heeft het PSS-480-schema gescand maar niet gepubliceerd: https://forum.mamedev.org/viewtopic.php?p=2851
- De 780-SM verwijst ernaar, maar de online scan mist dat vel.
- Een PSS-680-vouwblad was te koop op eBay: https://www.ebay.de/itm/205607849372

Niet gevonden op archive.org, in de Google Drive-collectie via iFixit, en op manualslib/manualmachine (alleen owner's manuals).

## 3. IC- en onderdelenlijst PSS-480 [B, SM p. 9 + Electrical Parts]

| Ref | Type | Yamaha nr. | Functie |
|---|---|---|---|
| IC1 | YM3420BF "OPU", QFP100 | XF032A00 (LSI-tabel: XE032A00) | 65C02-CPU + FM + MIDI-UART + DAC [W: MAME, jbevren]. Geen publieke datasheet |
| IC2 | YM3419AD of YM3419BF "RYP7", QFP64 | XE193A00 / XF026A00 | PCM-ritmegenerator, stereo uitgang LO/RO |
| IC3 | µPD23C1000C-1611 | XE402A00 | 1 Mbit drumsample-ROM (MAME: xe402a0-611, DIP28 op 32-pin footprint) |
| IC4 | µPD23C2001C-072 | XE418B00 | 2 Mbit hoofd-ROM (MAME-dump: xe418c0-077, andere revisie) |
| IC5 | TMM24512P OTP | XE898A | 512 Kbit OTP op "ROM Circuit Board" op de plek van IC4 |
| IC6 | TC5565APL-12 | XD745A00 | 8 KB SRAM, backup |
| IC7 | LC9130A-203 | XE415A00 | Gate array "SS34" (decodering, scan LED/schakelaars/toetsen [W]) |
| IC8, IC9 | LB1214 | VB152200 | LED-driver ("Transistor Array") |
| IC10 | PST520-D | XE918A00 | Reset |
| IC11 | PST520-C | XE917A00 | Reset |
| IC12, IC13 | NJM4558DV | IG001390 | Dubbele opamp (analoge keten [W]) |
| IC14 | PC-900 | IK000420 | MIDI-in optocoupler |
| IC15 | AN7148 | XE417A00 | 2,1 W x 2 eindversterker (12-pin SIL) |
| IC16 | SN74HC02N | IR000250 | Quad NOR (https://www.ti.com/lit/ds/symlink/sn74hc02.pdf) |

**Klokken:**
- **CR1: 5,5 MHz kwarts** AD6496CA (VE760300) [B]. Naar OPU XI/XO (pin 93/94) [W]: CR1 staat met 2x 22 pF direct naast IC1.
- **CL1: 768 kHz keramische resonator** CSB768J (VE818300) [B]. Naar RYP7 X1/X2 (pin 63/64) [W]: CL1 staat met 2x 100 pF en 4,7 kΩ naast IC2.
- In de 680/780 is de 5,5 MHz een keramische resonator [B]. MAME gokt CPU = 5,5 MHz / 4.
- Interne FM- en drum-samplerate: [O]. Rekenvoorbeelden: 5,5 MHz / 64 = 85,9 kHz, / 72 = 76,4, / 128 = 43,0, / 144 = 38,2. 768 kHz / 16 = 48, / 24 = 32, / 32 = 24 kHz.

**Discrete onderdelen:**
- Transistors: Tr1 2SC3419, Tr2-5 2SA1115, Tr6-8 2SC2603.
- Diodes: D1-13 1SS133, D14/15 1SR35-100A. Zeners: ZD1 6,2 V, ZD2 5,6 V.
- Weerstandsarrays: RA1 8x 22 kΩ, RA2 9x 47 kΩ.
- Spoelen: 3,3 µH (LAL02TB3R3K) en 10 µH (SN3-205).
- Elco's: 1000 µF/10 V en 1000 µF/16 V.
- Volume: dubbele schuifpot A10K.
- Displays: SL1285 (2 cijfers) en SL-1351-60 (3 cijfers).
- Aansluitingen: DC-jack 9-12 V, hoofdtelefoon, MIDI DIN.
- Speakers: 2x 10 cm, 4 Ω, 3 W.
- Toetsenbord: C49-6K, 49 toetsen zonder velocity.

## 4. Blokdiagram (SM p. 6-7) [B]
- RYP7 + ROM 1M en OPU + ROM 2M + RAM 64K hangen aan databus D0-D7.
- De OPU drijft A0-A15 naar de gate array. Die stuurt de 7-segment-LED's (2+3 cijfers), de paneelschakelaars/LED's en het toetsenbord (49).
- De OPU doet ook MIDI IN/OUT.
- Audio: "RHYTHM" (RYP7) + "MELODY" (OPU) → MIX → MASTER VOLUME → STEREO POWER AMP → speakers L/R en hoofdtelefoon.
- Voeding: DC-IN/batterij → +5A (analoog), +5D (digitaal), +5R (backup).
- Er zijn twee klokdomeinen (OPU / RYP7) [W]. Circuitbenders bevestigt aparte kristallen.

## 5. Audiodetails
**OPU-pinnen** [B, SM p. 10]:
- 41 AVDD, 43 AGND
- 42 TB (uit, "feed back"), 46 FB (in, "feed back")
- 47 CHD, 48 CHC, 49 CHB, 50 CHA (outputs)
- 51 VC, 58 MUTE (uit)
- 93/94 XI/XO

Dat zijn vier analoge uitgangen plus een extern teruggekoppeld paar. De functie is [O]. Let op: de circuitbenders-post uit 2014 noemt andere pinnummers; volg de SM.

**RYP7-pinnen** [B, SM p. 11]: 10 AGND, 11-14 AN0-AN3 ("ADC data", functie in de 480 [O]), 15 CV, 16 LO, 17 RO, 18 AVDD. Hij heeft ook een eigen ROM-bus RA0-RA18/RD0-RD7.

**AN7148** [B, datasheet]:
- Vaste versterking 44,5 dB (42,5-46,5), THD 0,2 %, 2,1 W bij 10 % THD (9 V, 4 Ω), ruis 0,25 mV, werkspanning 6-18 V.
- Applicatieschema: 100 µF op de NFB-pinnen, 47 µF bootstrap, 1000 µF uitgangscondensatoren, Zobel 2,2 Ω + 0,1 µF.

**Silkscreen-waarden (topologie onbekend):**
- AM-print: 2x 1000 µF/16 V, 470 µF, 4-5x 100 µF, 2-3x 10 µF, 2x 2,2 Ω, 2x 0,1 µF (die passen bij de Zobel-netwerken [W]), 1 kΩ, 4700 pF, 10 kΩ, 2,2 kΩ, 100 Ω, 150 Ω (2x), 4,7 kΩ en de zeners.
- Als 1000 µF de uitgangscondensator naar 4 Ω is, ligt het hoogdoorlaat-kantelpunt rond **40 Hz** [W].
- M-print rond OPU/RYP7/IC13: 10 kΩ (2x), 47 kΩ, 2,2 kΩ (3-4x), 470 Ω (meerdere), 100 Ω, 0,01 µF, meerdere 0,1 µF, 22 pF/100 pF bij de klokken, minstens 5 elco's van 6,3 V.
- Er is geen BBD in de 480. De DAC-uitgangsfilters zijn niet uit publieke bronnen te halen.

## 6. Revisies en varianten
- Firmware: XE418B0 (SM) en XE418C0 (MAME-dump) [B]. Testmodus (B5+C6 bij aanzetten) toont "480 01" (versie).
- IC5 OTP op een ROM-printje, waarschijnlijk vroege productie [W].
- RYP7 in AD- en BF-versie [B]. De 780-lijst noemt naast YM3420BF ook "Y-3420C" (XF193A00) als OPU [B]; of late 480's die hebben is [O].
- Regio's: alleen "FCC F mark" op de M-print. Adapters PA-3/PA-4/PA-40. Elektronische regioverschillen: [O].
- Familie (MAME): PSR-16, PSR-36, PSS-480/580, PSS-680, PSS-780.
- 680/780 AM-print [B]: MN3102 + MN3206 BBD-chorus, 2SK105, AN7148, NJM4558.
- De PSS-460/560/570 gebruiken een andere chipset (YM3812/YM3301).

## 7. Overig
- Spec JP: "ボイス FM音源, リズム PCM音源". Voeding 9-12 V of 6x C-cel; verbruik 5,8 W op adapter, 3,2 W op batterij.
- Testmodus "Keyboard switch check" speelt een **sinus** per toets [B]. Dat is een referentiesignaal om te meten.
- jbevren (MAME-forum) [B als forumclaim]:
  - MIDI in 0x320, UART-status 0x321, MIDI out 0x328
  - LED-cijfers 0x1803-0x180A
  - FM busy-flag: bit 7 op 0x200
  - alleen MIDI-noten 24-109 klinken

## 8. Open vragen
1. Het volledige schema: jbevren vragen, of een vouwblad kopen.
2. Functie van CHA-CHD en TB/FB, en hoe vier kanalen stereo worden.
3. Klokdelers en samplerates van OPU en RYP7.
4. Resolutie en type van de DAC's.
5. Rol van IC12/IC13 (buffer, sommatie, filterorde en kantelfrequentie).
6. Verschil tussen firmware B0 en C0, en wat IC5 doet.
7. Of de MUTE-pin gebruikt wordt.

## 9. Na te meten aan een echt exemplaar
- Frequentie van CR1 en CL1 (frequentieteller of scoop op pin 93/94 en 63/64).
- Opdruk van IC1, IC2 en IC4, of het ROM-printje aanwezig is, en het versienummer in de testmodus.
- Scoop op OPU pin 42 en 46-50 en RYP7 pin 16/17, met de testmodus-sinus: DAC-trapjes zichtbaar maken en de samplerate bepalen.
- De analoge keten van OPU tot AN7148 doorpiepen, met alle R- en C-waarden. Dit is het belangrijkste ontbrekende stuk.
- Sweep op de hoofdtelefoonuitgang, onbelast en met 32 Ω en 600 Ω, plus een akoestische meting van de speakers.
- Ruisvloer en klokdoorslag (5,5 MHz, 768 kHz, LED-multiplex).
- Spanningen +5A, +5D, +5R en Vcc van de AN7148, op adapter en op batterij.

## Bestanden
- `downloads/cbwiki/Yamaha_PSS-480_Service_Manual.pdf`
- `downloads/cbwiki/Yamaha_PSS-480_Owners_Manual.pdf`
- `downloads/cbwiki/Yamaha_PSS-780_Service_Manual.pdf`
- `downloads/cbwiki/pss780.txt`
- `downloads/datasheets/AN7148_chipdip.pdf`
- `downloads/mame/ympsr16.cpp`
- `downloads/elektrotanya/p1.png`, `p2.png`
- `img/` (10 renders en uitsneden uit de SM: blokdiagram, prints, pinout-tabellen, onderdelenlijst, audio- en versterkergedeelte in hoge resolutie)

## Bronnen
- https://static.wikitide.net/circuitbendingwiki/f/f3/Yamaha_PSS-480_Service_Manual.pdf
- https://static.wikitide.net/circuitbendingwiki/6/6b/Yamaha_PSS-780_Service_Manual.pdf
- https://elektrotanya.com/yamaha_pss-480.pdf/download.html
- https://yamahamusicians.com/forum/threads/yamaha-pss-480-and-pss-580-service-manual.13194/
- https://github.com/mamedev/mame/blob/master/src/mame/yamaha/ympsr16.cpp
- https://forum.mamedev.org/viewtopic.php?p=2835 en https://forum.mamedev.org/viewtopic.php?p=2851
- https://www.circuitbenders.co.uk/forum/index.php?msg=15132 en https://circuitbenders.co.uk/forum/index.php?topic=47.0
- https://static.chipdip.ru/lib/073/DOC001073773.pdf
- https://www.ebay.de/itm/205607849372
