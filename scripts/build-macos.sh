#!/bin/bash
# Bygger VST3 + standalone på macOS (én kodebase, to mål).
#   ./scripts/build-macos.sh
# Ferdige binærer havner i build/KetilJTSynth_artefacts/Release/{VST3,Standalone}
set -euo pipefail
cd "$(dirname "$0")/.."
# retry én gang hvis juceaide-testen er flaky
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 || cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --target KetilJTSynth_Standalone KetilJTSynth_VST3 -j "$(sysctl -n hw.ncpu)"
echo "Ferdig. Artefakter: build/KetilJTSynth_artefacts/Release/"

# Oppdaterer samtidig VST3-kopien i brukerens plugin-mappe (slik at Bitwig/DAW ser siste versjon)
./scripts/sync-vst3-macos.sh
