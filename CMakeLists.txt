cmake_minimum_required(VERSION 3.22)

project(KetilJTSynth VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ---------------------------------------------------------------------------
# JUCE: bruk lokal submodule (./JUCE) hvis den finnes, ellers hent pinned tag
# ---------------------------------------------------------------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.10
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# Én kodebase -> både VST3 og standalone (JUCE bygger begge fra samme target)
# ---------------------------------------------------------------------------
juce_add_plugin(KetilJTSynth
    COMPANY_NAME             "Ketil og JT"
    PLUGIN_MANUFACTURER_CODE KtJT
    PLUGIN_CODE              KtJ1
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Ketil og JT er de aller aller kuleste lærerne-synth"
    PLUGIN_NAME              "Ketil og JT er de aller aller kuleste lærerne-synth"
    BUNDLE_ID                "no.ketiljt.lerernesynth"
    PLUGIN_DESCRIPTION       "En pedagogisk polysynth for elever - VST3 og standalone"
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES          "Synth VST3_SUBCATEGORIES"
    VST3_SUBCATEGORIES       "Instrument"
    AU_MAIN_TYPE             "kAudioUnitType_MusicDevice"
    COPY_PLUGIN_AFTER_BUILD  FALSE
)

target_sources(KetilJTSynth PRIVATE
    Source/Params.h
    Source/Presets.h
    Source/Presets.cpp
    Source/SynthEngine.h
    Source/SynthEngine.cpp
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
    Source/ui/Widgets.h
    Source/ui/Widgets.cpp
    Source/ui/Displays.h
    Source/ui/Displays.cpp
    Source/ui/Sections.h
    Source/ui/Sections.cpp
)

target_compile_definitions(KetilJTSynth PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KetilJTSynth PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
    # Merk: LTO er bevisst slått av (juce_recommended_lto_flags fjernet) —
    # BSD-ar på macOS får "Operation timed out" på store LTO-bitcode-objekter.
)

# ---------------------------------------------------------------------------
# Valgfritt verktøy: lager et ekte skjermbilde av GUI-en (for README-bilder)
# Bygges kun med: cmake -DKETILJT_BUILD_SCREENSHOT_TOOL=ON ..
# ---------------------------------------------------------------------------
option(KETILJT_BUILD_SCREENSHOT_TOOL "Bygg skjermbilde-verktøy for GUI" OFF)
if(KETILJT_BUILD_SCREENSHOT_TOOL)
    juce_add_gui_app(KetilJTSynthScreenshot
        PRODUCT_NAME "SynthScreenshot"
        BUNDLE_ID "no.ketiljt.synthscreenshot")
    target_sources(KetilJTSynthScreenshot PRIVATE
        tools/screenshot-main.cpp
        Source/Presets.cpp
        Source/SynthEngine.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/ui/Widgets.cpp
        Source/ui/Displays.cpp
        Source/ui/Sections.cpp
    )
    target_compile_definitions(KetilJTSynthScreenshot PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="Ketil og JT er de aller aller kuleste lærerne-synth"
        JucePlugin_Build_Standalone=0
    )
    target_link_libraries(KetilJTSynthScreenshot PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )
endif()
