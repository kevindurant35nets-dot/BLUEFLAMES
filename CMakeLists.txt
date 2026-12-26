cmake_minimum_required(VERSION 3.22)
project(BLUEFLAMES VERSION 0.1.1)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(BLUEFLAMES
    PRODUCT_NAME "BLUEFLAMES"
    PLUGIN_MANUFACTURER_CODE Blfl
    PLUGIN_CODE Bfl1
    FORMATS VST3)
target_sources(BLUEFLAMES PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(BLUEFLAMES PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BLUEFLAMES PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
