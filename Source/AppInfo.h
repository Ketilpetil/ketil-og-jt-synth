#pragma once
#include <juce_core/juce_core.h>

// JUCE 8 leser `const char*`-literaler som Latin-1, ikke UTF-8. Derfor wrapper vi
// alle norske (æøå) strenger i CharPointer_UTF8 via denne makroen.
#define UTF8STR(s) juce::String (juce::CharPointer_UTF8 (s))

// Syntens fulle navn, brukt i plakaten og vindutittelen.
inline juce::String synthDisplayName()
{
    return UTF8STR ("Ketil og JT er de aller aller kuleste lærerne-synth");
}
