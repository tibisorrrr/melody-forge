cmake_minimum_required(VERSION 3.22)
project(MelodyForge VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(MelodyForge
    COMPANY_NAME "Melody Forge"
    BUNDLE_ID "com.melodyforge.generator"
    PLUGIN_MANUFACTURER_CODE MlfG
    PLUGIN_CODE Mlf1
    FORMATS VST3
    PRODUCT_NAME "Melody Forge"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(MelodyForge)
target_sources(MelodyForge PRIVATE Source/Plugin.cpp Source/Plugin.h Source/Engine.h)
target_compile_definitions(MelodyForge PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(MelodyForge PRIVATE juce::juce_audio_utils juce::juce_gui_extra PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
enable_testing()
add_executable(engine_tests Tests/EngineTests.cpp)
target_include_directories(engine_tests PRIVATE Source)
add_test(NAME engine_tests COMMAND engine_tests)
