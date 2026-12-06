# Bygger VST3 + standalone på Windows (én kodebase, to mål).
#   powershell -ExecutionPolicy Bypass -File scripts\build-windows.ps1
$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot\.."
cmake -B build -G 'Visual Studio 17 2022' -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target KetilJTSynth_Standalone KetilJTSynth_VST3
Write-Host 'Ferdig. Artefakter: build\KetilJTSynth_artefacts\Release\'
