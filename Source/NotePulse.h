#pragma once
#include <atomic>

// Trådsikker puls fra lydmotoren til GUI-en: når ble siste tangent trykket/sluppet.
// ADSR-displayet bruker dette for å animere envelopen etter faktisk MIDI-input.
struct NotePulse
{
    std::atomic<double> lastNoteOnMs  { 0.0 };  // juce::Time::getMillisecondCounterHiRes()
    std::atomic<double> lastNoteOffMs { 0.0 };
    std::atomic<int>    heldNotes     { 0 };    // >0 mens minst én tangent holdes inne
};
