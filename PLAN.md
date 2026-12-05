# Plan van aanpak: Thrift Store FM

Een plugin die de FM-klank van de Yamaha PSS-480 nabootst, van Lloyd Stellar.

Bijgewerkt 5 december 2026. Gebaseerd op de zes onderzoeksrapporten in `research/`.

## Beslissingen

- **Open source**, licentie AGPL-3.0. Privé dev-repo op GitHub, later een publieke versie.
- **Alleen de FM-kant.** De drums (YM3419 "RYP7") vallen buiten het project.
- **Geen metingen aan de hardware.** We werken met wat er openbaar te vinden is: de firmware-ROM, het schema, de handleidingen en bestaande emulatoren (ymfm).
- **Referentie voor kalibratie:** de PS-48 samplepack van Reverb Machine (alle 100 presets). Alleen lokaal in `reference/`, nooit in git.
- **Framework:** JUCE 9 (AGPLv3). Formaten: VST3, AU (macOS), LV2 (Linux), Standalone.
- **Builds:** Linux hier, Windows op Eriks pc (`scripts/build-windows.ps1`), macOS via een GitHub-workflow die alleen met de hand start.
- **Interface:** ontwerp B ("Het paneel"), alle teksten in het Engels.
- **Naam:** Thrift Store FM, fabrikant Lloyd Stellar. Geen "PSS-480" of "PortaSound" in de productnaam.
- **Fabriekspresets** worden meegeleverd (3,2 KB voicedata uit de ROM, zoals Dexed dat met de DX7-presets doet).
- **Drie banks** als tabbladen, standaard FACTORY: FACTORY (programma 0-99, de ROM), TECHNO/ELECTRO (100-199, 40 eigen klanken, zie `research/08-techno-bank/`) en USER (200-299). De USER-bank staat als JSON in `Lloyd Stellar/Thrift Store FM/User Bank.json` in de map met programmagegevens van de gebruiker (Windows `%APPDATA%`, macOS `~/Library/Application Support`, Linux `~/.config`) en is dus gedeeld tussen projecten. Lege plekken heten INIT. Program change kiest een plek in de bank die speelt.
- **SUB** (niet op de PSS-480): een sinus 1 of 2 octaven onder elke noot, volgt per kanaal F-number/block en de envelope van de carrier, gemengd na de analoge trap. Knop SUB (OFF/−1/−2) en SUB LEVEL (−24 tot +6 dB, 0 dB = carrier op TL 13). Standaard aan (−1) bij de 19 bassen van TECHNO/ELECTRO, uit bij FACTORY.
- **Vintage filter**: losse module achter de synth (na de +13 dB, vóór VOLUME), standaard uit, nooit door een voice gezet. Modellen: jc303 (TB-303 diode ladder, Wasp, MS-20; AGPL-3.0-or-later), Mz101 (SH-101/IR3109, AGPL-3.0, HPF toegevoegd als mix van de trappen) en HyperionMoog uit MoogLadders (Moog, Unlicense). Gekozen na onderzoek naar sst-filters, Faust, Open303, Vital, Odin 2, RobotBoy en lemus: jc303 is uit het schema afgeleid en tegen SPICE gecontroleerd en heeft dezelfde licentie. Draait 4x/2x overgesampled (intern ±176-192 kHz); OFF is een even lange vertraging, zodat de latency nooit verandert. Per model een compensatietabel voor het niveauverlies door resonantie, gemeten met sinussen.
- **Uitgangsniveau:** vast +13 dB na de analoge trap, met een zachte knik vanaf -3 dBFS. Bij +13 dB piekt een akkoord van vier noten op een luide preset net onder 0 dBFS (Erik in Ableton; +18 dB was alleen met één toets goed). De VOLUME-knop staat standaard op 0 dB (-24 tot +12).

## Waar we staan

Het geluid komt uit de YM3420 "OPU": een 65C02 met een 2-operator FM-synth (12 stemmen), MIDI en een D/A-converter in één chip, op een kristal van 5,5 MHz. Er bestaat geen datasheet en geen emulatie.

Vast uit de firmware (`research/04-firmware/report.md`, eigen analyse van de disassembly):
- de 100 presets, de F-number-tabel, de key-scaling-tabellen;
- de registerindeling: operatorregisters per slot, kanaalregisters `0x18`-`0x3F` waarbij **databit 7 het oneven kanaal van een paar kiest**, key-on via `0x08`;
- hoe de firmware TL, toonhoogte, vibratodelay en sustain afhandelt.

Afgeleid: de **samplerate is vrijwel zeker 5,5 MHz / 96 = 57.292 Hz**. Alleen bij die deler komt de firmware-tabel exact op A = 440 Hz uit met een fase-accumulator van 2^23. Het past ook bij 24 operators × 4 klokken.

Correctie op de eerste versie van dit plan: ik vermoedde dat bit 7 van register `0x18` de reverb aanzet. Dat klopt niet; dat bit is de kanaalkeuze. Hoe REVERB in de chip werkt, is nog onbekend. Het model gebruikt voorlopig de reverb-trap van ymfm's OPQ.

Alle aannames staan per onderdeel in `docs/opu-model.md`.

## Opbouw

```
MIDI ──► Firmware ──► registerschrijfacties ──► OpuChip ──► AnalogStage ──► Resampler ──► host
         (12 stemmen,                           (ymfm-engine,  (RC-filters    (57.292 Hz
          LKS, vibratodelay,                     OPU-registers, uit het        naar 44,1/48/
          sustain/SRR, pitch)                    57.292 Hz)     schema)         96 kHz)
```

