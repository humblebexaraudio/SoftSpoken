cmake_minimum_required(VERSION 3.22)

# Platform defaults (must be set before project())
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum iOS version")   # lowest JUCE 8 / current Xcode allow
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "iOS architectures")
else()
    # Runs on older Macs: macOS 10.13 High Sierra is the oldest version current Xcode can build for.
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
    if(APPLE OR CMAKE_HOST_APPLE)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures (universal)")
    endif()
endif()

project(SoftSpoken VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOFTSPOKEN_IOS OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(SOFTSPOKEN_IOS ON)
    set(CMAKE_XCODE_GENERATE_SCHEME ON)   # so xcodebuild can archive the app
endif()

option(SOFTSPOKEN_TESTS_ONLY "Build only the DSP tests (no JUCE download)" OFF)

#------------------------------------------------------------------------------
# DSP tests (plain C++, no JUCE)
if(NOT SOFTSPOKEN_IOS)
    add_executable(softspoken_tests tests/core_test.cpp)
    target_include_directories(softspoken_tests PRIVATE Source)
    if(MSVC)
        target_compile_options(softspoken_tests PRIVATE /W3 /O2)
    else()
        target_compile_options(softspoken_tests PRIVATE -Wall -Wextra -O2)
    endif()
endif()

if(SOFTSPOKEN_TESTS_ONLY)
    return()
endif()

#------------------------------------------------------------------------------
# JUCE 8 (downloaded on first configure)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# Formats per platform:
#   macOS   AU (Logic, GarageBand), VST3, Standalone
#   iOS     AUv3 (Logic Pro for iPad, GarageBand, AUM, Cubasis…) inside a Standalone app
#   Windows VST3, Standalone
if(SOFTSPOKEN_IOS)
    set(SOFTSPOKEN_DEFAULT_FORMATS "AUv3;Standalone")
elseif(APPLE)
    set(SOFTSPOKEN_DEFAULT_FORMATS "AU;VST3;Standalone")
else()
    set(SOFTSPOKEN_DEFAULT_FORMATS "VST3;Standalone")
endif()
set(SOFTSPOKEN_FORMATS "${SOFTSPOKEN_DEFAULT_FORMATS}" CACHE STRING "Plug-in formats to build")

set(SOFTSPOKEN_COPY_AFTER_BUILD FALSE)
if(APPLE AND NOT SOFTSPOKEN_IOS)
    set(SOFTSPOKEN_COPY_AFTER_BUILD TRUE)
endif()

juce_add_plugin(SoftSpoken
    COMPANY_NAME "Humble Bexar Audio"
    BUNDLE_ID "com.humblebexar.softspoken"
    PLUGIN_MANUFACTURER_CODE Hmbx
    PLUGIN_CODE Sfsp
    FORMATS ${SOFTSPOKEN_FORMATS}
    PRODUCT_NAME "SoftSpoken"
    DESCRIPTION "Vocal de-esser and de-plosive with Learn"
    VERSION ${PROJECT_VERSION}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Dynamics
    # iOS app settings (ignored elsewhere)
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "SoftSpoken processes the microphone input when used as a standalone app."
    BACKGROUND_AUDIO_ENABLED TRUE
    REQUIRES_FULL_SCREEN FALSE
    IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    COPY_PLUGIN_AFTER_BUILD ${SOFTSPOKEN_COPY_AFTER_BUILD})

target_sources(SoftSpoken PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(SoftSpoken PRIVATE Source)

target_compile_definitions(SoftSpoken PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# Humble Bexar bear head logo for the faceplate label (Source/BexarLogo.h)
juce_add_binary_data(SoftSpokenBexarLogoData HEADER_NAME BexarLogoData.h NAMESPACE BexarLogoData SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head.png
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head-cream.png)
set_target_properties(SoftSpokenBexarLogoData PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(SoftSpoken PRIVATE SoftSpokenBexarLogoData)

target_link_libraries(SoftSpoken
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
