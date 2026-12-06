#!/bin/bash
# Bygger og pakker macOS-utgavene: én .pkg-installer og én portabel zip.
# Kjøres på en Mac:  ./packaging/macos/make-macos-dist.sh
set -euo pipefail
cd "$(dirname "$0")/../.."

NAME="Ketil og JT er de aller aller kuleste lærerne-synth"
APP="build/KetilJTSynth_artefacts/Release/Standalone/${NAME}.app"
VST3="build/KetilJTSynth_artefacts/Release/VST3/${NAME}.vst3"
DIST="dist/macos"
mkdir -p "$DIST"

echo "== Bygger Release (VST3 + Standalone) =="
# retry én gang hvis juceaide-testen er flaky
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 || cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --target KetilJTSynth_Standalone KetilJTSynth_VST3 -j "$(sysctl -n hw.ncpu)"

# Oppdaterer samtidig VST3-kopien i brukerens plugin-mappe (Bitwig/DAW ser siste versjon med én gang)
./scripts/sync-vst3-macos.sh

echo "== Ad-hoc-signering (slik at Gatekeeper ikke klager) =="
# codesign nekter pakker med FinderInfo/resource-fork, så vi fjerner slikt først
xattr -d com.apple.FinderInfo "$APP" 2>/dev/null || true
xattr -d com.apple.FinderInfo "$VST3" 2>/dev/null || true
codesign --force --deep --sign - "$APP"
codesign --force --deep --sign - "$VST3"

echo "== Lager .pkg (installerer VST3 og standalone automatisk) =="
STAGE="$(mktemp -d)/root"
mkdir -p "$STAGE/Library/Audio/Plug-Ins/VST3" "$STAGE/Applications"
cp -R "$VST3" "$STAGE/Library/Audio/Plug-Ins/VST3/"
cp -R "$APP"  "$STAGE/Applications/"
pkgbuild --root "$STAGE" \
         --identifier "no.ketiljt.lerernesynth" \
         --version "1.0.0" \
         --install-location "/" \
         "$DIST/Ketil-og-JT-synth-macos.pkg"

echo "== Lager portabel zip (uten installatør) =="
ZIPSTAGE="$(mktemp -d)"
mkdir -p "$ZIPSTAGE/Ketil og JT er de aller aller kuleste lærerne-synth (portabel)"
cp -R "$APP" "$ZIPSTAGE/Ketil og JT er de aller aller kuleste lærerne-synth (portabel)/"
cp -R "$VST3" "$ZIPSTAGE/Ketil og JT er de aller aller kuleste lærerne-synth (portabel)/"
(cd "$ZIPSTAGE" && zip -qr "$OLDPWD/$DIST/Ketil-og-JT-synth-macos-portabel.zip" .)

echo "== Ferdig =="
ls -la "$DIST"
