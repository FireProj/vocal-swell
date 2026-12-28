cmake_minimum_required(VERSION 3.22)
# Mac: binario universale Apple Silicon + Intel (vanno impostati prima di project)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "")

project(VocalSwell VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime C++ statico: il plugin non richiede il Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.18-security
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(juce)

set(VOCAL_SWELL_FORMATS VST3)
if(APPLE)
    list(APPEND VOCAL_SWELL_FORMATS AU)
endif()

juce_add_plugin(VocalSwell
    PRODUCT_NAME "Vocal Swell"
    COMPANY_NAME "FireProj"
    PLUGIN_MANUFACTURER_CODE Frpj
    PLUGIN_CODE Vswl
    FORMATS ${VOCAL_SWELL_FORMATS}
    VST3_CATEGORIES Fx Reverb)

target_sources(VocalSwell PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp src/SwellRenderer.cpp)

juce_add_binary_data(VocalSwellAssets SOURCES
    assets/Oswald.ttf assets/Inter.ttf assets/JetBrainsMono.ttf)
set_target_properties(VocalSwellAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_compile_definitions(VocalSwell PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(VocalSwell
    PRIVATE VocalSwellAssets juce::juce_audio_formats juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
