cmake_minimum_required(VERSION 3.22)

# macOS : binaire universel (Apple Silicon + Intel), macOS 10.13 minimum (avant project())
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

project(CompMix VERSION 1.3.0)

# JUCE 8.0.15 :
#  1) dossier indique avec -DJUCE_DIR=...            (copie locale)
#  2) dossier JUCE/ place a cote de ce fichier       (copie locale)
#  3) sinon telechargement de l'archive zip (Internet, sans git)
if(NOT DEFINED JUCE_DIR AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
endif()
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(STATUS "CompMix : JUCE local -> ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" JUCE)
else()
    include(FetchContent)
    message(STATUS "CompMix : telechargement de JUCE 8.0.15 (archive zip)")
    FetchContent_Declare(JUCE
        URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.15.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(CompMixAssets SOURCES
  logo/NineHandsLogoWhite.svg
  fonts/Poppins-Regular.ttf fonts/Poppins-Medium.ttf fonts/Poppins-Bold.ttf)

# Design de la façade (design/) et de l'écran Graph (design/graph/) : deux cibles de ressources distinctes,
# chacune dans son propre espace de noms (Panel.png, Btn_COMP_*.png et Btn_LIMIT_*.png existent des deux côtés)
include(design/juce/CompMixAssets.cmake)
include(design/graph/juce/GraphAssets.cmake)

juce_add_plugin(CompMix
  COMPANY_NAME "Nine Hands DSP"
  PLUGIN_MANUFACTURER_CODE Wiga
  PLUGIN_CODE WgCm
  VERSION ${PROJECT_VERSION}
  FORMATS VST3
  VST3_CATEGORIES Fx Dynamics
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  PRODUCT_NAME "CompMix"
  BUNDLE_ID "com.ninehandsdsp.compmix"
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(CompMix PRIVATE PluginProcessor.cpp PluginEditor.cpp)
target_include_directories(CompMix PRIVATE design/juce design/graph/juce)

# verrou de taille de la fenetre du DAW (jamais sous 60 %, jamais au-dela de 150 %)
if(APPLE)
  target_sources(CompMix PRIVATE WindowMinSize.mm)
  target_link_libraries(CompMix PRIVATE "-framework Cocoa")
else()
  target_sources(CompMix PRIVATE WindowMinSize.cpp)
endif()
if(WIN32)
  target_link_libraries(CompMix PRIVATE comctl32 user32)
endif()

target_compile_definitions(CompMix PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CompMix
  PRIVATE
    CompMixAssets
    CompMixDesignAssets
    CompMixGraphDesignAssets
    juce::juce_audio_utils
    juce::juce_dsp
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
