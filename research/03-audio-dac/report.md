# PSS-480: DAC en analoog audiopad

Onderzoeker 03, december 2026. Onderwerp: alles wat na de FM-berekening de klank bepaalt.

Statuslabels:

- **[B] bevestigd**: staat letterlijk in een primaire bron (schema, handleiding, datasheet).
- **[W] waarschijnlijk**: afgeleid uit bevestigde gegevens, met de redenering erbij.
- **[O] onbekend**: niet gevonden; moet gemeten worden of uit een andere bron komen.

Getallen met "berekend" zijn zelf uitgerekend uit componentwaarden in het schema; de rekensom staat erbij.

> Noot bij het samenvoegen: de service manual die hier als "niet binnengehaald" staat, heeft onderzoeker 02 wel gevonden: `../02-schematics/downloads/cbwiki/Yamaha_PSS-480_Service_Manual.pdf`.

---

## 1. Samenvatting

- De belangrijkste vondst is het **volledige PSS-480 schakelschema** ("PSS-480 OVERALL CIRCUIT DIAGRAM", Yamaha service manual), door jbevren op het MAMEdev-forum gezet. Daarmee ligt het hele analoge pad vast, inclusief componentwaarden. [B]
- **Geen aparte DAC-chip.** De YM3420BF ("OPU", CPU + FM in één) heeft een eigen analoge uitgang (pin 42, "TB"). De drumchip YM3419 ("RYP7") heeft een eigen stereo analoge uitgang (LO/RO). [B]
- Het **DAC-formaat van de OPU** (bits, vaste of zwevende komma, samplerate, multiplexing) is niet gedocumenteerd. [O] Meten volgens hoofdstuk 9.
- FM is **mono** en staat in het midden. Alleen de PCM-drums hebben een stereopositie. [B, handleiding]
- **Geen stereo chorus** en geen BBD in de PSS-480; die zit op de PSS-680. "Reverb" is geen analoog effect: er zit geen delay-circuit in het schema. [B voor chorus, W voor reverb]
- Het FM-signaal gaat door een **passief eerste-orde RC-laagdoorlaatfilter van 7,23 kHz** (2,2 kΩ / 10 nF) tussen twee bufferopamps. Samen met de rest van de keten zit het FM-pad berekend op ongeveer **-2,2 dB bij 5 kHz, -6,5 dB bij 10 kHz en -15 dB bij 20 kHz**. De drums gaan niet door dat filter en klinken helderder.
- De opamps zijn **NJM4558**'s op een enkele **5 V**-voeding; de datasheet noemt ±4 V als minimum. Weinig headroom, clipping in de voorversterker mogelijk. [B voor voeding en type, W voor clipping]
- Eindversterker: **Panasonic AN7148**, 2 × 2,1 W in 4 Ω bij 9 V, vaste versterking ca. 44,5 dB. **HEADPHONES/AUX OUT** is de uitgang van deze eindversterker via 100 Ω; er is geen line-uitgang. [B]
- De handleiding waarschuwt dat akkoorden kunnen **vervormen** bij TOTAL LEVEL ≥ 90 en MELODY VOLUME 9. Waar die clipping zit is [O].

---

## 2. Modelnaam

Yamaha heeft geen PPS-480; het is de **PSS-480**. [W] De **PSS-580** is elektronisch hetzelfde apparaat in een andere kleur (yamahamusicians.com; MAME "PortaSound PSS-480 / PSS-580"). [B voor de uitspraken, W voor de gelijkheid van het audiopad]

---

## 3. Bronnen en wat ze opleverden

| Bron | Wat | Status |
|---|---|---|
| PSS-480 overall circuit diagram, scan door jbevren, MAMEdev-forum | Volledig schema met waarden en onderdelenlijst | Gedownload, gelezen |
| PSS-480 Owner's Manual (archive.org) | Specificaties, stereo, effecten, vervormingswaarschuwing | Gedownload, gelezen |
| PSS-680 Owner's Manual (archive.org) | Vergelijking: stereo chorus, aparte AUX L/R | Gedownload, gelezen |
| PSS-480 Service Manual | Volledige SM | Hier niet binnengehaald; zie noot bovenaan |
| MAME `ympsr16.cpp` | Chipbezetting, klokken, ROM's | Gelezen |
| AN7148, NJM4558 datasheets | Versterking, ruis, voedingsbereik | Gedownload |
| YM3014B, YM3012, YM2413 datasheets | Vergelijking Yamaha DAC-formaten | Gedownload |
| ymfm, Nuked-OPLL, Nuked-OPN2, Nuked-OPM | Hoe emulators DAC-gedrag nabootsen | Broncode gedownload |

