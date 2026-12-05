# PSS-480: functies, voice-edit en MIDI

Labels: **[B]** bevestigd door de Yamaha-handleiding, **[W]** waarschijnlijk (afgeleid of uit de community), **[O]** onbekend of tegenstrijdig.

## 1. Bronnen
| Bron | URL |
|---|---|
| PSS-480 Owner's Manual (Engels, 50 p.: Exclusive Data Format Add-1..4, MIDI charts Add-5/6) | https://archive.org/details/manuallib-id-2651880 |
| PSS-580 / PSS-680 / PSS-780 handleidingen | https://archive.org/details/manualzilla-id-6953609 , https://archive.org/details/manualzz-id-819658 , https://archive.org/details/manualzz-id-838715 |
| Ctrlr-panel van Martin Tarenskeen (100 preset-records) | https://ctrlr.martintarenskeen.nl/ (via http://web.archive.org/web/20260214114320/https://ctrlr.martintarenskeen.nl/) |
| portasound-js (web-sysex-editor) | https://github.com/mmontag/portasound-js , live op https://portasound.pages.dev |
| bobby's PSSedit (forum, met PSSbanks.zip; login nodig) | https://yamahamusicians.com/forum/viewtopic.php?t=11199 |
| Service manual PSS-480/580 (forum, login nodig) | https://yamahamusicians.com/forum/threads/yamaha-pss-480-and-pss-580-service-manual.13194/ |
| Arduino PSS-680-editor (bevestigt de header F0 43 76 00) | https://diyelectromusic.com/2023/08/02/arduino-pss-680-synth-editor-part-1/ |
| Yamaha Manual Library: "PSS-480 Owner's Manual (Image)" in meerdere talen (site werkt alleen met JavaScript) | https://usa.yamaha.com/support/manuals/ |

## 2. Specificaties [B tenzij anders vermeld]
- Klavier: 49 minitoetsen C1-C5. In Yamaha-nummering is C3 = MIDI 60, dus MIDI 36-84. Geen aanslaggevoeligheid.
- Klank: FM met 2 operators. OP1 is de modulator met feedback, OP2 de carrier. Eén vast algoritme.
- Polyfonie: 12. De begeleiding gebruikt er tot 7 van (bas 1, chord 3, orchestra 3).
- Voices: 100 presets plus 5 gebruikersbanks.
- Drums: 9 PCM-klanken, max 8 tegelijk: bass drum, snare, rim shot, tom low, tom hi, hi-hat closed, hi-hat open, crash en ride. Alleen de drums staan in stereo. FM-voices klinken in het midden.
- Stijlen: 100, elk met 3 intro/fill-ins en 1 ending.
- Effecten: Vibrato, Sustain, Reverb, Portamento (snelheid 1-5, standaard 3) en Duet. Ze werken niet op de begeleiding.
- Tempo: 10-220.
- Transpose: ±12 halve tonen.
- Tuning: ±16 stappen van ca. 3,13 cent (A3 = 440 Hz).
- Melody volume: 1-9, standaard 8.
- Waarschuwing uit de handleiding: met MELODY VOL 9 en TOTAL LEVEL 90 of meer kunnen akkoorden vervormen [B dat het gebeurt, O waar het ontstaat].
- Versterker: stereo 2 x 2 W. Luidsprekers: 2 x 10 cm.
- Aansluitingen: HEADPHONES/AUX OUT, MIDI IN, MIDI OUT, DC 9-12 V. Geen MIDI THRU.
- Voeding: 6 C-cellen of adapter PA-3, PA-4 of PA-40. Het RAM wordt alleen gevoed door de batterijen of de adapter.
- Afmetingen: 668 x 265 x 80 mm, 2,7 kg.
- Bouwjaar: niet in de handleiding. Bronnen noemen 1988; de genoemde accessoires komen uit 1987-88 [O].

## 3. Voicelijst [B]
Nummering bevestigd via de paneeltekening en de verwijzingen in de tekst.

