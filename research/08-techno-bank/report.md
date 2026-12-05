# TECHNO/ELECTRO-bank

De tweede bank van Thrift Store FM: 40 FM-klanken voor techno en electro. Het gaat om klanken die niet per se een ander instrument nadoen, maar die alleen met FM zo klinken. De bron is `patches.json`. `scripts/make_techno_bank.py` maakt daar `src/core/TechnoBank.cpp` van:

```sh
python3 -I scripts/make_techno_bank.py research/08-techno-bank/patches.json src/core/TechnoBank.cpp
```

De klanken zijn op papier ontworpen met de recepten hieronder, daarna gerenderd en gemeten (zie "Niveau"). Op het gehoor zijn ze nog niet bijgesteld.

## Bronnen

**Detroit techno en house (4-op Yamaha).** Attack Magazine noemt de DX100 "a Detroit techno classic", gebruikt door Juan Atkins, Derrick May en Kevin Saunderson ([Attack](https://www.attackmagazine.com/reviews/the-best/top-ten-most-underrated-synths/5/)). Volgens Ableton Learning Music is de bas van Inner City "Good Life" de DX100-preset "Solid Bass" ([Ableton](https://learningmusic.ableton.com/make-basslines/good-life.html)). De TX81Z-versie heet "Lately Bass" ([Wikipedia](https://en.wikipedia.org/wiki/Yamaha_TX81Z)). Polynominal schrijft dat die ruwweg op algoritme 2 staat, met een andere golfvorm op één operator ([Polynominal](https://polynominal.com/lately-bass-yamaha-tx81z-dx100/index.html)). Op Elektronauts noemen ze feedback en golfvorm als de kern ([Elektronauts](https://www.elektronauts.com/t/digitone-solid-bass-tips/204762)), en houden ze techno-bassen bij simpele ratio's, omdat "weirder settings get atonal fast" ([Elektronauts](https://www.elektronauts.com/t/creating-techno-style-bass-sounds/142894)).

Voor deze chip betekent dat 1:1 met feedback en een modulator met golfvorm 2 of 3, met een snelle decay op de modulator. De chip heeft maar twee operators, dus de tweede modulator van algoritme 2 valt weg. De exacte waarden van Solid Bass en Lately Bass zijn niet gevonden (de Gearspace-draad met schermafbeeldingen gaf een 403). DETROIT BASS en LATELY STYLE zijn daarop geïnspireerd en geen kopie.

**Mega Drive.** Yuzo Koshiro probeerde volgens Wikipedia in Streets of Rage "to reproduce the Roland TR-808 and TR-909 beats and Roland TB-303 synths using FM synthesis" ([Wikipedia](https://en.wikipedia.org/wiki/Music_of_the_Streets_of_Rage_series)). Daar komen ACID FM, METAL HAT en 16BIT PLUCK vandaan.

**Electro.** Over FM bij Cybotron, Model 500 of Aux 88 is niets bruikbaars gevonden. Eén forumbericht zegt dat Drexciya vooral een DX100 gebruikte ([ModularGrid](https://modulargrid.net/p/forum/posts/view/27209)), maar dat is niet gecontroleerd.

**Moderne FM-techno.** Een modulator op 0,5x legt een suboctaaf onder de toon (dub techno op de M8, [Waterloo](https://cs.uwaterloo.ca/~plragde/flaneries/TM8C/Dub_techno_with_the_FM_Synth.html)). Een LFO op het niveau van de modulator geeft een wobble die harmonischen toevoegt in plaats van wegfiltert ([Attack](https://www.attackmagazine.com/technique/tutorials/dirty-fm-bass/)).

**Recepten.** Deeltonen liggen op |C ± k·M|. 1:1 geeft de hele harmonische reeks (zaagachtig), 1:2 vooral oneven harmonischen ([SFU](https://www.sfu.ca/sonic-studio-webdav/cmns/Handbook5/handbook/fmtut.html)). Bij niet-gehele ratio's klinkt het metalig, en de helderheid moet sneller wegzakken dan het volume ([MusicRadar](https://musicradar.com/how-to/fm-synthesis-sounds-actually-use), [MusicRadar](https://musicradar.com/how-to/how-to-program-a-percussive-synth-bass-sound-using-an-fm-synth)). Een bel krijgt een niet-gehele ratio en een index die langzaam zakt. Een trommel krijgt ratio 1/√2, lage index en een korte envelope ([Cycling '74](https://docs.cycling74.com/legacy/max5/tutorials/msp-tut/mspchapter11.html)). DT2 (+600 cent, ×1,414) komt hier goed van pas: MUL 1 met DT2 is 1:1,41, MUL 0 met DT2 is 1/√2.

**OPL2-banken.** Negen klanken zijn vertaald uit de SBI-bestanden van Freedoom ([GitHub](https://github.com/freedoom/freedoom/tree/master/lumps/genmidi)): WAH BASS, FM BRASS HIT, ORCH HIT, TUBE BELL, CRYSTAL, FM KICK, METAL HAT, FM COWBELL en METAL PAD. Freedoom noemt die set zelf "not so good", dus het zijn startpunten. De registerbetekenis komt uit de [OPL2-referentie](https://saxxonpike.github.io/TechDocs/oplref.html). De vertaling: MULT 1-op-1, AR/DR ×4, SL naar D1L, een niet-aanhoudende EG naar D2R ≈ 4×RR, KSR naar RKS 1, golfvorm 0/1/2/3 naar 0/2/1/3. Klanken met additieve opbouw zijn overgeslagen, omdat het algoritme van de chip vastligt.

## Indeling

Het gaat om 10 bassen, 8 stabs, 5 plucks, 5 bellen, 5 percussieklanken, 3 leads, 2 pads en 2 effecten. In `patches.json` staan bij elke klank de categorie, het bereik waarin hij het best klinkt (Yamaha-telling, C3 = MIDI 60) en een korte uitleg.

## Niveau

Het eerste ontwerp had de carrier-TL op 0 tot 12 staan. Dat was te luid. Gerenderd met `pss480-render --bank techno` (een arpeggio en een akkoord van vier noten in het eigen bereik van de klank) piekten de klanken op -3 tot -6 dBFS. De factory-presets komen met hetzelfde akkoord uit op een mediaan van -14 dBFS (p90 -10). Met de vaste versterking van +13 dB in de plugin was dat ver in het rood geweest.

Daarom is per klank de carrier-TL verhoogd (0,75 dB per stap), totdat het akkoord op -13 dBFS piekte en één noot niet luider was dan -27 dB RMS. De twee zachtste klanken zijn juist luider gezet: METAL HAT (TL 8 naar 2) en FM BRASS HIT (8 naar 5). Na de aanpassing pieken alle 40 tussen -12,7 en -13,4 dBFS. Met +13 dB komt een akkoord dus net onder 0 dBFS uit, en wat erboven komt vangt de zachte knik vanaf -3 dBFS op.

WOOD PLUCK klonk maar 60 ms en heeft een tragere decay gekregen (carrier D1R 38 naar 32). BLIP blijft bewust zo kort.

## Wat de chip niet kan

- Er is geen pitch-envelope, dus FM KICK en DEEP TOM hebben geen pitch-sweep. Ze bestaan uit een klik en een sinus.
- Er is geen velocity, dus ook geen 303-accent.
- Akkoordstabs speel je als akkoord (12 stemmen). FIFTH STAB en MAJOR STAB maken met één vinger een kwint of een majeurakkoord uit de zijbanden. Een mineurakkoord met één vinger kan niet: zijbanden op gelijke afstand geven alleen 2:3:4 en 3:4:5.

## Tweede ronde (december 2026)

Erik heeft de eerste 40 beluisterd en tien afgekeurd: DETROIT BASS, SUB FM BASS, DUB SUB, CHORD STAB, DUB CHORD, BLIP, WOOD PLUCK, FM KICK, METAL HAT en DEEP TOM. Wat die gemeen hebben: bijna-sinus, braaf, heel kort, of een drum zonder pitch-envelope. De 30 die bleven zijn rauwer, met feedback, een hoge index, inharmonische verhoudingen en beweging. Met die richting hebben drie agents naar 2-op-klanken gezocht, elk in een eigen hoek. Zij renderden en maten elke klank met `pss480-render --hex` en `scripts/analyze_render.py`.

De 70 nieuwe klanken komen uit drie bronnen:

- **34 uit OPL-banken.** De meeste komen uit de SBTimbre 3.50-banken van Jamie O'Connell (`SYNLEAD*.IBK` in de [libADLMIDI-verzameling](https://github.com/Wohlstand/libADLMIDI/tree/master/fm_banks), MIT). Twee komen uit de 2-op-bank van The Fat Man (MIT) en vijf uit de [instrumentenbibliotheek van Furnace](https://github.com/tildearrow/furnace/tree/master/instruments/OPL), die vrij te gebruiken is. Vertaald met de tabel hierboven. OPL3-golfvormen 4-7 bestaan op deze chip niet: HOOVA en SNAP BASS zijn daarom benaderingen.
- **34 eigen ontwerpen** naar recepten met een bron. Gebruikt zijn Yamaha's FM-lessen (yamahasynth.com), Sound On Sound "Synth Secrets", Elektronauts (Digitone, hoover), Nail The Mix, MusicRadar, Attack Magazine, de M8-tutorial over dub techno en Battle of the Bits. Per klank staat de bron in `patches.json`.
- **2 uit de ROM van de YM2413/VRC7**: OPLL BASS en VRC7 BUZZ (tabel uit [emu2413](https://github.com/digital-sound-antiques/emu2413), MIT).

Elke klank in `patches.json` heeft een veld `source` en, waar nodig, `license` en `changes`. Drie kandidaten zijn afgevallen omdat ze op een andere leken (GROWL PLUCK, WUZZLE BASS) of een sub-bas waren (QUARTER SUB).

De schakelaars zijn nu ook per klank vastgelegd. `rev` en `por` zet de plugin bij het laden van het programma (REVERB en PORTAMENTO). VIBRATO en SUSTAIN zitten zoals altijd in byte 23 van de voice.

Daarna zijn alle 100 klanken opnieuw op niveau gebracht volgens dezelfde regel als in de eerste ronde. Alle akkoordpieken liggen nu tussen -13,4 en -12,6 dBFS. De bank is gesorteerd op soort: bassen, stabs, plucks, bellen, percussie, leads, pads en texturen, en effecten.

**Gebruikersklanken voor de PSS-x80.** De agents vonden ook 35 klanken die mensen op de PSS-x80 zelf hebben gemaakt, als sysex in ons eigen formaat. Ze komen van Keri Ferenc, Alfonse (alfonsemusic.com), Lee Borell en Bobby Spasic. Geen van die verzamelingen noemt een licentie. Erik vindt dat geen bezwaar: het zijn eenvoudige voices van 32 bytes. Ze worden gebruikt met de maker in `source` en met een eigen naam. Twee YMF281B-klanken uit emu2413 blijven weg, omdat emu2413 ze zelf een reconstructie noemt en geen ROM-dump. De kandidaten en de ruwe bestanden staan lokaal in `downloads/` (niet in git).

## Derde ronde

Erik keurde ORCH HIT, MAJOR STAB en ATONAL HIT af (slots 20, 22 en 31). Hun plek is opgevuld met drie stabs uit die gebruikersklanken:

- 20: CRUNCH STAB ("Crunchpiano" van Alfonse)
- 22: RASP STAB (T1P03, voice 1, van Lee Borell)
- 31: DIVE STAB ("Brassy Sweepdown" van Alfonse)

"Orch Hit_2" van Keri Ferenc is bewust overgeslagen, omdat ORCH HIT net was afgekeurd. Alle drie zijn op niveau gebracht volgens dezelfde regel (akkoordpiek -13,0 tot -13,1 dBFS).

Een bijvangst: 41 van die sysex-bestanden hebben nibbles boven 15 maar wel een kloppende checksum. `pss::voice::fromSysex` weigert die nu. Als er een sysex-import komt, kunnen we beter de lage 4 bits nemen.