De firmwarelaag is opnieuw geschreven in C++ op basis van de disassembly. De originele firmware draait dus niet in de plugin, en de ROM hoeft niet meegeleverd te worden.

## Fasen

### Fase 1: prototype (klaar)
- Kern in `src/core/`: OPU-model op ymfm, firmwarelaag, analoge trap, resampler.
- JUCE-plugin met alle 100 presets, de paneelparameters van de DIGITAL SYNTHESIZER, VIBRATO, SUSTAIN, REVERB, pitch bend en tuning.
- Tests: stemming (440 Hz bij 44,1/48/96 kHz), alle presets geven geluid, sysex heen en terug.
- pluginval strictness 10 zonder fouten (VST3, Linux).
- Render-tool: `pss480-render --all --out-dir <map>`.

### Fase 2: firmware verder ontleden (klaar)
De originele firmware draait nu in een emulator (`research/04-firmware/tools/fwemu.py`), en `compare_firmware.py` legt onze firmwarelaag ernaast. Presets 1-99 komen register voor register overeen. Opgelost:
- velocity (ROM-tabel), MELODY VOL, pitch bend (±12, alleen de MSB), vibratovertraging (26 ms per eenheid);
- REVERB is bit 7 van het TL-register: een functie van de chip zelf;
- SUSTAIN/CC64 en VIBRATO/CC1 werken direct op alle kanalen;
- portamento (per noot, vanaf de vorige noot);
- stemtoewijzing: laagste vrije kanaal;
- registers `0x0A`-`0x0F` zijn timers; `0x16`/`0x17`/`0x1E` zijn de LFO.

Nog open, voor fase 3: de schaal van de LFO-snelheid en -diepte, wat de reverb-vlag in de chip precies doet, en de portamentosnelheden 1, 2, 4 en 5. Details in `docs/opu-model.md`.

### Fase 3: kalibreren tegen de PS-48 samplepack
- Erik koopt de pack en zet hem in `reference/ps48/`.
- Een script dat per preset en noot de opname naast onze render legt: toonhoogte, envelope-verloop, spectrum. Uitkomst: een foutmaat per preset.
- Daarmee de onzekere parameters bijstellen: envelope-tijden (rate-schaal en klokdeler), golfvormen, LFO-snelheid en -diepte, DT1-stappen, de DAC en de clipping.
- Eerste aanwijzing uit de Legowelt-demo's (`docs/reference-material.md`): boven 8 kHz heeft ons model 8 tot 16 dB meer hoog. Die demo's gingen wel door pedalen; eerst controleren met de PS-48 pack.
- Voorbehoud: we weten niet hoe de pack is opgenomen (welke uitgang, welke bewerking). Absolute niveaus en het hoge frequentiegebied zijn daarom minder betrouwbaar dan toonhoogte en envelope-vormen.

### Fase 4: afwerking van het geluid
- DAC-model (kwantisatie, eventueel multiplexing) als de kalibratie daar aanleiding toe geeft.
- Eindtrap (AN7148) en de clipping van de 5 V-opamps.
- Optioneel een luidsprekermodus.

### Fase 5: plugin af
- Interface gebouwd in JUCE (december 2026): ontwerp B, met het in Blender gerenderde, vergeelde klavier. Nog te doen: de keuze tussen ontwerpen netjes vastleggen (DESIGN.md) en verfijnen na gebruik.
- Echte interface. Uitgangspunt: de indeling van het Ctrlr-panel van Martin Tarenskeen (COMMON, MODULATOR, CARRIER, envelopegrafiek, presetlijst), zie `docs/reference-material.md`. Daarin zitten alle parameters van het sysex-formaat.
- Randomknop zoals in dat panel: elke byte uit een willekeurige fabrieksklank.
- Portamento (Legowelt noemt het polyfoon), zodra fase 2 laat zien hoe de firmware het doet.
- Pagina met de "verborgen" parameters die het sysex-formaat wel heeft maar het paneel niet.
- Sysex importeren en exporteren (de code staat al in `Voice.cpp`), zodat klanken uitwisselbaar zijn met een echte PSS-480.
- Keuze tussen "Authentiek" (12 stemmen, gedrag van mode 99) en "Uitgebreid" (meer stemmen, velocity-curve).
- Windows-build op Eriks pc, macOS-build via de workflow, publieke repo.
- macOS-installer: `packaging/macos/make-pkg.sh` maakt één ongesigneerde .pkg (VST3, AU, app, los te kiezen, ad-hoc gesigneerd); de workflow zet hem met `packaging/INSTALL.txt` en de handleiding in een zip. Nog niet getest op een Mac.
- Handleiding (Engels): `docs/manual/manual.src.html`, gebouwd met `scripts/manual/build_manual.sh` (schermafbeeldingen, figuren uit echte renders, PDF via Chromium).

## Risico's

- **Geen datasheet.** Het chipmodel blijft deels een benadering. De samplepack laat zien hoe groot de afwijking is, maar niet altijd waar die vandaan komt.
- **Onbekende opnameketen van de PS-48 pack.** Zie fase 3.
- **Firmwarerevisie.** De dump is XE418C0; er bestaan ook B0 en E0. De presets kunnen per revisie licht verschillen.
- **Naam en merk.** "PSS-480" en "PortaSound" zijn namen van Yamaha. De productnaam is daarom Thrift Store FM; in teksten noemen we de PSS-480 alleen als inspiratie, met de vermelding dat we niets met Yamaha te maken hebben.
- **Mac zonder ondertekening.** Zonder Apple Developer-account blokkeert macOS de plugin tot de gebruiker hem vrijgeeft. Dat moet in de installatie-instructies.