Geen datasheet van de **YM3420** of **YM3419** gevonden, ook niet in de Yamaha LSI-catalogi van 1987, 1989 en 1990 op bitsavers.

---

## 4. De signaalketen in één overzicht

Alles uit het schema [B], tenzij anders vermeld. Uitsneden in `figures/`.

```
YM3420BF "OPU" (IC1)                                 YM3419 "RYP7" (IC2), klok 768 kHz
  pin 42 TB (mono FM, analoog)                         pin 16 LO, pin 17 RO (analoog, stereo)
  pin 51 VC: 0,1 µF // 100 µF naar AGND               pin 15 CV: 100 µF naar massa
  CHA..CHD, FB: niet aangesloten                       AN0..AN3: aan massa
        |                                                     |
     47 kΩ serie                                              |
        |                                                     |
  IC13 1/2 NJM4558, spanningsvolger (+5 V enkel)              |
        |                                                     |
     2,2 kΩ ---+--- IC13 2/2 spanningsvolger                  |
             10 nF                                            |
              |                                               |
             GND                                              |
        |                                                     |
     1 µF bipolair                                    1 µF bipolair (per kanaal)
        |                                                     |
     47 kΩ naar L-som en 47 kΩ naar R-som            10 kΩ naar L-som resp. R-som
        |____________________________________________________|
                               |
     IC12 NJM4558, inverterende sommeerversterker per kanaal
     terugkoppeling 47 kΩ // 220 pF, + ingang op 2,5 V (2,2k/2,2k-deler, 100 µF)
                               |
                         1 µF elco (uitgang)
                               |
           MASTER VOLUME: dubbele potmeter A-10 kΩ (log)
                               |
           10 kΩ serie, dan 1 kΩ // 4700 pF naar massa
                               |
           IC15 AN7148 (2 kanalen, +9 V ongestabiliseerd)
           NFB-pinnen: 100 µF naar massa; bootstrap 100 µF; Zobel 2,2 Ω + 0,1 µF
                               |
                         1000 µF uitgangscondensator
                               |
           Koptelefoonjack met schakelcontacten:
             - geen stekker: direct naar luidsprekers 2 × 10 cm, 4 Ω
             - wel stekker:  luidsprekers af, 100 Ω serie + 3,3 µH + 0,01 µF naar jack
```

Het blokschema uit de service manual (`figures/11_block_diagram_thumb.png`) toont hetzelfde.

---

## 5. DAC

### 5.1 FM-chip YM3420BF "OPU"

- Onderdelenlijst: "IC1: YM3420BF (XF032A00) OPU". [B]
- MAME: "a 65C02-based SoC which includes 256 bytes of internal RAM, 16 KB of internal ROM ..., a MIDI UART and a DAC". [B]
- Klok: kristal CR1 "5.5M". [B] Deling voor de FM-samplerate [O]. Ter vergelijking (geen aanname): YM2413 = 3,58 MHz / 72 = 49,7 kHz.
- Pinnen volgens het schema: TB = 42, AGND = 43, VSS = 44 en 45, AVDD = 41 (via 47 Ω uit +5 A, 470 µF), VC = 51. CHA, CHB, CHC, CHD en FB hebben een losse stomp: niet aangesloten. [B]
  - Een circuitbenders-post noemt CHA..CHD = pin 46-49 en FB = pin 50; in de scan niet goed leesbaar, dus de nummering van die vijf pinnen blijft open. [O] (De service manual, rapport 02, geeft FB = 46, CHD..CHA = 47..50.)
- jbevren (MAMEdev-forum, 1 nov 2024): "the psr-36 has stereo outputs from the OPU to the final output path using the CHA and CHB outputs while the PSS-480 uses the TB output for mono." [B]
- **VC** ontkoppeld met 0,1 µF // 100 µF naar AGND, zoals de ½ VDD-referentie van de YM3014B. VC is waarschijnlijk de middenspanning of referentie van een interne DAC, TB een spanningsuitgang rond die middenspanning. [W]
- TB gaat **DC-gekoppeld** via 47 kΩ naar een opamp-volger: vrijwel zeker een spanningsuitgang. [W] De 47 kΩ met enkele pF geeft een pool rond honderden kHz; bij tijd-multiplexing helpt dat iets met afvlakken. [W, speculatief]
- **Onbekend**: aantal bits, vaste of zwevende komma, samplerate, opgeteld of in tijdsloten op TB, DC-niveau en maximale zwaai. [O]
- CHA..CHD en "TB" wijzen op meerdere uitgangsgroepen met TB als som. [W] Of de PSS-680 zijn stereo chorus via deze uitgangen doet: [O].

