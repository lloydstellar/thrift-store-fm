# Referentiemateriaal

Alles hieronder staat lokaal in `reference/` en gaat niet in git.

## Legowelt: demo's (`reference/legowelt/demos/`)

Bron: https://legowelt.org/pss480-music-station/ . Zes improvisaties op de PSS-480, MP3 320 kbps, 44,1 kHz, samen ongeveer 23 minuten:

| Bestand | Duur | Inhoud |
|---|---|---|
| BestPanFlutePatchInTheWorld | 54 s | Panflute (preset 47), met portamento |
| BrassMoodsWithChorus | 290 s | FM-brass met chorus |
| FloatingLikeABalloonWithStrawberryMousse | 192 s | zachte FM-klanken |
| SnazzyJazz | 100 s | met drums |
| SpySoundtracks | 237 s | |
| Tweaking2OPvectors | 502 s | parameters draaien tijdens MIDI-sequencing |

Beperking: Legowelt speelde via een chorus- en een reverbpedaal (Mooer) en een Soundcraft-mixer. Voor kalibratie zijn deze opnames dus alleen een grove aanwijzing, niet een referentie per sample.

Eerste vergelijking, gemiddeld spectrum ten opzichte van 1 kHz:

| | 4 kHz | 8 kHz | 10 kHz | 12 kHz | 14 kHz |
|---|---|---|---|---|---|
| Legowelt, Panflute-demo | -18 dB | -37 dB | -45 dB | -53 dB | -58 dB |
| Ons model, preset 47 | -21 dB | -34 dB | -37 dB | -40 dB | -42 dB |

Boven 8 kHz heeft ons model 8 tot 16 dB meer hoog. Dat kan liggen aan de pedalen en de mixer, aan andere noten, of aan iets dat in ons model ontbreekt: de DAC, de eindtrap, of een lagere samplerate. Dit is een punt voor fase 3 (kalibratie). Script: `ltas.py` in de scratchpad van de sessie van 5 december; opnieuw te maken als het nodig is.

Twee uitspraken op de pagina die niet kloppen met de andere bronnen of nuttig zijn:
- Legowelt noemt als chip de YM7129 (OPK2). De service manual en MAME zeggen YM3420 (OPU). Wel past het bij wat d-tech schrijft: de OPK is "otherwise similar" aan de OPU.
- "Polyphonic portamento" en de vele "geheime" parameters via MIDI. Portamento staat nog niet in ons model (zie PLAN.md, fase 2).

PSS-380-samples (legowelt.org/samples): er staat bij die pack "will be back soon", zonder link. De PSS-380 heeft ook een andere chip (OPK).

## Ctrlr-panel van Martin Tarenskeen (`reference/ctrlr-panel/`)

Bron: http://ctrlr.martintarenskeen.nl , `yamaha-pss480-20220225.bpanelz` (nog steeds de nieuwste versie) en een screenshot. Ctrlr zelf is open source; het panel is een JUCE ValueTree met Lua-scripts. Gedecodeerd met `scripts/decode_ctrlr_panel.py` naar `panel.json`, de 33 Lua-scripts staan in `lua/`.

### Indeling (handig voor onze interface)

Drie blokken, plus een kop en een presetlijst:

- **COMMON** (verticale strook links): Feedback 0-7, PM Sens 0-7, AM Sens 0-3, VIB Delay 0-127, en schakelaars VIBRATO en SUSTAIN (op de screenshot ook PORTAMENTO).
- **MODULATOR** en **CARRIER**, twee identieke rijen:
  - bovenste rij: Freq Mult 0-15, Coarse Detune (DT2, aan/uit), Fine Detune -7..+7, AR 0-63, D1R 0-63, D2R 0-63, D1L 0-15, RR 0-15, SRR 0-15;
  - onderste rij: Sine Table (4 golfvormen), AM Enable, R.Key Scale 0-3, L.Key Scale Lo 0-15, L.Key Scale Hi 0-15, en rechts Mod. Level resp. Total Level 0-99.
- **Kop**: user bank 1-5, LOAD/SAVE (.syx), GET/PUT naar het keyboard, INIT, RNDM, COPY/PASTE.
- **Rechts**: een envelopegrafiek met beide operators (carrier cyaan, modulator geel; dunne lijn = release met SUSTAIN), en de lijst met 100 presets.

Dat is precies het complete sysex-voiceformaat: alles wat het keyboard via MIDI accepteert, ook wat het eigen paneel niet laat zien. Voor onze interface is dit een goed uitgangspunt.

### Details uit de Lua-code

- **D1L wordt omgekeerd getoond** (`15 - waarde`), zodat een hogere knopstand een hoger sustainniveau betekent. In het geheugen is D1L een verzwakking.
- **Fine Detune:** nibble 0-7 is positief, 9-15 is -1 tot -7 (`8 - waarde`), 8 is "-0".
- **Feedback-byte** wordt geschreven als `8 × FB + 64`: bit 6 altijd aan, net als in de firmware.
- **Mod. Level / Total Level** = `99 - TL`, net als op het keyboard.
- Het panel schrijft de "doet er niet toe"-bytes (17-19, 23) als 0. De fabrieksklanken hebben daar wel waarden staan.
- **RNDM** maakt een klank door voor elke byte een willekeurige fabrieksklank te kiezen en daar die byte uit over te nemen. Zo blijven de waarden binnen wat Yamaha zelf gebruikte. Een leuk idee voor onze eigen randomknop.
- **PUT** stuurt de voice als sysex en daarna twee keer program change 100 + bank, zodat het keyboard de nieuwe klank meteen gebruikt.
- Wijzigingen worden een seconde na de laatste knopbeweging automatisch verstuurd (`pssAutoPut`).
