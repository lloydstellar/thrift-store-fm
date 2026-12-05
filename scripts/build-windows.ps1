# Build the Thrift Store FM plugin on Windows.
# Requires: Visual Studio 2022 or newer with "Desktop development with C++",
# CMake 3.25+, Git. Run from the repository root in PowerShell:
#
#   .\scripts\build-windows.ps1            # build and run tests
#   .\scripts\build-windows.ps1 -Install   # also copy the VST3 to the user's VST3 folder

param(
    [switch]$Install,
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
