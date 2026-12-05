# Thrift Store FM

Open-source plugin (VST3, AU, LV2, Standalone) van Lloyd Stellar die de FM-klankopwekking van de Yamaha PortaSound PSS-480 nabootst. Licentie AGPL-3.0 (vanwege JUCE). De drums (YM3419 "RYP7") vallen buiten het project. Gebruik "PSS-480" en "PortaSound" niet in de productnaam: dat zijn namen van Yamaha.

Referentiemateriaal staat lokaal in `reference/` (nooit in git): de Legowelt-demo's en het gedecodeerde Ctrlr-panel, zie `docs/reference-material.md`.

Lees eerst:
- `PLAN.md`: aanpak, fasen en beslissingen
- `docs/opu-model.md`: wat in het chipmodel zeker is en wat gegokt
- `research/*/report.md`: de onderzoeksrapporten

## Opbouw

- `src/core/`: platformonafhankelijke kern zonder JUCE
  - `OpuChip`: de YM3420 "OPU", een eigen registerklasse op de FM-engine van ymfm
  - `Firmware`: MIDI naar registerschrijfacties, nagebouwd uit de disassembly van de PSS-480-firmware
  - `AnalogStage`: de analoge uitgang volgens het schema
  - `Resampler`: van de chip-samplerate (57.292 Hz) naar de host
  - `Engine`: alles aan elkaar
  - `RomData.cpp`: gegenereerd door `scripts/extract_rom_tables.py`, niet met de hand bewerken
  - `TechnoBank.cpp`: de TECHNO/ELECTRO-bank, gegenereerd door `scripts/make_techno_bank.py` uit `research/08-techno-bank/patches.json`, niet met de hand bewerken. Na een wijziging: renderen (`pss480-render --bank techno`) en het niveau controleren, zie het rapport daar.
- `src/plugin/`: JUCE-wrapper. Programma's 0-299 over drie banks (FACTORY, TECHNO/ELECTRO, USER).
  - `UserBank`: de USER-bank, 100 plekken als JSON in de map met programmagegevens van de gebruiker.
  - `VintageFilter`: de filtermodule achter de synth (Moog, TB-303, SH-101, Wasp, MS-20), met code uit `third_party/` (zie `third_party/README.md`).
  - `PluginEditor`: de interface, ontwerp B uit `docs/ui-studies/` ("Het paneel"), getekend op 960 × 763 en geschaald met vaste verhouding.
  - `ui/Theme`: kleuren uit het logo en de lettertypen (Barlow, OFL, in `assets/fonts/`).
  - Logo, klavier-renders en lettertypen zitten als binaire data in de plugin.
- `scripts/blender/render_keyboard.py`: rendert het vergeelde klavier naar `assets/keyboard/` (zie `research/07-keys/`).
- `src/tools/ui_snapshot.cpp`: `pss480-ui-snapshot out.png [program] [deep|save|random|filteron|banktest|filtertest] [scale]` maakt een afbeelding van de editor zonder venster. `banktest` schrijft in de echte USER-bank: draai het met een tijdelijke `HOME`.
- `docs/manual/`: de handleiding. Bewerk `manual.src.html`, en bouw met `scripts/manual/build_manual.sh` (maakt `manual.html`, de schermafbeeldingen en `Thrift Store FM Manual.pdf`). Draai dat opnieuw na elke wijziging aan de interface.
- `packaging/`: `INSTALL.txt` en `macos/make-pkg.sh` (de .pkg-installer, gebruikt door de macOS-workflow).
- `src/tools/filter_response.cpp`: `pss480-filter-response [cutoff] [resonance] [amplitude]` meet de frequentiekarakteristiek van de filtermodule met sinussen (voor de figuur in de handleiding, en om de niveautabellen in `VintageFilter.cpp` te controleren).
- `src/tools/render.cpp`: rendert presets naar WAV (`--bank techno` voor de tweede bank), handig voor A/B-vergelijkingen
- `tests/test_core.cpp`: kerntests (stemming, presets, sysex)

## Bouwen

Linux (hier ontwikkeld):

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
./build/pss480-render --all --out-dir /tmp/renders
```

Alleen de kern zonder JUCE: `-DPSS_BUILD_PLUGIN=OFF`.

Windows: op Eriks eigen pc, zie `docs/BUILD_WINDOWS.md` (`scripts/build-windows.ps1`). Niet via GitHub Actions.

macOS: `.github/workflows/macos.yml`, alleen met de hand starten (workflow_dispatch). Niet automatisch bij push: macOS-minuten zijn duur op een privé-repo.

Validatie: `xvfb-run -a pluginval --strictness-level 10 <pad naar .vst3>` (met editortests op een virtueel scherm).

## Regels

- De firmware-ROM, samplepacks en alles in `research/**/downloads/` gaan nooit in git (zie `.gitignore`).
- Elke aanname over de chip komt in `docs/opu-model.md`, met de reden.
- Teksten voor gebruikers (README, release notes): geen em dashes, geen AI-taal; zie Eriks globale instructies.
- Alles in de plugin zelf (interface, code, commentaar, presetdata) is Engels. Documentatie en onderzoek mogen Nederlands zijn.