| | | | | |
|---|---|---|---|---|
|00 Synth Brass|20 Flute|40 Ukulele|60 Steel Drum 2|80 Electric Bass|
|01 Jazz Organ|21 Oboe|41 Strings|61 Chimes|81 Wood Bass 2|
|02 Pipe Organ 1|22 Harmonica|42 Alpenhorn|62 Tubular Bells|82 Electric Trumpet|
|03 Piano 1|23 Whistle|43 Bagpipe|63 Hand Bell|83 Wow Trumpet|
|04 Harpsichord 1|24 Music Box|44 Mute Trumpet|64 Carillon|84 Tuba|
|05 Electric Piano 1|25 Honky-Tonk Piano|45 Tenor Sax|65 Synth Tom|85 Alto Sax|
|06 Celesta|26 Toy Piano|46 Jug|66 Timpani|86 Bass Clarinet|
|07 Vibraphone|27 Transistor Organ|47 Panflute|67 Violin 2|87 Bassoon|
|08 Marimba 1|28 Tremolo Organ|48 Ice Block|68 Mute Guitar*|88 Recorder|
|09 Steel Drum 1|29 Small Church Organ|49 Reed Organ|69 Tremolo Guitar|89 Ocarina|
|10 Violin 1|30 Funky Clavi|50 Electronic Organ|70 Rock Guitar 2*|90 Piccolo|
|11 Cello|31 Accordion|51 Pipe Organ 2|71 Pedal Steel Guitar|91 Samba Whistle|
|12 Jazz Guitar|32 Glockenspiel|52 Piano 2|72 12String Guitar|92 Brass Ensemble|
|13 Rock Guitar 1|33 Hawaiian Guitar|53 Harpsichord 2|73 Classic Guitar|93 Woodwind Ensemble|
|14 Wood Bass 1|34 Banjo|54 Electric Piano 2|74 Mandolin|94 Human Voice 1|
|15 Trumpet|35 Bowed Bass|55 Glass Celesta|75 Sitar|95 Human Voice 2|
|16 Trombone|36 Acoustic Guitar|56 Bandoneon|76 Koto|96 Human Chorus|
|17 Horn|37 Harp|57 Street Organ|77 Shamisen|97 Kazoo|
|18 Soprano Sax|38 Picked Bass|58 Synth Bass|78 Jamisen|98 Musical Saw|
|19 Clarinet|39 Slap Bass|59 Marimba 2|79 Mute Bass|99 Sine Wave|

\* Volgens de paneeltekening. De specificatielijst van de 480 (en die van de 680) noemt op 68 en 70 "Rock Guitar 2" en "Rock Guitar 3" [O, te controleren op het eigen paneel].

Stijlen 00-99 volgen de volgorde van de specificatielijst (handleiding p.39). Gecontroleerd tegen de tekstverwijzingen 03 Gospel, 30 Swing Guitar, 77/78 March 1/2 [B voor die vier, W voor de rest].

## 4. Digital Synthesizer (paneel)
| Display | Knop | Bereik | Werking | Sysex-veld | Status |
|---|---|---|---|---|---|
|0 / 1|ATTACK RATE OP1 / OP2|0-63|aanzet van klankkleur / volume, 63 = direct|AR (6 bits)|W; ruwe waarde lijkt gelijk aan paneelwaarde (Sine Wave: 63)|
|2 / 3|DECAY RATE OP1 / OP2|0-63|verloop van klankkleur / uitsterven, 00 = blijft klinken|D1R en/of D2R|O|
|4 / 5|FREQUENCY OP1 / OP2|0-15|frequentiefactor; 0 = octaaf omlaag, 1 = normaal, 2 = octaaf omhoog|MUL|W|
|6|F.B. LEVEL|0-7|zelfmodulatie van OP1|FB|W|
|7|MOD LEVEL|0-99|modulatie-index|paneel = 99 - TL(M)|B|
|8|TOTAL LEVEL|0-99|volume|paneel = 99 - TL(C)|B|

Overige display-symbolen: 9 Transpose, A Tuning, b Melody Vol, c MIDI Mode, d Receive Ch, E Transmit Ch/Bulk Dump [W, van de paneeltekening].

Over DECAY RATE: in vrijwel alle presets is carrier-D1L 0, dan komt de decay van D2R. In 25 van de 100 presets is D1R gelijk aan D2R. De knop werkt waarschijnlijk op D2R of op beide; testen op het toestel.

## 5. Sysex-voiceformaat (format 00) [B]
Berichtopbouw: `F0 43 76 00 <33 bytes als 66 nibbles, hoge nibble eerst> <checksum = (-som van de nibbles) & 7F> F7`, 72 bytes in totaal.
- Geen kanaal of device-ID. Ontvangen kan altijd; het bericht schrijft direct in de aangegeven bank.
- Geen dump-request. De bulk dump start je op het paneel: TRANSMIT CH/BULK DUMP twee keer, daarna VALUE +. Dan komen de 5 banks, melody memory, chord memory en custom drummer achter elkaar.
- Bij een fout verschijnt "Err" en wordt alleen het mislukte deel gewist.

