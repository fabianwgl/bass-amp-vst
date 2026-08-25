cmake_minimum_required(VERSION 3.25)

project(BassAmpPrototype VERSION 0.1.0 LANGUAGES C CXX OBJC OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum supported macOS version")

option(BASSAMP_BUILD_UNIVERSAL "Build an Apple Silicon and Intel universal binary" ON)
if(APPLE AND BASSAMP_BUILD_UNIVERSAL)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures" FORCE)
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.13
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(BASSAMP_SOURCES
    Source/Dsp/BassAmpEngine.cpp
    Source/Dsp/BassAmpEngine.h
    Source/Parameters.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/Presets.h
)

juce_add_plugin(BassAmpPrototype
    COMPANY_NAME "Prototype Audio"
    BUNDLE_ID audio.prototype.bassamp
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE PrAu
    PLUGIN_CODE BsA1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Bass Amp Prototype"
    VST3_CATEGORIES Fx Distortion Dynamics
)

target_sources(BassAmpPrototype PRIVATE ${BASSAMP_SOURCES})
target_include_directories(BassAmpPrototype PRIVATE Source)
target_compile_definitions(BassAmpPrototype PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(BassAmpPrototype PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

if(APPLE)
    add_custom_target(BassAmpAdHocSign ALL
        COMMAND /usr/bin/codesign --force --deep --sign -
                "$<TARGET_BUNDLE_DIR:BassAmpPrototype_VST3>"
        DEPENDS BassAmpPrototype_VST3
        COMMENT "Applying final local signature after VST3 manifest generation"
        VERBATIM
    )
endif()

enable_testing()
juce_add_console_app(BassAmpTests PRODUCT_NAME "Bass Amp Tests")
target_sources(BassAmpTests PRIVATE
    Tests/TestMain.cpp
    Source/Dsp/BassAmpEngine.cpp
    Source/PluginEditor.cpp
    Source/PluginProcessor.cpp
)
target_include_directories(BassAmpTests PRIVATE Source)
target_compile_definitions(BassAmpTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(BassAmpTests PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

add_test(NAME BassAmpTests COMMAND BassAmpTests)
set_tests_properties(BassAmpTests PROPERTIES
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    TIMEOUT 180
)
