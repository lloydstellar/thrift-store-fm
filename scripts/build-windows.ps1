# Build the Thrift Store FM plugin on Windows.
# Requires: Visual Studio 2022 or newer with "Desktop development with C++",
# CMake 3.25+, Git. Run from the repository root in PowerShell:
#
#   .\scripts\build-windows.ps1            # build and run tests
#   .\scripts\build-windows.ps1 -Install   # also copy the VST3 to the user's VST3 folder
#   .\scripts\build-windows.ps1 -Package   # also make dist\Thrift-Store-FM-<version>-Windows.zip

param(
    [switch]$Install,
    [switch]$Package,
    [string]$Config = "Release"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root "build-windows"

cmake -S $root -B $build -A x64
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

cmake --build $build --config $Config --parallel
if ($LASTEXITCODE -ne 0) { throw "Build failed" }

ctest --test-dir $build -C $Config --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "Tests failed" }

$vst3 = Join-Path $build "ThriftStoreFM_artefacts\$Config\VST3\Thrift Store FM.vst3"
Write-Host "VST3: $vst3"

if ($Install) {
    $dest = Join-Path $env:LOCALAPPDATA "Programs\Common\VST3"
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    Copy-Item -Recurse -Force $vst3 $dest
    Write-Host "Installed to $dest"
}

if ($Package) {
    $cmake = Get-Content (Join-Path $root "CMakeLists.txt") -Raw
    if ($cmake -notmatch 'project\(ThriftStoreFM VERSION ([0-9.]+)') { throw "No version in CMakeLists.txt" }
    $version = $Matches[1]
    $dist = Join-Path $root "dist"
    $name = "Thrift Store FM $version"
    $dir = Join-Path $dist $name
    if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
    New-Item -ItemType Directory -Force -Path $dir | Out-Null

    Copy-Item -Recurse $vst3 $dir
    Copy-Item (Join-Path $build "ThriftStoreFM_artefacts\$Config\Standalone\Thrift Store FM.exe") $dir
    Copy-Item (Join-Path $root "docs\manual\Thrift Store FM Manual.pdf") $dir
    # text files with Windows line endings, so every editor shows them right
    $texts = @{ "packaging\INSTALL.txt" = "INSTALL.txt"; "packaging\THIRD-PARTY-NOTICES.txt" = "THIRD-PARTY-NOTICES.txt"; "LICENSE" = "LICENSE.txt" }
    foreach ($src in $texts.Keys) {
        $text = [IO.File]::ReadAllText((Join-Path $root $src)) -replace "`r?`n", "`r`n"
        [IO.File]::WriteAllText((Join-Path $dir $texts[$src]), $text, (New-Object Text.UTF8Encoding $false))
    }

    $zip = Join-Path $dist "Thrift-Store-FM-$version-Windows.zip"
    if (Test-Path $zip) { Remove-Item -Force $zip }
    # tar.exe (Windows 10 and later) writes zip files with "/" in the paths,
    # which macOS and Linux unpack correctly too
    Push-Location $dist
    tar.exe -a -c -f $zip $name
    $code = $LASTEXITCODE
    Pop-Location
    if ($code -ne 0) { throw "Zip failed" }
    Write-Host "Package: $zip"
}