| Byte | Bits | Veld |
|---|---|---|
|0|-|bank 0-4|
|1 M / 2 C|DT1[7:4] MUL[3:0]|DT1: bit 3 van de nibble is het teken, bits 2-0 de grootte|
|3 / 4|x TL[6:0]|0 = paneel 99 ... 99 = paneel 00; ≥ 99 geeft ook 00|
|5 / 6|LKS_HI[7:4] LKS_LO[3:0]|16 curves boven en onder C3|
|7 / 8|RKS[7:6] AR[5:0]||
|9 / 10|AMEN[7] DT2[6] D1R[5:0]|DT2 = 1 betekent +600 cent|
|11 / 12|SIN_TBL[7:6] D2R[5:0]|golfvorm: 0 sinus, 1 sinus², 2 halve sinus, 3 halve sinus²|
|13 / 14|D1L[7:4] RR[3:0]||
|15|x x FB[5:3] x x x||
|16|x PMS[6:4] x x AMS[1:0]||
|17-19, 23, 25-32|x|"does not matter"|
|20 / 21|x SRR[3:0]|sustain release rate|
|22|x VDT[6:0]|vibrato delay|
|24|V[7] S[6]|standaard vibrato / sustain aan|

Niet in het formaat: LFO-snelheid en -vorm, aanslaggevoeligheid en pitch-bend-range.

portasound-js keert AR, D1R, D2R, D1L en RR om (63 - x of 15 - x). Dat klopt niet met de Sine Wave-controle [W].

Andere formaten: 01 melody memory (eventstroom met duur, key on/off, voicewissel, pitch bend en effectbits), 02 chord memory, 03 custom-drummerpatroon (32 tracks, instrumentnummers, volume 0-31 met 0 = maximaal, accent en roll). Zie `manual-pages/`.

## 6. Presets [W]
De 100 records uit het Ctrlr-panel zijn gedecodeerd naar `presets/*.csv`, `*.json` en `*.syx`, met alle velden plus de ongedocumenteerde bytes. Waarom ze te vertrouwen lijken:
- Sine Wave: TL(M) 127 (paneel 00), AR(C) 63, MUL(C) 1. Klopt met de tutorial in de handleiding.
- De V-bit staat aan bij voice 10 en 41, de S-bit bij voice 37. Klopt met de handleiding.
- De init-banks zijn presets 00-04, zoals bij een ALL RESET.
- De "x"-bytes zijn niet nul en verschillen per voice: dat wijst op echte RAM-dumps. Het voorbeeld in portasound-js is dezelfde Synth Brass, maar met die bits op nul.

Herkomst: vermoedelijk bobby's dumps via STORE en bulk dump; dat staat niet in het panel.

Opvallend voor de FM-chip en firmware:
- Byte 15 heeft bij alle voices de vorm 0x40 | FB<<3, net als OPM-register $20 (L-bit aan, algoritme 0).
- Byte 16 lijkt op register $38, en de bytes 1-14 op de registers $40-$E0.
- AR, D1R en D2R zijn hier 6 bits en DT1 loopt van 0 tot 7. Dat past niet op een YM2151.
- Byte 17 is meestal 159, byte 18 is 11 (en 23 bij voices 23-31), byte 19 en 23 variëren. Betekenis onbekend.

## 7. MIDI [B]
- **Mode 00 (keyboard assign), zenden:**
  - Manual/melody memory op het zendkanaal (1-16, standaard 1). Chord op kanaal 11, orchestra op 12-14, bas op 15, ritme op 16.
  - Velocity is vast en hangt af van MELODY VOL.
  - Program change bij elke voicewissel (0-99, banks = 100-104). Bij een stijlwissel gaat een program change naar alle kanalen; het stijlnummer gaat over kanaal 16.
  - CC1 (vibrato aan/uit), CC64 (sustain), CC65 (portamento).
  - Pitch bend alleen op de orchestra-kanalen.
  - Clock en Start/Stop, Active Sensing.
- **Mode 00, ontvangen:**
  - Noten 36-96 op elk kanaal behalve 16, zonder velocity. Kanaal 16 is voor drums.
  - Program change: 0-99 voice, 100-104 bank, 105-127 wordt voice 00-22. Op kanaal 16 kiest program change een stijl (0-99, 100-127 wordt 00-27).
  - CC1/64/65, en clock, start en stop als dat in het filter aan staat.
