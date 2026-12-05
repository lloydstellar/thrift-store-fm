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
- `src/plugin/`: JUCE-wrapper. Voorlopig de generieke parametereditor; een echte interface komt aan het eind.
- `src/tools/render.cpp`: rendert presets naar WAV, handig voor A/B-vergelijkingen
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

Validatie: `pluginval --strictness-level 10 --skip-gui-tests <pad naar .vst3>`.

## Regels

- De firmware-ROM, samplepacks en alles in `research/**/downloads/` gaan nooit in git (zie `.gitignore`).
- Elke aanname over de chip komt in `docs/opu-model.md`, met de reden.
- Teksten voor gebruikers (README, release notes): geen em dashes, geen AI-taal; zie Eriks globale instructies.
