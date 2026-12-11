cmake_minimum_required(VERSION 3.22)
project(SurgeUI VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- JUCE -----------------------------------------------------------------
set(JUCE_VERSION "9.0.6" CACHE STRING "JUCE git tag to fetch")
include(FetchContent)
if (DEFINED JUCE_DIR)
  add_subdirectory("${JUCE_DIR}" JUCE)
else()
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        ${JUCE_VERSION}
    GIT_SHALLOW    TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

# --- library --------------------------------------------------------------
add_library(SurgeUI STATIC
  src/ValueFormat.cpp
  src/Theme.cpp
  src/ParameterBinder.cpp
  src/ParameterLink.cpp
  src/Layout.cpp
  src/StateStore.cpp
  src/AnimatedKnob.cpp
  src/KnobBank.cpp
  src/SurgeLookAndFeel.cpp
  src/PianoKeyboard.cpp
  src/EqCurve.cpp
  src/HarmonicDial.cpp
  src/ModulePanel.cpp
  src/Defaults.cpp
  src/SplitButton.cpp
  src/Logo.cpp
  src/CardOverlay.cpp
  src/AboutCard.cpp
  src/CardManager.cpp
  src/DiceButton.cpp
  src/ABCompare.cpp
  src/SettingsButton.cpp
  src/LayoutDefaults.cpp
  src/LayoutStore.cpp
  src/LayoutModel.cpp
  src/SurgeTabbedComponent.cpp
  src/SurgeHeader.cpp
  src/Icons.cpp
  src/Presets.cpp
  src/PresetBar.cpp
  src/PresetCard.cpp
  src/LayoutHtml.cpp
  src/LFOView.cpp)

target_include_directories(SurgeUI PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(SurgeUI PUBLIC
  juce::juce_audio_processors
  juce::juce_gui_basics
  juce::juce_data_structures
  PRIVATE juce::juce_recommended_config_flags
          juce::juce_recommended_warning_flags
          juce::juce_recommended_lto_flags)
target_compile_definitions(SurgeUI PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0)

# --- standalone demo ------------------------------------------------------
juce_add_gui_app(SurgeUIDemo
  PRODUCT_NAME "SurgeUIDemo"
  COMPANY_NAME "Omega9")

target_sources(SurgeUIDemo PRIVATE demo/Main.cpp)
# Dev-ключи запуска (--show-about, --dial-state=…, --header-minimal=…).
# В релизной сборке опция выключается: dev-кода там нет совсем.
option(SURGEUI_DEV_TOOLS "Dev-only launch flags in the demo" ON)

target_compile_definitions(SurgeUIDemo PRIVATE
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
  JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
  SURGEUI_DEV_TOOLS=$<BOOL:${SURGEUI_DEV_TOOLS}>)
target_link_libraries(SurgeUIDemo PRIVATE
  SurgeUI
  juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags
         juce::juce_recommended_lto_flags
         juce::juce_recommended_warning_flags)
