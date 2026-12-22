# HEXER - the plugin (VST3; AU on the Mac, LV2 on Linux) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DHX_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project(),
# and MSVC is not known yet there, so check WIN32. Otherwise hosts with an older runtime DLL fail to scan it.
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# the version: the one in VERSION (the release's, the downloads', the one the DAW shows)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" HX_VERSION)
string(STRIP "${HX_VERSION}" HX_VERSION)
project(HEXER VERSION ${HX_VERSION} LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)   # (the firmware's empty parameter lists mean something else in C23)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(HX_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(HX_JUCE_DIR)
    add_subdirectory(${HX_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

# HX_LOCAL_TEST: the VST3 alone, without ALSA, JACK or the X extensions (a build machine without them)
set(HX_FORMATS VST3 Standalone)
if(HX_LOCAL_TEST)
    set(HX_FORMATS VST3)
endif()
if(APPLE)
    list(APPEND HX_FORMATS AU)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT HX_LOCAL_TEST)
    list(APPEND HX_FORMATS LV2)
endif()

juce_add_plugin(Hexer
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
    PRODUCT_NAME "HEXER"
    PLUGIN_NAME "HEXER"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.hexer"
    LV2URI "https://github.com/swtdr34mz-afk/HEXER"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE HeXr
    FORMATS ${HX_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    # the standalone's Audio/MIDI settings have a "Bluetooth MIDI" button; without this text macOS kills the app
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "HEXER uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")

juce_add_binary_data(HexerData SOURCES fonts/FiraSans-SemiBold.ttf fonts/FiraSans-Bold.ttf res/swtdr34mz-tag.png)

# the drum engine (lxr/, GPL-3.0): the firmware's C files, one state per instance (lxr/host)
file(GLOB LXR_SOURCES lxr/src/*.c lxr/host/*.c)
set(LXR_INCLUDES lxr/host lxr/inc lxr/inc/Soundengine lxr/inc/Soundengine/DSPAudio lxr/inc/Soundengine/DSPAudio/FX lxr/inc/Soundengine/MIDI lxr/inc/Soundengine/Sequencer)
set(LXR_HAL ${CMAKE_CURRENT_SOURCE_DIR}/lxr/host/stm32f7xx_hal.h)
add_library(lxr STATIC ${LXR_SOURCES})
set_target_properties(lxr PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
target_include_directories(lxr PRIVATE ${LXR_INCLUDES})
target_compile_definitions(lxr PRIVATE LXR_HOST=1 _USE_MATH_DEFINES=1)
if(MSVC)
    target_compile_options(lxr PRIVATE /w "/FI${LXR_HAL}" /D__fp16=float)
elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(lxr PRIVATE -w -O2 -fno-strict-aliasing -include ${LXR_HAL} -D__fp16=float)
else()
    # (Clang knows __fp16, and the Mac's arm_neon.h needs it to stay itself)
    target_compile_options(lxr PRIVATE -w -O2 -fno-strict-aliasing -include ${LXR_HAL})
endif()

set(HX_SOURCES
    src/PluginProcessor.cpp src/PluginEditor.cpp src/ui/Look.cpp src/ui/Panel.cpp src/ui/Sound.cpp src/ui/Seq.cpp
    src/ui/Poly.cpp src/ui/Render.cpp dsp/HxParams.cpp dsp/HxEngine.cpp dsp/HxKits.cpp)
target_sources(Hexer PRIVATE ${HX_SOURCES})
target_include_directories(Hexer PRIVATE dsp src src/ui lxr/host)

target_compile_definitions(Hexer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
if(HX_LOCAL_TEST)
    target_compile_definitions(Hexer PUBLIC JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0
        JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0)
endif()

target_link_libraries(Hexer PRIVATE
    HexerData
    lxr
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# the plugin standard's own test: cmake -DSWTD_STANDARD=ON, target StandardTest (run by the build's job "standard")
include(common/tools/standard.cmake)

# the plugin's pictures and host checks (tools/shot.cpp): -DHX_SHOT=ON
option(HX_SHOT "build HexerShot" OFF)
if(HX_SHOT)
    add_executable(HexerShot tools/shot.cpp)
    target_include_directories(HexerShot PRIVATE $<TARGET_PROPERTY:Hexer,INCLUDE_DIRECTORIES>)
    target_compile_definitions(HexerShot PRIVATE $<TARGET_PROPERTY:Hexer,COMPILE_DEFINITIONS>)
    target_link_libraries(HexerShot PRIVATE Hexer)
endif()