### 5.2 Drumchip YM3419 "RYP7"

- "IC2: YM3419AD (XE193A00) RYP7" of "YM3419BF (XF026A00) RYP7". [B]
- Klok: keramische resonator CL1 "768K CSB768J". [B]
- Analoge pinnen: AGND (10), AN0..AN3 (11-14, aan massa), CV (15, 100 µF naar massa), LO (16), RO (17), AVDD (18, via 47 Ω uit +5 A met 0,1 µF en 470 µF). [B]
- Interne DAC met stereo spanningsuitgangen; CV is een referentie. [W] AN0..AN3 zijn waarschijnlijk ongebruikte analoge mengingangen. [W]
- Samples in een 1 Mbit mask-ROM (IC3, µPD23C1000). Formaat en samplerate [O].

### 5.3 Vergelijkingsmateriaal

| Chip | DAC | Formaat | Bron |
|---|---|---|---|
| YM3014B (bij OPL/OPL2) | extern, serieel | 10 bit mantisse + 3 bit exponent, uitgang ½VDD ± ¼VDD, interne ½VDD op pin RB | datasheet [B] |
| YM3012 (bij OPM) | extern, 2 kanalen | idem 10+3 zwevende komma | datasheet [B] |
| YM2413 (OPLL) | intern, 9 bit | aparte MO en RO, source follower, 1,6 Vpp typ.; tijd-gemultiplexed per kanaal | datasheet [B], ymfm/Nuked-OPLL |
| YM2612 (OPN2) | intern, 9 bit | tijd-gemultiplexed, "ladder effect" rond nul | ymfm, Nuked-OPN2 |

Meest voor de hand liggend: een **interne DAC met vaste komma (9 of 10 bit) en tijd-multiplexing**, zoals de YM2413 uit dezelfde periode. Vermoeden, geen feit; M7 en M8 beslissen. [O]

---

## 6. Digitale mix, clipping, kwantisatie

- 12-stemmig polyfoon. [B]
- Vervorming, handleiding: "Occasionally, chords will sound distorted if melody volume is set to maximum and the voice has a TOTAL LEVEL ... of 90 or more." en "Some voices will sound distorted if the TOTAL LEVEL is raised to over 90 especially when they are used with melody volume level 9." [B]
  - Dat het bij **akkoorden** optreedt, wijst op overloop of verzadiging van de **digitale som**. [W] Het kan ook de 5 V-opamp of de eindtrap zijn; alleen M5 (eerst op TB, dan op AUX) scheidt dat.
  - Type clipping (clamp, wrap-around of zacht analoog) is voor de emulatie belangrijk. [O]
- Kwantisatie, ladder-effect en multiplexing: [O].
- MELODY VOLUME (1-9) en TOTAL LEVEL (0-99) zijn digitale niveaus vóór de DAC; geen analoge balansregeling in het schema. [B voor schema, W voor "digitaal"]

---

## 7. Analoog pad, trap voor trap

### 7.1 Buffer en reconstructiefilter (alleen FM)

- IC13 1/2 (NJM4558) als spanningsvolger, + ingang via 47 kΩ aan TB. [B]
- **RC-laagdoorlaat 2,2 kΩ / 0,01 µF**, daarna IC13 2/2 als volger. [B]
  - Berekend: fc = 1 / (2π · 2200 · 10 nF) = **7,23 kHz**, eerste orde.
- Geen sample-and-hold in het schema; als die er is, zit hij in de chip. [O]
- Voeding IC13: +5 A enkel (pin 8), pin 4 aan massa, 470 µF. [B]

### 7.2 Mengen met de drums: IC12, inverterende sommeerversterker per kanaal

