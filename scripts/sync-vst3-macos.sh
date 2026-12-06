#!/bin/bash
# Kopierer ferskeste VST3-build til brukerens VST3-mappe, slik at DAW-er
# (f.eks. Bitwig) på denne Macen alltid ser siste versjon.
# Kjøres automatisk av scripts/build-macos.sh og packaging/macos/make-macos-dist.sh.
#   ./scripts/sync-vst3-macos.sh        # kopier fra build/ hvis den finnes
#   ./scripts/sync-vst3-macos.sh --build  # bygg først, så kopier
set -euo pipefail
cd "$(dirname "$0")/.."

NAME="Ketil og JT er de aller aller kuleste lærerne-synth"
VST3="build/KetilJTSynth_artefacts/Release/VST3/${NAME}.vst3"
DEST="$HOME/Library/Audio/Plug-Ins/VST3"

if [ "${1:-}" = "--build" ]; then
    cmake --build build --target KetilJTSynth_VST3 -j "$(sysctl -n hw.ncpu)"
fi

if [ ! -d "$VST3" ]; then
    echo "Fant ikke $VST3 — kjør ./scripts/build-macos.sh først (eller bruk --build)." >&2
    exit 1
fi

mkdir -p "$DEST"
# fjern gammel versjon (håndterer også navneendring) og kopier den nye
rm -rf "$DEST/${NAME}.vst3"
cp -R "$VST3" "$DEST/"
# sørg for at signaturen følger med og er gyldig
xattr -d com.apple.FinderInfo "$DEST/${NAME}.vst3" 2>/dev/null || true
codesign --force --deep --sign - "$DEST/${NAME}.vst3" 2>/dev/null || true

echo "Installed i $DEST/ :"
ls -la "$DEST" | grep -i vst3 || true
