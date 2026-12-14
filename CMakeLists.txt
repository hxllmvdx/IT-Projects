cmake_minimum_required(VERSION 3.22)
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")
endif()

project(Breadboard VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.12
    URL_HASH SHA256=dec1a8baee5aaec4502b717a421b850e257ab7e9c2efd03766185ec1957cf102
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Breadboard
    COMPANY_NAME "Breadboard Audio"
    BUNDLE_ID org.breadboardaudio.breadboard
    PLUGIN_MANUFACTURER_CODE Brba
    PLUGIN_CODE Brd1
    PRODUCT_NAME "Breadboard"
    FORMATS VST3
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Breadboard PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Breadboard PRIVATE cxx_std_20)
target_compile_definitions(Breadboard PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Breadboard PRIVATE
    juce::juce_audio_processors juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