- FM via 1 µF (bipolair) naar **47 kΩ naar L-som en 47 kΩ naar R-som**: precies in het midden. [B]
- RYP7 LO en RO elk via 1 µF en **10 kΩ** naar hun eigen som. [B]
- Terugkoppeling **47 kΩ // 220 pF**, + ingang op **+2,5 V** (2,2 kΩ / 2,2 kΩ, 100 µF). [B]
- Berekend:
  - Versterking FM: -47k/47k = **-1 (0 dB, omgekeerd)**.
  - Versterking drums: -47k/10k = **-4,7 (+13,4 dB)**.
  - Laagdoorlaat terugkoppeling: **15,4 kHz**, voor FM en drums.
  - Hoogdoorlaat FM: 1 µF in 47 kΩ = **3,4 Hz**. Drums: 1 µF in 10 kΩ = **15,9 Hz**.
- Uitgang via 1 µF naar de connector (L, R). Voeding IC12 via 3,3 µH en 470 µF uit +5 A. [B]
- **Headroom**: NJM4558 gespecificeerd van ±4 V tot ±18 V; hier 5 V enkel, onder het minimum. Met 2,5 V bias hooguit ongeveer ±1,5 V piek, waarschijnlijk minder. [B voor datasheet, W voor schatting] Door de 4,7× versterking is de drumsom de eerste kandidaat voor analoge clipping.

### 7.3 Volume en ingang van de eindversterker

- MASTER VOLUME: dubbele potmeter **A-10 kΩ**, loper naar **10 kΩ serie**, dan **1 kΩ // 4700 pF** naar massa, dan de AN7148. [B]
- Berekend:
  - Deler 1k / 11k = **-20,8 dB**.
  - Laagdoorlaat 4700 pF met ca. 0,9 kΩ bron = **ca. 37 kHz** bij vol volume.
  - Hoogdoorlaat van de 1 µF-uitgangscondensator van IC12 in potmeter plus belasting: **ca. 30 Hz bij vol volume**, ca. 16 Hz bij lage stand. Laagste kantelfrequentie in het lijnpad.

### 7.4 Eindversterker AN7148 (IC15)

- "AN7148 (XE417A00) 2.1W 2CH". Voeding **+9 V**, ongestabiliseerd, rechtstreeks van de aan/uit-schakelaar. [B]
- Datasheet: versterking **44,5 dB typ (42,5-46,5)**, THD 0,2 % typ bij 1 kHz, Po 2,1 W bij 10 % THD in 4 Ω en 9 V, uitgangsruis **0,25 mV typ, 0,50 mV max**, werkbereik 6-18 V. [B]
- Grafiek "GV, THD - f": vlak tussen ongeveer 200 Hz en 5 kHz, -3 dB bij ongeveer 50 Hz en 25-30 kHz; THD stijgt boven 5 kHz naar ca. 1 % bij 40 kHz. Afgelezen, dus ruw. [B grafiek, W waarden]
- De schakeling volgt de applicatieschakeling uit de datasheet bijna exact. [B]
- Maximaal vermogen stijgt met de voedingsspanning: een 12 V-adapter geeft meer headroom dan bijna lege batterijen. [B grafiek, W gevolg]

### 7.5 Uitgang: luidspreker en koptelefoon/AUX

- 1000 µF in 4 Ω: berekend hoogdoorlaat **39,8 Hz**. [B voor waarden]
- Luidsprekers 2 × 10 cm, 4 Ω. [B] Akoestische respons [O]; onder ruwweg 150-200 Hz weinig verwacht. [W]
- Koptelefoonjack: met stekker gaan de luidsprekers uit; signaal via **100 Ω serie** en 3,3 µH naar de jack, 0,01 µF naar massa. [B]
  - **HEADPHONES/AUX OUT is de eindversterkeruitgang** met 100 Ω uitgangsimpedantie. In een lijningang tot ongeveer 2,9 Vrms (+11,5 dBu). Met 32 Ω-koptelefoon ongeveer 12 dB minder. [B schakeling, berekend niveaus]
  - De jackhuls loopt via 3,3 µH en 47 µF/16 V; de reden is uit de scan niet op te maken. [O]

### 7.6 Totale versterking en headroom (berekend)

- FM, TB naar versterkeruitgang, volume vol: 0 - 20,8 + 44,5 = **+23,7 dB (× 15,3)**.
- Drums: **+37,1 dB**.
- Eindtrap clipt bij ongeveer 2,9 Vrms; bij vol volume dus al bij ongeveer **0,19 Vrms (0,54 Vpp) op TB**. [W]
- Ruisvloer AN7148 alleen: 0,25 mVrms, ongeveer **81 dB** onder 2,9 Vrms. Ruis van eerdere trappen komt er bij vol volume met +23,7 dB bij. [W]

