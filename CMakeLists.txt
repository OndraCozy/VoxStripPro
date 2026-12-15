cmake_minimum_required(VERSION 3.22)

project(VoxStripPro VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

# Use a local JUCE checkout if provided (-DJUCE_DIR=...), otherwise download it.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

if(NOT DEFINED PLUGIN_FORMATS)
    if(APPLE)
        set(PLUGIN_FORMATS VST3 AU)
    else()
        set(PLUGIN_FORMATS VST3)
    endif()
endif()

juce_add_plugin(VoxStripPro
    COMPANY_NAME "HomeStudio"
    COMPANY_WEBSITE ""
    BUNDLE_ID "com.homestudio.voxstrippro"
    PLUGIN_MANUFACTURER_CODE Hmst
    PLUGIN_CODE VxSp
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Vox Strip Pro"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Dynamics EQ
    AU_MAIN_TYPE kAudioUnitType_Effect
)

target_sources(VoxStripPro PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Params.cpp
)

target_include_directories(VoxStripPro PRIVATE Source)

target_compile_definitions(VoxStripPro PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(VoxStripPro
    PRIVATE
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
