cmake_minimum_required(VERSION 3.22)
project(KickAndRumble VERSION 0.3.0)
if(APPLE)
    enable_language(OBJC OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(DEFINED JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    # JUCE 7 can't be built on macOS 15, and JUCE 8 can't be built with MinGW.
    if(MINGW)
        set(KR_JUCE 7.0.12)
    else()
        set(KR_JUCE 8.0.4)
    endif()
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG ${KR_JUCE} GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()
juce_add_binary_data(KRData SOURCES Fonts/UiMedium.ttf Fonts/UiSemi.ttf)
set(SRC Source/Engine.cpp Source/Processor.cpp Source/Editor.cpp)
set(DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_MODAL_LOOPS_PERMITTED=1)
set(KR_FORMATS VST3)
if(APPLE)
    list(APPEND KR_FORMATS AU)
endif()
juce_add_plugin(KickAndRumble
    COMPANY_NAME "Dan Shaw"
    BUNDLE_ID com.danshaw.kickandrumble
    PLUGIN_MANUFACTURER_CODE Dshw
    PLUGIN_CODE Kkrm
    FORMATS ${KR_FORMATS}
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    PRODUCT_NAME "Kick and Rumble"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Drum Sampler
    VST3_AUTO_MANIFEST FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(KickAndRumble PRIVATE ${SRC})
target_compile_definitions(KickAndRumble PUBLIC ${DEFS})
target_link_libraries(KickAndRumble PRIVATE KRData juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)
if(MINGW)
    target_link_options(KickAndRumble PUBLIC -static -s)
endif()
option(KR_TESTS "Build the offline tests" OFF)
if(KR_TESTS)
    juce_add_console_app(KRTest PRODUCT_NAME "KRTest")
    target_sources(KRTest PRIVATE Tests/TestMain.cpp ${SRC})
    target_compile_definitions(KRTest PRIVATE ${DEFS} KR_TEST=1)
    target_link_libraries(KRTest PRIVATE KRData juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
endif()