### 7.7 Berekende frequentierespons van het passieve deel

Alleen de RC-netwerken: 7,23 kHz, 15,4 kHz, 37 kHz, hoogdoorlaten 3,4/15,9 Hz en 30 Hz (vol volume). Niet meegenomen: AN7148 intern, de chips, uitgangscondensator met luidspreker, akoestiek.

| f (Hz) | FM-pad (dB) | Drumpad (dB) |
|---:|---:|---:|
| 20 | -5,3 | -7,3 |
| 30 | -3,1 | -4,1 |
| 50 | -1,4 | -1,8 |
| 100 | -0,4 | -0,5 |
| 1 000 | -0,1 | 0,0 |
| 2 000 | -0,4 | -0,1 |
| 4 000 | -1,5 | -0,3 |
| 5 000 | -2,2 | -0,5 |
| 7 000 | -3,8 | -1,0 |
| 10 000 | -6,5 | -1,8 |
| 12 000 | -8,2 | -2,5 |
| 15 000 | -10,8 | -3,6 |
| 20 000 | -14,8 | -5,4 |

Voor de luidsprekeruitgang komt daar de 39,8 Hz-hoogdoorlaat plus de speaker bij.

---

## 8. Effecten, voeding, ruis, DC

### 8.1 Ingebouwde effecten

- PSS-480: VIBRATO, SUSTAIN, REVERB, PORTAMENTO, DUET. [B]
- PSS-680: idem plus **STEREO CHORUS** ("gives a three-dimensional stereo effect with all FM sounds"). [B]
- Geen BBD, geen delay-RAM, geen tweede analoog pad in het PSS-480-schema. Reverb en de rest komen dus uit firmware en OPU. [B "geen circuit", W uitvoering] Reverb hoort bij het FM/firmware-deel.
- "Stereo symphonic" komt in geen PSS-480-bron voor. [B, afwezig]

### 8.2 Voeding

- Eén eenvoudige regelaar voor analoog en digitaal: Tr1 (2SC3419) met ZD1 6,2 V, 100 µF en 470 µF. "+5 A" en "+5 D" komen van hetzelfde punt. [B] Spanning ongeveer 6,2 V min Vbe, rond 5,5 V. [W]
- Elke audiochip krijgt AVDD via 47 Ω en 470 µF; opamps 470 µF, IC12 extra via 3,3 µH. [B]
- AGND, PGND en DGND komen op één punt samen. [B]
- Digitale storing (CPU, LED-multiplex, gate array) en zenerruis kunnen in het audiopad komen; hoeveel is [O] (M2).
- De eindtrap hangt aan ongestabiliseerde +9 V: adapterrimpel en batterijspanning beïnvloeden headroom en brom. [W]

### 8.3 DC-offset en ontkoppeling

- Het hele pad is AC-gekoppeld (1 µF, 1 µF, 1000 µF). Op AUX OUT geen noemenswaardige DC. [B condensatoren, W DC]
- TB, VC, CV en de opampuitgangen staan rond de halve voeding; handig om te meten (M1) voor zwaai en headroom van de DAC.

---

## 9. Meetprotocol voor de eigenaar

**Niveau A** kan zonder het apparaat te openen. **Niveau B** vraagt een meetpunt op de print en levert veel meer op, omdat chip en analoog pad dan los te meten zijn.

### 9.1 Benodigdheden

- Audio-interface met lijningang, 24 bit, liefst 192 kHz (minimaal 96 kHz). Twee kanalen tegelijk voor niveau B.
- Kabel 3,5 mm stereo jack naar 2 × jack/XLR.
- MIDI-interface en een computer voor herhaalbare testnoten.
- Multimeter (DC en true-RMS AC).
- REW, Audacity, of Python (numpy/scipy).
- Niveau B: twee meetsnoeren met elk **10 kΩ in serie en een 1 µF-foliecondensator**, of een 10:1-probe. Optioneel oscilloscoop (≥ 20 MHz) voor M8.
- Optioneel: meetmicrofoon (bijv. UMIK-1) voor M11.

### 9.2 Algemene afspraken

