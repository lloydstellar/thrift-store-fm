# Thrift Store FM

A software model of the FM sound of the Yamaha PortaSound PSS-480 (1988), the kind of home keyboard you find in a thrift store for ten euros. VST3, AU, LV2 and standalone, by Lloyd Stellar.

The PSS-480 makes its sound with the YM3420 "OPU", a Yamaha chip that combines a 65C02 CPU with a 2-operator, 12-voice FM synth. There is no datasheet for it and no existing emulation. This project rebuilds it from:

- the PSS-480 firmware, which tells us exactly what the chip is fed: register layout, the 100 factory voices, the pitch table and key scaling;
- [ymfm](https://github.com/aaronsgiles/ymfm) by Aaron Giles, whose FM engine models the related Yamaha chips (OPM, OPQ, OPZ);
- the service manual schematic, for the analog output stage.

What is known and what is still a guess is written down in [docs/opu-model.md](docs/opu-model.md).

Status: early prototype. All 100 factory voices play, the tuning is exact, the user interface is the host's generic parameter view. The drum section is not part of this project.

## Building

Requirements: CMake 3.25+, a C++20 compiler, Git. JUCE and ymfm are fetched by CMake.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

On Linux JUCE needs the usual development packages (ALSA, FreeType, fontconfig, X11 headers). Windows: see [docs/BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md).

## License

AGPL-3.0. ymfm is BSD-3-Clause. PortaSound and PSS-480 are names of Yamaha Corporation; this project is not affiliated with Yamaha.
