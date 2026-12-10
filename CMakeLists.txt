cmake_minimum_required(VERSION 3.22)
project(DreamRoom VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DREAMROOM_DSP_ONLY "Build standalone DSP tests without JUCE" OFF)

# ---------------------------------------------------------------------------
# JUCE-free DSP test target. This builds everywhere, including machines without
# JUCE or an internet connection.
# ---------------------------------------------------------------------------
enable_testing()
add_executable(DreamRoomDSPTests Tests/DSPTests.cpp)
target_include_directories(DreamRoomDSPTests PRIVATE DSP Presets)
target_compile_features(DreamRoomDSPTests PRIVATE cxx_std_17)
add_test(NAME DreamRoomDSPTests COMMAND DreamRoomDSPTests)

if(DREAMROOM_DSP_ONLY)
  return()
endif()

# ---------------------------------------------------------------------------
# JUCE
# ---------------------------------------------------------------------------
include(FetchContent)

set(DREAMROOM_JUCE_DIR "" CACHE PATH "Optional local JUCE source checkout")

if(DREAMROOM_JUCE_DIR)
  add_subdirectory("${DREAMROOM_JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

# Universal AU on Apple Silicon + Intel. Override on the command line if needed.
if(APPLE)
  if(NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
  endif()
  if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
  endif()
endif()

# ---------------------------------------------------------------------------
# Plug-in
# ---------------------------------------------------------------------------
set(formats VST3)
if(APPLE)
  list(APPEND formats AU)
endif()

file(GLOB artwork CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.png")
juce_add_binary_data(DreamRoomArtwork SOURCES ${artwork})

juce_add_plugin(DreamRoom
  COMPANY_NAME "D.A PRODUCTION"
  BUNDLE_ID "com.daproduction.dreamroom"
  PLUGIN_MANUFACTURER_CODE DaPr
  PLUGIN_CODE DrRm
  PRODUCT_NAME "DREAM ROOM"
  VERSION "${PROJECT_VERSION}"
  FORMATS ${formats}
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Fx Reverb
  AU_MAIN_TYPE kAudioUnitType_Effect)

juce_generate_juce_header(DreamRoom)

target_sources(DreamRoom PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_include_directories(DreamRoom PRIVATE DSP GUI Presets)

target_compile_definitions(DreamRoom PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DreamRoom
  PRIVATE
    DreamRoomArtwork
    juce::juce_audio_utils
    juce::juce_dsp
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags)

if(MSVC)
  # /utf-8 is required for the unicode button glyphs, /bigobj for the embedded artwork.
  target_compile_options(DreamRoom PRIVATE /utf-8 /bigobj)
endif()

# ---------------------------------------------------------------------------
# Editor smoke test (Windows CI). pluginval runs with --skip-gui-tests, so this
# target creates the real editor, resizes it and renders it offscreen. It would
# have caught the null/dangling slider ownership bug that made FL Studio report
# "crashed while loading its settings".
# ---------------------------------------------------------------------------
if(WIN32)
  juce_add_console_app(DreamRoomEditorSmoke PRODUCT_NAME "DREAM ROOM Editor Smoke")

  target_sources(DreamRoomEditorSmoke PRIVATE
    Tests/EditorSmoke.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

  target_include_directories(DreamRoomEditorSmoke PRIVATE Source DSP GUI Presets)

  target_compile_definitions(DreamRoomEditorSmoke PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

  target_link_libraries(DreamRoomEditorSmoke
    PRIVATE
      DreamRoomArtwork
      juce::juce_audio_utils
      juce::juce_dsp
    PUBLIC
      juce::juce_recommended_config_flags)

  target_compile_options(DreamRoomEditorSmoke PRIVATE /utf-8 /bigobj)

  # Generate the header after linking so it contains juce_audio_utils and juce_dsp.
  juce_generate_juce_header(DreamRoomEditorSmoke)

  add_test(NAME DreamRoomEditorSmoke COMMAND DreamRoomEditorSmoke)
endif()