- Eerst op **batterijen** (geen aardlussen). M2 en M5 daarna herhalen met de adapter; type en spanning noteren.
- AUX OUT levert tot ongeveer 3 Vrms: ingangsgevoeligheid van de interface laag, piekmeters in de gaten houden.
- Volumestand vastleggen met een tapestrook met 11 streepjes (0-10) bij de MASTER VOLUME-schuif.
- Elke opname een eigen naam, bijv. `M3_sine_C5_vol7_batt_192k.wav`, plus een tekstbestand met alle instellingen (voice, TOTAL LEVEL, MELODY VOL, effecten uit, ritme uit).
- Eerste opname: 30 s met de PSS-480 **uit** maar aangesloten (ruisvloer interface).
- Printversie en serienummer noteren (print "M (VF344300) XE42020"), PSS-480 of PSS-580, foto van de print.

### 9.3 Testgeluiden

- **Sinus**: voice **99 SINE WAVE**, DECAY RATE operator 2 op **00** (toon blijft staan), effecten uit. Opslaan in BANK 1.
- **Sinus met trage uitsterving**: idem, DECAY RATE operator 2 rond **20**. BANK 2.
- **Breedband FM**: SINE WAVE met FEED BACK LEVEL 7 en MODULATION LEVEL 99. BANK 3.
- **Drums**: alleen RHYTHM, of losse drumgeluiden.
- Noten via MIDI met vaste duur (bijv. 3 s aan, 1 s uit).

### 9.4 Metingen niveau A (dicht apparaat)

**M2. Ruisvloer en stoortonen.** Geen noten, 30 s bij volume 0, 5 en 10, op batterij en adapter. Ook met ritme aan zonder ORCHESTRATION, en tijdens bladeren door het display (LED-multiplex). Analyse: RMS (A-gewogen en ongewogen), spectrum 0-96 kHz, pieken (brom, klokfluit, LED-scan).

**M3. Samplerate en spiegelfrequenties.** Sinus-voice, C4, C5, C6, C7, elk 3 s, volume 5, 192 kHz. Zoek lijnparen op k·Fs ± f; het 7,2 kHz-filter dempt ze, maar bij 24 bit zijn ze zichtbaar. Ook met één drumgeluid voor de RYP7.

