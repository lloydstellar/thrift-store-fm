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
- `src/tools/ui_snapshot.cpp`: `pss480-ui-snapshot out.png [program] [deep|save|random|filteron|keys|update|banktest|filtertest] [scale]` maakt een afbeelding van de editor zonder venster. `banktest` schrijft in de echte USER-bank: draai het met een tijdelijke `HOME`.
- `docs/manual/`: de handleiding. Bewerk `manual.src.html`, en bouw met `scripts/manual/build_manual.sh` (maakt `manual.html`, de schermafbeeldingen en `Thrift Store FM Manual.pdf`). Draai dat opnieuw na elke wijziging aan de interface.
- `packaging/`: `INSTALL.txt` en `macos/make-pkg.sh` (de .pkg-installer, gebruikt door de macOS-workflow).
- `src/tools/filter_response.cpp`: `pss480-filter-response [cutoff] [resonance] [amplitude]` meet de frequentiekarakteristiek van de filtermodule met sinussen (voor de figuur in de handleiding, en om de niveautabellen in `VintageFilter.cpp` te controleren).
- Update-check: de module `lloydstellar/update-check` (MIT, eigen repo, via FetchContent op een vaste tag). Lees de `CLAUDE.md` en `README.md` daar. In de editor: klik op het logo voor het menu (versie, "Check for updates", website); de melding UPDATE staat naast het logo. Op Linux daarom `NEEDS_CURL TRUE` (libcurl wordt pas geladen als de check draait, `package-linux.sh` controleert dat). Tests en pluginval met `LLOYDSTELLAR_NO_UPDATE_CHECK=1`. Lokaal tegen een werkkopie bouwen: `-DFETCHCONTENT_SOURCE_DIR_LLOYDSTELLAR_UPDATE_CHECK=~/vst/update-check`.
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

Windows: op Eriks eigen pc, zie `docs/BUILD_WINDOWS.md` (`scripts/build-windows.ps1`), of met de hand de workflow `windows.yml`. Nooit automatisch bij push.

macOS: `.github/workflows/macos.yml`, alleen met de hand starten (workflow_dispatch). Niet automatisch bij push.

Validatie: `LLOYDSTELLAR_NO_UPDATE_CHECK=1 xvfb-run -a pluginval --strictness-level 10 <pad naar .vst3>` (met editortests op een virtueel scherm).

## Release

Versie in `CMakeLists.txt` (`project(... VERSION x.y.z)`); daarna de handleiding opnieuw bouwen (de versie staat op de voorpagina). Drie pakketten, elk met een map `Thrift Store FM <versie>` met de plugin, `INSTALL.txt`, `LICENSE.txt`, `THIRD-PARTY-NOTICES.txt` en de handleiding:

- Linux: `scripts/package-linux.sh` (Docker, Ubuntu 22.04, dus glibc 2.35) maakt `dist/Thrift-Store-FM-<versie>-Linux-x86_64.tar.gz`.
- macOS: de workflow "macOS build" met de hand starten (`gh workflow run macos.yml`), daarna `gh run download`. Geeft `Thrift-Store-FM-<versie>-macOS.zip` met de .pkg.
- Windows: de workflow "Windows build" met de hand starten (`gh workflow run windows.yml`), of op Eriks pc `.\scripts\build-windows.ps1 -Package` (zie `docs/BUILD_WINDOWS.md`). Sinds de repo publiek is kosten Actions-minuten niets; Erik vroeg bij 1.0.0 om de Windows-zip via GitHub te bouwen.

Na het online zetten van de pakketten: de versie in `updates.json` op lloydstellar.nl ophogen (zie `docs/server.md` in de update-check-repo). Pas dan zien gebruikers de melding.

`packaging/THIRD-PARTY-NOTICES.txt` komt uit `scripts/make_notices.py`; draai dat opnieuw bij een nieuwe JUCE-versie of nieuwe code van derden. Downloads staan op lloydstellar.nl, de broncode op GitHub (publiek). Commits als `Lloyd Stellar <342993767+lloydstellar@users.noreply.github.com>`.

## Regels

- De firmware-ROM, samplepacks en alles in `research/**/downloads/` gaan nooit in git (zie `.gitignore`).
- Elke aanname over de chip komt in `docs/opu-model.md`, met de reden.
- Teksten voor gebruikers (README, release notes): geen em dashes, geen AI-taal; zie Eriks globale instructies.
- Alles in de plugin zelf (interface, code, commentaar, presetdata) is Engels. Documentatie en onderzoek mogen Nederlands zijn.
