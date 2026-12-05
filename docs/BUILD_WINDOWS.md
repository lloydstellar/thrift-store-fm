# Bouwen op Windows

Windows-builds gebeuren op Eriks eigen pc, niet via GitHub Actions.

## Eenmalig

- Visual Studio 2022 of nieuwer met de workload "Desktop development with C++"
- CMake 3.25 of nieuwer (zit ook in Visual Studio)
- Git

## Bouwen

In PowerShell, vanuit de root van de repo:

```powershell
.\scripts\build-windows.ps1            # bouwen en tests draaien
.\scripts\build-windows.ps1 -Install   # en de VST3 installeren in %LOCALAPPDATA%\Programs\Common\VST3
```

De eerste keer haalt CMake JUCE 9.0.6 en ymfm op; dat duurt een paar minuten.

Resultaat:
- `build-windows\ThriftStoreFM_artefacts\Release\VST3\Thrift Store FM.vst3`
- `build-windows\ThriftStoreFM_artefacts\Release\Standalone\Thrift Store FM.exe`

## Controleren

Als pluginval geïnstalleerd is:

```powershell
pluginval.exe --strictness-level 10 "build-windows\ThriftStoreFM_artefacts\Release\VST3\Thrift Store FM.vst3"
```

Daarna de VST3 in een DAW laden en een paar presets spelen.
