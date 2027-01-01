cmake_minimum_required(VERSION 3.22)
project(Pallomeri VERSION 0.3.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -pakettia ei tarvita käyttäjän koneella
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
if(MSVC)
    add_compile_options(/utf-8)   # suomenkieliset tekstit lähdekoodissa
endif()

option(PM_BUILD_TESTS "Build offline render test" OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Pallomeri
    COMPANY_NAME "Attic Workshop"
    PRODUCT_NAME "Pallomeri"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE S2k5
    PLUGIN_CODE Pam1
    VST3_CATEGORIES Instrument Synth
    FORMATS VST3 Standalone)

# fontit (SIL OFL): Fraunces, Figtree ja vanhassa moodissa VT323
juce_add_binary_data(PallomeriFonts SOURCES
    Resources/Fraunces-Medium.ttf
    Resources/Figtree-Regular.ttf
    Resources/Figtree-SemiBold.ttf
    Resources/VT323-Regular.ttf)
set_target_properties(PallomeriFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(PM_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ui/Meri.cpp)
target_sources(Pallomeri PRIVATE ${PM_SOURCES})
target_include_directories(Pallomeri PRIVATE Source lib/kirjasto/include)
target_compile_definitions(Pallomeri PUBLIC
    PM_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Pallomeri
    PRIVATE
        PallomeriFonts
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(PM_BUILD_TESTS)
    add_executable(MeriTest tests/MeriTest.cpp)
    target_include_directories(MeriTest PRIVATE Source)
    enable_testing()
    add_test(NAME MeriTest COMMAND MeriTest)
    juce_add_console_app(PluginTest PRODUCT_NAME "PluginTest")
    target_sources(PluginTest PRIVATE tests/PluginTest.cpp ${PM_SOURCES})
    target_include_directories(PluginTest PRIVATE Source lib/kirjasto/include)
    target_compile_definitions(PluginTest PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 PM_NO_PLUGIN_ENTRY=1 PM_VERSION="${PROJECT_VERSION}")
    target_link_libraries(PluginTest PRIVATE PallomeriFonts juce::juce_audio_utils juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
