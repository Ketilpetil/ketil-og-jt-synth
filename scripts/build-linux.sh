#!/bin/bash
# Bygger VST3 + standalone på Linux (én kodebase, to mål).
#   ./scripts/build-linux.sh
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target KetilJTSynth_Standalone KetilJTSynth_VST3 -j "$(nproc)"
echo "Ferdig. Artefakter: build/KetilJTSynth_artefacts/Release/"
