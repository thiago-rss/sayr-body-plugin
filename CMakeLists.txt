cmake_minimum_required(VERSION 3.22)

project(SayrBody VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "macOS architecture")
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS deployment version")

set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE" CACHE PATH "Path to local JUCE 8 directory")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE 8 not found at ${JUCE_DIR}. Clone JUCE 8 into third_party/JUCE or pass -DJUCE_DIR=/path/to/JUCE.")
endif()

add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)

juce_add_plugin(SayrBody
    COMPANY_NAME "Sayr Audio Labs"
    BUNDLE_ID "com.sayraudiolabs.sayrbody"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Sayr
    PLUGIN_CODE Sbdy
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Sayr Body"
)

juce_add_binary_data(SayrBodyUI
    NAMESPACE SayrBodyUI
    SOURCES
        ui/index.html
        ui/styles.css
        ui/sayr-body-canvas.js
        ui/app.js
)

target_sources(SayrBody
    PRIVATE
        dsp/SayrDreamDSPKernel.cpp
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
)

target_include_directories(SayrBody
    PRIVATE
        dsp
        src
)

target_compile_definitions(SayrBody
    PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(SayrBody
    PRIVATE
        SayrBodyUI
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
