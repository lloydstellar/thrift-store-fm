# Thrift Store FM

A software model of the FM sound of the Yamaha PortaSound PSS-480 (1988), the kind of home keyboard you find in a thrift store for about 30 euros. VST3, AU, LV2 and standalone, by Lloyd Stellar.

The PSS-480 makes its sound with the YM3420 "OPU", a Yamaha chip that combines a 65C02 CPU with a 2-operator, 12-voice FM synth. There is no datasheet for it and no existing emulation. This project rebuilds it from:

- the PSS-480 firmware, which tells us exactly what the chip is fed: register layout, the 100 factory voices, the pitch table and key scaling;
- [ymfm](https://github.com/aaronsgiles/ymfm) by Aaron Giles, whose FM engine models the related Yamaha chips (OPM, OPQ, OPZ);
- the service manual schematic, for the analog output stage.

What is known and what is still a guess is written down in [docs/opu-model.md](docs/opu-model.md).

What you get:

- the 100 factory voices of the PSS-480, with the keyboard's VIBRATO, SUSTAIN, REVERB and PORTAMENTO;
- a TECHNO/ELECTRO bank of 100 raw two-operator voices and a USER bank with 100 slots for your own;
- DEEP EDIT with every voice parameter of the chip, and RANDOM;
- a SUB oscillator and a vintage filter module (Moog, TB-303, SH-101, Wasp, MS-20), both off by default and not part of the original.

The drum section of the PSS-480 is not part of this project.

Downloads for macOS, Windows and Linux are on [lloydstellar.nl](https://lloydstellar.nl). The manual is in [docs/manual](docs/manual/Thrift%20Store%20FM%20Manual.pdf).

## Building

Requirements: CMake 3.25+, a C++20 compiler, Git. JUCE and ymfm are fetched by CMake.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

On Linux JUCE needs the usual development packages (ALSA, FreeType, fontconfig, X11 headers). Windows: see [docs/BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md).

## Packages

- Linux: `scripts/package-linux.sh` builds in an Ubuntu 22.04 container and writes `dist/Thrift-Store-FM-<version>-Linux-x86_64.tar.gz`.
- Windows: `.\scripts\build-windows.ps1 -Package`, see [docs/BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md).
- macOS: the "macOS build" workflow (started by hand) uploads `Thrift-Store-FM-<version>-macOS.zip` with the installer.

## License

AGPL-3.0. ymfm is BSD-3-Clause; the other third-party licences are in [packaging/THIRD-PARTY-NOTICES.txt](packaging/THIRD-PARTY-NOTICES.txt). PortaSound and PSS-480 are names of Yamaha Corporation; this project is not affiliated with Yamaha.
