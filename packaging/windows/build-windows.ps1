# Bygger Windows-utgavene: én .msi-installer (WiX) og én portabel zip.
# Kjøres i PowerShell på Windows (kjør som administrator for WiX):
#   powershell -ExecutionPolicy Bypass -File packaging\windows\build-windows.ps1
$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot\..\.."

# NB: les navn fra de faktiske artefakt-filene (ikke norsk string-literal) -
# PowerShell 5.1 leser skript uten BOM som ANSI, og æ/ø/å i en literal blir mojibake.
$Dist   = 'dist\windows'
New-Item -ItemType Directory -Force -Path $Dist | Out-Null

Write-Host '== Bygger Release (VST3 + Standalone) =='
cmake -B build -G 'Visual Studio 17 2022' -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target KetilJTSynth_Standalone KetilJTSynth_VST3

$Standalone = Get-ChildItem "build\KetilJTSynth_artefacts\Release\Standalone\*.exe" | Select-Object -First 1
$Vst3       = Get-ChildItem "build\KetilJTSynth_artefacts\Release\VST3\*.vst3"    | Select-Object -First 1
if (-not $Standalone -or -not $Vst3) { Write-Host 'Fant ikke bygde artefakter!'; exit 1 }
$Name = $Standalone.BaseName   # faktisk navn (med æ/ø/å riktig) på .exe/.vst3

Write-Host '== Lager portabel zip (uten installatør) =='
$ZipStage = Join-Path $env:TEMP 'ketiljt-zip'
Remove-Item -Recurse -Force $ZipStage -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path "$ZipStage\KetilJT-synth (portabel)" | Out-Null
Copy-Item $Standalone "$ZipStage\KetilJT-synth (portabel)\$Name.exe"
Copy-Item -Recurse $Vst3 "$ZipStage\KetilJT-synth (portabel)\$Name.vst3"
Compress-Archive -Path "$ZipStage\*" -DestinationPath "$Dist\Ketil-og-JT-synth-windows-portabel.zip" -Force

Write-Host '== Lager .msi med WiX (installerer VST3 + standalone automatisk) =='
# Installerer WiX Toolset hvis mangler:  last ned WiX v3 fra https://wixtoolset.org/releases
$wix = Get-Command candle.exe -ErrorAction SilentlyContinue
if (-not $wix) {
    Write-Host 'WiX (candle/light) ikke funnet. Installer WiX Toolset v3 (https://wixtoolset.org/releases) og kjør skriptet på nytt.'
    exit 1
}
$env:VST3PATH   = (Resolve-Path $Vst3).Path
$env:EXEPATH    = (Resolve-Path $Standalone).Path
$env:EXENAME    = "$Name.exe"
$env:BUNDLENAME = $Name   # plUGIN-navn uten filendelse (VST3-bunten heter <navn>.vst3)
candle.exe packaging\windows\installer.wxs -out build\installer.wixobj
if ($LASTEXITCODE -ne 0) { Write-Host "candle feilet ($LASTEXITCODE)"; exit $LASTEXITCODE }
light.exe build\installer.wixobj -out "$Dist\Ketil-og-JT-synth-windows.msi"
if ($LASTEXITCODE -ne 0) { Write-Host "light feilet ($LASTEXITCODE)"; exit $LASTEXITCODE }
Remove-Item "$Dist\*.wixpdb" -ErrorAction SilentlyContinue   # debug-symboler skal ikke med i releasen

Write-Host '== Ferdig =='
Get-ChildItem $Dist
