cmake_minimum_required(VERSION 3.22)
project(RiserRack VERSION 0.2.0)
if(APPLE)
    enable_language(OBJC OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
if(DEFINED JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    # JUCE 7 can't be built on macOS 15, and JUCE 8 can't be built with MinGW
    if(MINGW)
        set(RR_JUCE 7.0.12)
    else()
        set(RR_JUCE 8.0.4)
    endif()
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG ${RR_JUCE} GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()
juce_add_binary_data(RRData SOURCES Fonts/UiMedium.ttf Fonts/UiSemi.ttf Fonts/Oswald500.ttf Fonts/Oswald700.ttf)
set_target_properties(RRData PROPERTIES POSITION_INDEPENDENT_CODE ON)
set(SRC Source/Processor.cpp Source/Editor.cpp)
set(DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_MODAL_LOOPS_PERMITTED=1)
set(RR_FORMATS VST3)
if(APPLE)
    list(APPEND RR_FORMATS AU)
endif()
juce_add_plugin(RiserRack
    COMPANY_NAME "Dan Shaw"
    BUNDLE_ID com.danshaw.riserrack
    PLUGIN_MANUFACTURER_CODE Dshw
    PLUGIN_CODE Rsrk
    FORMATS ${RR_FORMATS}
    PRODUCT_NAME "Riser Rack"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_AUTO_MANIFEST FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(RiserRack PRIVATE ${SRC})
target_compile_definitions(RiserRack PUBLIC ${DEFS})
target_link_libraries(RiserRack PRIVATE RRData juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
if(MINGW)
    target_link_options(RiserRack PUBLIC -static -s)
endif()
option(RR_TESTS "Build the offline tests" OFF)
if(RR_TESTS)
    juce_add_console_app(RRTest PRODUCT_NAME "RRTest")
    target_sources(RRTest PRIVATE Tests/TestMain.cpp ${SRC})
    target_compile_definitions(RRTest PRIVATE ${DEFS} JucePlugin_Name="Riser\ Rack")
    target_link_libraries(RRTest PRIVATE RRData juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
    if(MINGW)
        target_link_options(RRTest PRIVATE -static -s)
    endif()
endif()
