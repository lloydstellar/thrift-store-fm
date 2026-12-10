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
$env:LLOYDSTELLAR_NO_UPDATE_CHECK = "1"   # geen update-check vanuit tests
pluginval.exe --strictness-level 10 "build-windows\ThriftStoreFM_artefacts\Release\VST3\Thrift Store FM.vst3"
```

Daarna de VST3 in een DAW laden en een paar presets spelen.

## Releasepakket

```powershell
.\scripts\build-windows.ps1 -Package
```

Dat maakt `dist\Thrift-Store-FM-<versie>-Windows.zip` met daarin de map `Thrift Store FM <versie>`: `Thrift Store FM.vst3`, `Thrift Store FM.exe` (standalone), `INSTALL.txt`, `LICENSE.txt`, `THIRD-PARTY-NOTICES.txt` en de handleiding als PDF. De versie komt uit `CMakeLists.txt`. De C++-runtime zit in de plugin zelf (statisch gelinkt), dus gebruikers hebben geen Visual C++ Redistributable nodig.

Controleer voor je de zip aan Erik geeft:
- pluginval op niveau 10 op de VST3 in `dist\`
- de standalone één keer starten en een paar noten spelen
- de zip uitpakken met Verkenner ("Alles uitpakken") en kijken of de map compleet is

## Git-identiteit en de herschreven geschiedenis

Commits in deze repo hebben als auteur `Lloyd Stellar <342993767+lloydstellar@users.noreply.github.com>`, niet Eriks eigen naam. Stel dat lokaal zo in:

```powershell
git config user.name "Lloyd Stellar"
git config user.email "342993767+lloydstellar@users.noreply.github.com"
```

Bij versie 1.0.0 (december 2026) is de geschiedenis herschreven naar die auteur. Een clone van daarvoor past niet meer op `origin/main`. Zet hem één keer gelijk (dit gooit lokale wijzigingen weg, dus alleen als er niets openstaat):

```powershell
git fetch origin
git reset --hard origin/main
```