- **Mode 99 (sound source):**
  - Local off. Multitimbraal op kanaal 1-15 met dynamische stemtoewijzing (12 stemmen, oudste noot valt weg). Drums op kanaal 16, met velocity.
  - Noten 24-108, velocity 1-127, pitch bend met 7-bit resolutie.
  - CC1 en CC64 worden ontvangen; CC65 niet.
  - Geen clock. Standaard krijgt elk kanaal voice 00.
- Het ontvangstfilter is per kanaal aan/uit te zetten, apart voor mode 00 en 99. In mode 00 ook een schakelaar voor externe clock.
- **Drum-noten (ontvangen):** 38 en 49 snare; 44 en 45 bass drum; 46 rim shot; 47, 48 en 50 tom low; 51 rim shot; 52 snare; 53 tom hi; 57 hi-hat closed; 59 hi-hat open; 60 en 61 crash; 62 en 63 ride. Verzonden worden alleen 45, 50, 51, 52, 53, 57, 59, 60 en 63.

## 8. Verschillen met de zusjes [B tenzij anders vermeld]
- **580:** identiek aan de 480, andere kleur [W: forum en Reverb Machine].
- **680:** 61 toetsen, pitch-bendwiel (±12), STEREO CHORUS (ook op de begeleiding), 32 drumklanken met pads, stereo uitgangen, 2 x 12 cm luidsprekers. Dezelfde voice- en stijllijst en hetzelfde voiceformaat; de bulk dump is uitwisselbaar met de 480.
- **780:** als de 680, maar met andere stijlen en een gecategoriseerde voicenummering.
- Voor de emulatie: alle vier gebruiken dezelfde 2-op voiceparameters.

## 9. Audioreferenties
- Demosong, direct opgenomen (vast, dus bruikbaar voor A/B): https://www.youtube.com/watch?v=0ORwxxzc26w
- Keen On Keys deel 1 (FM-synth, test mode, verborgen parameters): https://www.youtube.com/watch?v=86lEtq4Qn1Y ; deel 2 (Music Station): https://www.youtube.com/watch?v=QmLnO8WFtfc ; deel 3 (editor, golfvormen, key scaling): https://www.youtube.com/watch?v=2TfpcAmaPGg ; demo met eigen voices: https://www.youtube.com/watch?v=WdXqRlvc-jY
- Battery Operated Orchestra: https://www.youtube.com/watch?v=ucepPR6U-nw , https://www.youtube.com/watch?v=PTZmeoVPYCA , https://www.youtube.com/watch?v=n3ncETovALw
- Track met uitsluitend PSS-480-klanken: https://www.youtube.com/watch?v=663dsujP41c
- Samplepack PS-48 van Reverb Machine (100 sounds, $30, opnamemethode onbekend): https://reverbmachine.com/sounds/ps48-yamaha-pss-480-samples/
- Geen video gevonden die alle voices één voor één afspeelt; zelf opnemen.

## 10. Te testen op het eigen toestel
1. Volledige referentie-dump: alle 100 presets afzonderlijk STORE naar BANK 1 en bulk dump, vergelijken met `pss480_presets_decoded.csv`.
2. DECAY RATE wijzigen, opslaan, dumpen en bytes vergelijken: past de knop D1R, D2R of beide aan?
3. Hetzelfde voor ATTACK RATE en FREQUENCY.
4. Nakijken wat het paneel bij voice 68 en 70 zegt.
5. Testen wat REVERB doet, en de vibratosnelheid meten.
6. Referentieklanken opnemen in mode 99 met vaste velocity.

## Bestanden
- `downloads/pss480_om_archiveorg.pdf` en `_djvu.txt`: PSS-480-handleiding, 50 pagina's
- `downloads/pss580_om_archiveorg.pdf`, `pss680_om_archiveorg.pdf` en de `*_djvu.txt` van 580, 680 en 780
- `downloads/ctrlr/yamaha-pss480-20220225.bpanelz`, `pss480.bpanel.bin`, `pss480.strings.txt`
- `downloads/portasound-js/`: `portasound.js`, `PSS480.jsx`, `midi-scratchpad.html`, `README.md`
- `presets/pss480_presets_decoded.csv`, `presets/pss480_presets_decoded.json`, `presets/pss480_presets_bank1.syx` (100 voices van 72 bytes, allemaal gericht op BANK 1)
- `manual-pages/`: voiceformaat, melody-, chord- en rhythm-formaten, MIDI-kanalen met drummap, beide MIDI-charts, paneel-uitsneden