**M4a. Respons over het klavier.** Sinus-voice, elke C (plus E en G#) over het hele bereik, volume 5. Amplitude van de grondtoon. Bevat ook eventuele key scaling; M4b is beter.

**M5. Niveau, headroom en vervorming.** Sinus-voice, A4:
1. TOTAL LEVEL 99, MELODY VOL 1-9, volume 5.
2. MELODY VOL 9, TOTAL LEVEL 60, 70, 80, 90, 99.
3. Akkoorden met 1, 2, 3, 4, 6, 8, 12 noten op MELODY VOL 9, TOTAL LEVEL 99 (octaven en kwinten).
4. Stap 1 bij volume 10.

Analyse: THD en THD+N per stap, en vooral de **golfvorm** van het geclipte signaal: plat (verzadiging), omklappend (wrap) of afgerond (analoog). Eén reeks met lijningang, één met 32 Ω of 33 Ω als last.

**M6. Volumeverloop.** Sinus C6 (1046,5 Hz), volume 0-10. Op 2, 5 en 10 ook C2, C4, C7 (verschuivende hoog- en laagafval, zie 7.3).

**M7a. Kwantisatie, grof.** Trage uitsterving, A4, volume 10, 24 bit, helemaal laten wegsterven. Gefitte uitstervende sinus aftrekken en de rest bekijken: bij zwevende komma daalt de ruis mee in stappen van 6 dB, bij vaste komma blijft de ruis gelijk en groeit de vervorming bij lage niveaus. Sterke oneven harmonischen bij zachte niveaus wijzen op een sprong rond nul.

**M10. Stereo-balans.** Sinus: L en R gelijk? Niveau- en faseverschil. Drums: L/R-verhouding per drumgeluid.

### 9.5 Metingen niveau B (meetpunt op de print)

Apparaat uit, open, dunne draadjes aansolderen of klemmen. Niet met een meetpen aan de QFP-pinnen; gebruik de pootjes van de 8-pens opamps.

Meetpunten:
- **P1 = IC13 pin 7**: TB gebufferd, vóór het 7,2 kHz-filter. Beste beeld van de DAC.
- **P2 = IC13 pin 1**: na het RC-filter.
- **P3 = IC12 pin 1 (L) en pin 7 (R)**: na de mixer.
- **P4 = RYP7 LO/RO** via de 1 µF-condensatoren aan de ingang van IC12 (chipzijde).

**M1. DC-spanningen** zonder noten: OPU pin 51 (VC), pin 42 (TB), +5 A, +9 V, RYP7 pin 15 (CV), IC13 pin 1 en 7, IC12 pin 1, 5 en 7. Dan AC op P1 met een aangehouden sinus; herhalen met MELODY VOL 9, TOTAL LEVEL 99 en een vol akkoord, en kijken of P1 tegen een grens loopt.

**M4b. Overdracht van het analoge pad.** P1 en AUX OUT tegelijk opnemen met de breedband-voice en akkoorden, 60 s. H(f) = Sxy/Sxx. Herhalen met P1 tegen P3 om mixer en eindtrap te scheiden.

**M5b. Waar zit de clipping?** M5 stap 2 en 3 met P1, P3 en AUX. Clipt P1 al, dan zit de grens in de chip; anders analoog.

**M7b. Kwantisatie, fijn.** M7a op P1.

**M8. Tijd-multiplexing** (scoop): P1 bij één noot, een paar µs per hokje. Trapvormig signaal met meerdere niveaus binnen één sampleperiode betekent tijdsloten zoals bij de YM2413. Aantal sloten tellen; herhalen met 2 en 3 noten.

**M9. Drumpad.** P4 en AUX tegelijk met losse drumgeluiden: samplerate, niveau, panning en respons van het drumpad.

### 9.6 Optioneel: luidspreker (M11)

1. Impedantie van een luidspreker meten (REW met meetschakeling, of DC-weerstand).
2. Meetmicrofoon op 10 cm voor één speaker, breedband-voice, tegelijk een referentie op P3 (niveau B) of via een verzwakker (10 kΩ / 1 kΩ) op de luidsprekeraansluiting. Met een stekker in de jack staan de speakers uit.
3. Daaruit een impulsrespons van eindtrap, speaker en kast voor convolutie in de plugin.

### 9.7 Op te leveren

WAV-bestanden (24 bit, 96 of 192 kHz), het tekstbestand met instellingen, de multimeterwaarden van M1, foto's van de print en de scoopbeelden van M8.

---

## 10. Hoe andere emulaties DAC en analoog pad nabootsen

| Project | Techniek | Bruikbaar voor PSS-480? |
|---|---|---|
| ymfm, `roundtrip_fp()` | Rondgang door het 10+3-bit formaat van YM3012/YM3014: lagere bits wegmaskeren afhankelijk van de exponent. | Alleen als M7 een zwevende-komma-DAC aantoont. |
| ymfm, `ym2612::generate` + `dac_discontinuity()` | Sprong rond nul (waarde < 0 krijgt -3, ≥ 0 krijgt +4), dan middelen over 6 kanalen. | Als M7/M8 een vergelijkbare nuldoorgang laten zien. |
| ymfm, `opll_base::generate` | "OPLL has a built-in 9-bit DAC"; multiplexing niet gesimuleerd, alleen gemiddeld. | Redelijke eerste stap voor de PSS-480. |
| Nuked-OPLL, `OPLL_Channel` | Waarde op de MO/RO-pin per chipcyclus, met tekenwaarde voor gedempte sloten. Ruwe tijd-gemultiplexte stroom. | Model voor cycle-exact als M8 multiplexing aantoont; daarna laagdoorlaat en decimeren. |
| Nuked-OPN2 | YM2612-modus met tekentruc; YM3438-modus zonder ladder. | Idem. |
| Nuked-OPM, `OPM_DAC` | Seriële datastroom naar de YM3012 met mantisse/exponent. | Alleen als de OPU intern zo'n seriële DAC heeft. [O] |

Voor het analoge deel:

- Lineaire RC-trappen als eerste-orde IIR-filters (bilineair met prewarping), of als wave digital filter (bijv. chowdsp_wdf) als potmeterstand en belasting moeten meebewegen.
- Niet-lineaire trappen (4558 op 5 V, AN7148) met 2× tot 4× oversampling en een clipfunctie, afgesteld op M5/M5b.
- Ruis als optie, op het niveau uit M2.
- Luidspreker als optionele convolutie met de impulsrespons uit M11.

---

## 11. Voorstel voor het emulatiemodel (na de metingen bijstellen)

1. **FM-kern** op de eigen samplerate van de OPU (uit M3).
2. **DAC-model**: kwantisatie volgens M7, digitale somclipping volgens M5b, eventueel een nuldoorgangssprong. Optioneel multiplexing per slot (M8).
3. **Reconstructie**: hoge interne samplerate, eerste-orde laagdoorlaat 7,23 kHz, decimeren.
4. **Mixer**: FM × -1 naar L en R, drums × -4,7, laagdoorlaat 15,4 kHz, hoogdoorlaten 3,4 Hz (FM) en 15,9 Hz (drums), zachte clipping rond de grens uit M1/M5b.
5. **Volume**: log-potmeter volgens M6, hoogdoorlaat 16-30 Hz afhankelijk van de stand, deler -20,8 dB, laagdoorlaat ca. 37 kHz.
6. **Eindtrap**: +44,5 dB, banddoorlaat volgens M4b, clipping afhankelijk van een "voeding"-parameter (9 V batterij tot 12 V adapter), ruisvloer volgens M2.
7. **Uitgangsmodus**: "Line/AUX", "Koptelefoon" (100 Ω met last), "Luidspreker" (39,8 Hz hoogdoorlaat plus impulsrespons uit M11).

---

## 12. Open vragen

1. DAC van de OPU: resolutie, formaat, samplerate, multiplexing, maximale zwaai op TB. (M1, M3, M7, M8)
2. Waar en hoe de clipping uit de handleiding optreedt. (M5, M5b)
3. Samplerate en DAC-resolutie van de RYP7. (M3, M9)
4. Werkelijke headroom van de 4558's op 5 V. (M1, M5b)
5. Hoe de PSS-680 zijn STEREO CHORUS maakt (via CHA..CHD?). Alleen relevant voor een latere 680-modus.

---

## 13. Bronnen

Schema en forum:
- MAMEdev-forum, "ympsr16: pss480 reverse engineering effort": https://forum.mamedev.org/viewtopic.php?t=1017
- PSS-480 schematic (bijlage, jbevren, 1 nov 2024): https://forum.mamedev.org/download/file.php?id=323
- Circuitbenders-forum, "Yamaha FM chip question": https://www.circuitbenders.co.uk/forum/index.php?msg=14689
- Yamaha Musicians-forum, service manual PSS-480/580: https://yamahamusicians.com/forum/threads/yamaha-pss-480-and-pss-580-service-manual.13194/
- Elektrotanya, PSS-480 Service Manual: https://elektrotanya.com/yamaha_pss-480.pdf/download.html

Handleidingen:
- PSS-480 Owner's Manual: https://archive.org/details/manualzz-id-901736
- PSS-680 Owner's Manual: https://archive.org/details/manualzz-id-819658

Emulatoren:
- MAME `ympsr16.cpp`: https://github.com/mamedev/mame/blob/master/src/mame/yamaha/ympsr16.cpp
- ymfm: https://github.com/aaronsgiles/ymfm
- Nuked-OPLL: https://github.com/nukeykt/Nuked-OPLL
- Nuked-OPN2: https://github.com/nukeykt/Nuked-OPN2
- Nuked-OPM: https://github.com/nukeykt/Nuked-OPM

Datasheets:
- AN7148: https://static.chipdip.ru/lib/073/DOC001073773.pdf
- NJM4558/4559: https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/697/NJM4558_59_11-0-13.pdf
- YM3014B: https://bitsavers.mirrorservice.org/components/yamaha/YM3014B_199403.pdf
- YM3012: https://bitsavers.mirrorservice.org/components/yamaha/YM3012_199204.pdf
- YM2413: https://bitsavers.mirrorservice.org/components/yamaha/YM2413_199606.pdf
- Yamaha LSI-catalogi 1987/1989/1990: https://bitsavers.mirrorservice.org/components/yamaha/

---

## 14. Bestanden

- `figures/`: uitsneden uit het schema en de AN7148-datasheet (01 OPU-uitgang, 02 buffer en RC-filter, 03 buffer naar mixer, 04 mixer IC12, 05 RYP7, 06 volume en AN7148, 07 speakers en jack, 08 voeding, 09/10 onderdelenlijst, 11 blokschema, 12 AN7148-grafieken).
- `downloads/` (onbetrouwbare data, alleen gelezen):
  - `mamedev_forum/323_pss480-schematic.png`: het volledige schema (8864 × 6512), plus overige bijlagen uit de draad.
  - handleidingen PSS-480 en PSS-680 (pdf + txt)
  - datasheets AN7148, NJM4558, YM3014B, YM3012, YM2413 (pdf + txt)
  - Yamaha LSI-catalogi 1987, 1989, 1990
  - `emu_src/`: broncode van ymfm, Nuked-OPLL, Nuked-OPN2, Nuked-OPM
