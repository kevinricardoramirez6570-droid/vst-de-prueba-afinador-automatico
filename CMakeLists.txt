cmake_minimum_required(VERSION 3.22)

project(CafeTune VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Solo Windows x64 VST3 - Sin bloatware extra
if(NOT WIN32)
    message(WARNING "CafeTune esta optimizado y configurado exclusivamente para Windows x64 VST3.")
endif()

include(FetchContent)

# Fijamos JUCE 8.0.4 para compilaciones 100% reproducibles sin errores sorpresa
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(CafeTune
    COMPANY_NAME                "CafeAudio"
    COMPANY_WEBSITE             "https://github.com/tu-usuario/CafeTune-VST3"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    CfTn
    PLUGIN_CODE                 Cf01
    FORMATS                     VST3
    PRODUCT_NAME                "CafeTune"
    BUNDLE_ID                   "com.cafeaudio.cafetune"
    VST3_CATEGORIES             "Fx" "Pitch Shift"
)

target_sources(CafeTune
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/WarmBrownLookAndFeel.h
        Source/PitchDSP.h
)

# Desactivar modulos pesados innecesarios -> VST3 mas liviano, menor RAM y CPU
target_compile_definitions(CafeTune
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_WIN_WEBVIEW2=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        _USE_MATH_DEFINES
)

if(MSVC)
    target_compile_options(CafeTune PRIVATE
        $<$<CONFIG:Release>:/O2 /Oi /Ot /Gy>
        /MP
    )
    target_link_options(CafeTune PRIVATE
        $<$<CONFIG:Release>:/OPT:REF /OPT:ICF>
    )
endif()

target_link_libraries(CafeTune
    PRIVATE
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
