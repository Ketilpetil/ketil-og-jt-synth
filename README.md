# Ketil og JT er de aller aller kuleste lærerne-synth

En pedagogisk polysynth på norsk, laget for elever som skal lære grunnleggende
synthesizer-begreper — slik at kunnskapen kan overføres til hvilken som helst annen synth.
Synthen leveres både som **VST3-plugin** og som **frittstående program** (standalone),
bygget fra én og samme kodebase med det åpne rammeverket [JUCE](https://juce.com) (GPLv3).

## ⬇️ Last ned ferdig installasjonsfil

👉 **[Gå til Releases og last ned nyeste versjon](https://github.com/Ketilpetil/ketil-og-jt-synth/releases/latest)**

Velg riktig fil for maskinen din — installasjonen setter VST3-en på riktig sted automatisk:

| Maskin | Last ned | Hva skjer ved dobbeltklikk |
|---|---|---|
| **macOS** | `Ketil-og-JT-synth-macos.pkg` | VST3 havner i `/Library/Audio/Plug-Ins/VST3` og programmet i Programmer — DAW-en finner den med én gang |
| **Windows** | `Ketil-og-JT-synth-windows.msi` | VST3 havner i `C:\Program Files\Common Files\VST3` og snarvei i Start-menyen — ingen mapper å velge |
| **Linux** | `ketil-jt-synth_1.0.0_amd64.deb` | `sudo dpkg -i ketil-jt-synth_1.0.0_amd64.deb` → VST3 i `/usr/local/lib/vst3` + menyoppføring |
| Skolemaskin uten admin | `...-portabel.zip` (macOS/Windows) eller `...-portabel.tar.gz` (Linux) | Pakk ut og kjør — ingen installasjon |

![Synthens panel](docs/images/synth-ui.png)

## Kom i gang (installasjon på under to minutter)

### macOS
1. Last ned `Ketil-og-JT-synth-macos.pkg` og dobbeltklikk filen.
2. Trykk «Installer» i vinduet som åpnes (helt vanlig installasjon, ingen ekstra innstillinger).
3. Åpne synthen fra Programmer-mappen, eller finn den som VST3 i din DAW.

![macOS-installasjon](docs/images/install-macos.png)

### Windows
1. Last ned `Ketil-og-JT-synth-windows.msi` og dobbeltklikk filen.
2. Følg veiviseren (du trenger ikke velge noen mapper).
3. Åpne synthen fra Start-menyen, eller bruk den som VST3 i din DAW.

![Windows-installasjon](docs/images/install-windows.png)

### Linux
1. Last ned `ketil-jt-synth_1.0.0_amd64.deb`.
2. Åpne en terminal i samme mappe og skriv: `sudo dpkg -i ketil-jt-synth_1.0.0_amd64.deb`
3. Åpne synthen fra programmenyen (Lyd/Musikk), eller bruk VST3-en i din DAW.

![Linux-installasjon](docs/images/install-linux.png)

### Teste i Bitwig (eller annen DAW) på denne Macen
VST3-en installeres automatisk i `~/Library/Audio/Plug-Ins/VST3/` hver gang du bygger
(`./scripts/build-macos.sh` kjører `scripts/sync-vst3-macos.sh` etter bygget).
I Bitwig: åpne **Settings → Plug-ins → Add plug-in folder** (hvis nødvendig) og klikk
**Rescan**, eller slå av/på «Scan at startup». Synthen dukker opp som
«Ketil og JT er de aller aller kuleste lærerne-synth». Hver nye endring du bygger
overskriver den gamle VST3-en i samme mappe — samme sted hver gang.

### Portabel utgave (skolemaskiner uten administratorrettigheter)
Last ned zip-filen for din plattform (`...-portabel.zip` / `...-portabel.tar.gz`),
pakk den ut og kjør standalone-programmet direkte — ingen installasjon nødvendig.

## Bruke synthen
- Koble til et **MIDI-keyboard** (standalone-versjonen lytter automatisk på alle MIDI-innganger).
- Panelet er utformet som en klassisk **JUNO-60**: mørk blå metallflate, hvite
  rammer og seksjonstitler, rektangulære knapper og runde dreieknotter — i samme
  rekkefølge: **Oscillator → LFO → Filter (VCF) → Forsterker (VCA+ADSR) → Effekt → Master**.
  Elevene kjenner igjen oppsettet fra JUNO-60 på skolen.
- Hver seksjon har en kort forklaring og en «Prøv …»-oppfordring.
- Hver seksjon har et **levende display**: bølgeformen ruller i VCO, filterkurven
  (med cutoff-markør) i Filter, ADSR-envelopen med løpende prikk i Forsterker,
  LFO-bølgen i LFO, ekko-visualisering i Effekt og en VU-måler i Master.
  Når du setter LFO-mål, beveger målet seg visuelt: mål = **pitch** → bølgeformen
  vrir seg (vibrato), mål = **filter** → filterkurven svinger, mål = **volum** →
  ADSR-grafen pulserer (tremolo). LFO har egen **av/på-bryter**.
  I VCO-seksjonen styrer du displayet med egne knotter: **Bredde** (antall bølger
  som vises) og **Fart** (hvor fort bølgeformen ruller).
- **Pek på hva som helst** (knapper, knotter, displayer) — rett under plakaten øverst står
  det en stor, tydelig forklaring på hva akkurat den kontrollen gjør.
- Klikk **Oppgaver** for sju små øvelser med lydmål (pad, tykk bass, fiolin …).
- Velg et **preset** øverst til høyre, for eksempel «Første tone» eller «Tykk bass».

## Bygge fra kildekode (VST3 + standalone fra samme kodebase)
Prosjektet bruker CMake og JUCE (ligger som submodule i `JUCE/`, eller hentes automatisk
av CMake hvis du ikke har den: `git clone --recursive`, eller la CMake hente JUCE 8.0.10 selv).

```bash
# macOS
./scripts/build-macos.sh
# Linux
./scripts/build-linux.sh
# Windows (PowerShell)
powershell -ExecutionPolicy Bypass -File scripts\build-windows.ps1
```

Én `juce_add_plugin(... FORMATS VST3 Standalone)` i `CMakeLists.txt` bygger **begge** formater
fra de samme kildefilene. Ferdige binærer havner i `build/KetilJTSynth_artefacts/Release/`.

### Lage installasjonspakkene
```bash
./packaging/macos/make-macos-dist.sh     # -> dist/macos/*.pkg + portabel zip
./packaging/linux/build-linux.sh          # -> dist/linux/*.deb + portabel tar.gz
powershell -File packaging\windows\build-windows.ps1   # -> dist/windows/*.msi + portabel zip
```

## Tekniske detaljer
- **Polifoni:** 12 stemmer med skånsom stemmestjeling (slappeste stemme i release stjeles først).
- **Oscillator:** sinus / triangel / sag / firkant + sub-oscillator én oktav ned med eget nivå.
- **Filter:** 24 dB lowpass med cutoff, resonans og egen filter-ADSR (mengdeknapp).
- **Forsterker:** ADSR (Attack, Decay, Sustain, Release).
- **LFO:** sinus/trekant/firkant med hastighet, mengde og mål (pitch / filter / volum).
- **Effekter:** chorus og delay (mengde, tid, feedback). **Master:** volum + glide (portamento).
- **Alle kontroller er automatiserbare VST3-parametre** med et pent init-preset.
- **Klikkfritt:** alle kontinuerlige parametre glides med ~25 ms smoothing; enveloper er klikkfrie.
- Standalone tar imot MIDI fra eksterne kontrollere automatisk (pitch bend ±2 semitoner støttes).

## Prosjektstruktur
```
CMakeLists.txt            bygg (VST3 + Standalone fra én kodebase)
Source/                   kjerne: SynthEngine (DSP), PluginProcessor, Params, Presets, GUI
packaging/macos|windows|linux/   installasjonspakker (.pkg / .msi / .deb) + portabel zip
scripts/                  enkle byggeskript per plattform
docs/images/              skjermbilder brukt i denne README-en
JUCE/                     rammeverk (git submodule, JUCE 8.0.10, GPLv3)
```

Lisens: koden følger JUCE-lisensen (GPLv3) siden JUCE brukes.
