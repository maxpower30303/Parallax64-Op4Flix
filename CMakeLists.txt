cmake_minimum_required(VERSION 3.24)

project(Parallax64Op4Flix VERSION 0.3.98 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- external dependencies (override on the command line, see README.md) ----
#   -DP64_JUCE_DIR=/path/to/JUCE        JUCE checkout (required)
#   -DP64_ASIO_SDK_DIR=/path/to/ASIOSDK Steinberg ASIO SDK (optional, Windows standalone only)
set(P64_JUCE_DIR "D:/AUDIO/JUCE" CACHE PATH "Path to the JUCE source tree")
set(P64_ASIO_SDK_DIR "C:/ASIO/ASIOSDK" CACHE PATH "Path to the Steinberg ASIO SDK (optional)")

if (NOT EXISTS "${P64_JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at '${P64_JUCE_DIR}'. Pass -DP64_JUCE_DIR=<path to JUCE>.")
endif()

set(P64_USE_ASIO OFF)
if (WIN32 AND EXISTS "${P64_ASIO_SDK_DIR}/common")
    set(P64_USE_ASIO ON)
    set(ASIO_SDK_DIR "${P64_ASIO_SDK_DIR}")
    set(JUCE_ASIO_SDK_PATH "${ASIO_SDK_DIR}")
    message(STATUS "ASIO SDK found: ${ASIO_SDK_DIR}")
else()
    message(STATUS "ASIO SDK not found - building without ASIO")
endif()

# ---- brand fonts (Regular required, Bold optional but recommended) ----
set(P64_SOURCES Resources/fonts/IBMPlexMono-Regular.ttf)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Resources/fonts/IBMPlexMono-Bold.ttf")
    list(APPEND P64_SOURCES Resources/fonts/IBMPlexMono-Bold.ttf)
    set(P64_HAS_BOLD ON)
endif()

# ---- header logo (replaces the text title when present) ----
set(P64_LOGO "${CMAKE_CURRENT_SOURCE_DIR}/Source/P64Op4Flix.png")
if (EXISTS "${P64_LOGO}")
    list(APPEND P64_SOURCES "${P64_LOGO}")
    set(P64_HAS_LOGO ON)
    message(STATUS "Header logo found: ${P64_LOGO}")
else()
    message(STATUS "Header logo not found (${P64_LOGO}) - text title fallback active")
endif()

# ---- app icon (juceaide converts a square transparent PNG to the ICO) ----
set(APP_ICON_PNG "${CMAKE_CURRENT_SOURCE_DIR}/Source/appicon.png")

set(P64_ICON_ARGS "")
if (EXISTS "${APP_ICON_PNG}")
    message(STATUS "App icon PNG found: ${APP_ICON_PNG}")
    set(P64_ICON_ARGS ICON_BIG "${APP_ICON_PNG}" ICON_SMALL "${APP_ICON_PNG}")
else()
    message(STATUS "App icon PNG not found - build continues without icon")
endif()

add_subdirectory("${P64_JUCE_DIR}" JUCE)

juce_add_binary_data(P64Data SOURCES ${P64_SOURCES})

juce_add_plugin(Parallax64Op4Flix
    COMPANY_NAME "Parallax64"
    PLUGIN_MANUFACTURER_CODE Pxr6
    PLUGIN_CODE Op4F
    FORMATS Standalone VST3
    PRODUCT_NAME "Parallax64-Op4Flix"
    COPY_PLUGIN_AFTER_BUILD FALSE
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    VST3_CATEGORIES Instrument Synth
    ${P64_ICON_ARGS})

juce_generate_juce_header(Parallax64Op4Flix)

target_sources(Parallax64Op4Flix PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DSP/FMVoice.cpp
    Source/DSP/FMSynthEngine.cpp
    Source/DSP/Effects/EffectChain.cpp
    Source/GUI/Parallax64LookAndFeel.cpp
    Source/GUI/CoreOrb.cpp
    Source/GUI/ModMatrixComponent.cpp
    Source/GUI/OperatorPanel.cpp
    Source/GUI/EffectRack.cpp
    Source/GUI/ModPanel.cpp
    Source/GUI/EnvPanel.cpp
    Source/GUI/ArpPanel.cpp
    Source/GUI/TubesPanel.cpp)

target_compile_definitions(Parallax64Op4Flix PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

if (P64_HAS_BOLD)
    target_compile_definitions(Parallax64Op4Flix PUBLIC P64_HAS_BOLD_FONT=1)
endif()

if (P64_HAS_LOGO)
    target_compile_definitions(Parallax64Op4Flix PUBLIC P64_HAS_LOGO=1)
endif()

target_link_libraries(Parallax64Op4Flix
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        P64Data
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

if (P64_USE_ASIO)
    target_include_directories(Parallax64Op4Flix PUBLIC "${ASIO_SDK_DIR}/common")
    target_compile_definitions(Parallax64Op4Flix PUBLIC JUCE_ASIO=1)
endif()

# ---- headless regression test (not part of the default build) ----
#   cmake --build build --config Release --target P64Test
juce_add_console_app(P64Test PRODUCT_NAME "P64Test")
juce_generate_juce_header(P64Test)
target_sources(P64Test PRIVATE Tests/P64Test.cpp)
target_include_directories(P64Test PRIVATE Source)
target_compile_definitions(P64Test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_WINRT_MIDI=0)
target_link_libraries(P64Test
    PRIVATE
        Parallax64Op4Flix
        P64Data
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags)
set_target_properties(P64Test PROPERTIES EXCLUDE_FROM_ALL TRUE)
