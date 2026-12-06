#!/bin/bash
# Bygger Linux-utgavene: .deb-pakke (VST3 + skrivebordsoppføring) og portabel tar.gz.
# Kjøres på Linux (Debian/Ubuntu):  ./packaging/linux/build-linux.sh
set -euo pipefail
cd "$(dirname "$0")/../.."

NAME="Ketil og JT er de aller aller kuleste lærerne-synth"
BIN="build/KetilJTSynth_artefacts/Release/Standalone/${NAME}"
VST3="build/KetilJTSynth_artefacts/Release/VST3/${NAME}.vst3"
DIST="dist/linux"
mkdir -p "$DIST"

echo "== Bygger Release (VST3 + Standalone) =="
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target KetilJTSynth_Standalone KetilJTSynth_VST3 -j "$(nproc)"

echo "== Lager .deb =="
STAGE="$(mktemp -d)/pkg"
mkdir -p "$STAGE/usr/local/lib/vst3" \
         "$STAGE/usr/bin" \
         "$STAGE/usr/share/applications" \
         "$STAGE/usr/share/icons/hicolor/256x256/apps" \
         "$STAGE/DEBIAN"
cp -R "$VST3" "$STAGE/usr/local/lib/vst3/"
cp "$BIN" "$STAGE/usr/bin/ketil-jt-synth"
chmod 755 "$STAGE/usr/bin/ketil-jt-synth"
cp packaging/linux/no.ketiljt.lerernesynth.desktop "$STAGE/usr/share/applications/"
cp docs/images/synth-ui.png "$STAGE/usr/share/icons/hicolor/256x256/apps/ketil-jt-synth.png"
cat > "$STAGE/DEBIAN/control" <<EOF
Package: ketil-jt-synth
Version: 1.0.0
Section: sound
Priority: optional
Architecture: amd64
Maintainer: Ketil og JT
Description: Ketil og JT er de aller aller kuleste lærerne-synth
 En pedagogisk polysynth (VST3 + standalone) på norsk for elever.
 Installerer VST3 i /usr/local/lib/vst3 og en skrivebordsoppføring for standalone.
EOF
dpkg-deb --build --root-owner-group "$STAGE" "$DIST/ketil-jt-synth_1.0.0_amd64.deb"

echo "== Lager portabel tar.gz (uten installatør) =="
PORT="$(mktemp -d)"
mkdir -p "$PORT/ketil-jt-synth-portabel"
cp "$BIN" "$PORT/ketil-jt-synth-portabel/ketil-jt-synth"
cp -R "$VST3" "$PORT/ketil-jt-synth-portabel/"
cat > "$PORT/ketil-jt-synth-portabel/START.sh" <<EOF
#!/bin/sh
cd "\$(dirname "\$0")"
./ketil-jt-synth
EOF
chmod +x "$PORT/ketil-jt-synth-portabel/START.sh"
tar -czf "$DIST/ketil-jt-synth-linux-portabel.tar.gz" -C "$PORT" ketil-jt-synth-portabel

echo "== Ferdig =="
ls -la "$DIST"
