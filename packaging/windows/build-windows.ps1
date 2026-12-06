# Bygger Windows-utgavene: én .msi-installer (WiX) og én portabel zip.
# Kjøres i PowerShell på Windows (kjør som administrator for WiX):
#   powershell -ExecutionPolicy Bypass -File packaging\windows\build-windows.ps1
$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot\..\.."

$Name   = 'Ketil og JT er de aller aller kuleste lærerne-synth'
$Dist   = 'dist\windows'
New-Item -ItemType Directory -Force -Path $Dist | Out-Null

Write-Host '== Bygger Release (VST3 + Standalone) =='
cmake -B build -G 'Visual Studio 17 2022' -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target KetilJTSynth_Standalone KetilJTSynth_VST3

$Standalone = "build\KetilJTSynth_artefacts\Release\Standalone\$Name.exe"
$Vst3       = "build\KetilJTSynth_artefacts\Release\VST3\$Name.vst3"

Write-Host '== Lager portabel zip (uten installatør) =='
$ZipStage = Join-Path $env:TEMP 'ketiljt-zip'
Remove-Item -Recurse -Force $ZipStage -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path "$ZipStage\$Name (portabel)" | Out-Null
Copy-Item $Standalone "$ZipStage\$Name (portabel)\$Name.exe"
Copy-Item -Recurse $Vst3 "$ZipStage\$Name (portabel)\$Name.vst3"
Compress-Archive -Path "$ZipStage\*" -DestinationPath "$Dist\Ketil-og-JT-synth-windows-portabel.zip" -Force

Write-Host '== Lager .msi med WiX (installerer VST3 + standalone automatisk) =='
# Installerer WiX Toolset hvis mangler:  winget install WiXToolset.WiX  (eller last ned fra wixtoolset.org)
$wix = Get-Command candle.exe -ErrorAction SilentlyContinue
if (-not $wix) {
    Write-Host 'WiX (candle/light) ikke funnet. Installer WiX Toolset v3 (https://wixtoolset.org/releases) og kjør skriptet på nytt.'
    exit 1
}
$env:VST3PATH   = (Resolve-Path $Vst3).Path
$env:EXEPATH    = (Resolve-Path $Standalone).Path
$env:EXENAME    = "$Name.exe"
candle.exe packaging\windows\installer.wxs -out build\installer.wixobj
light.exe build\installer.wixobj -out "$Dist\Ketil-og-JT-synth-windows.msi"

Write-Host '== Ferdig =='
Get-ChildItem $Dist
