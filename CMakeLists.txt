cmake_minimum_required(VERSION 3.25)

# before project(), so the compiler flags pick it up
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(ThriftStoreFM VERSION 1.0.1 LANGUAGES C CXX)

# Windows: the C++ runtime inside the plug-in, so users need no Visual C++
# redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(PSS_BUILD_PLUGIN "Build the JUCE plugin" ON)
option(PSS_BUILD_TESTS "Build tests and the render tool" ON)

include(FetchContent)

# ymfm: only the FM engine headers are used. SOURCE_SUBDIR points nowhere so
# its own CMake project is not added.
FetchContent_Declare(ymfm
    GIT_REPOSITORY https://github.com/aaronsgiles/ymfm.git
    GIT_TAG 81aec25ccbb98f4873a255f7551ac4dadac59b4a
    SOURCE_SUBDIR do-not-add)
FetchContent_MakeAvailable(ymfm)

add_library(pss_core STATIC
    src/core/AnalogStage.cpp
    src/core/Engine.cpp
    src/core/Firmware.cpp
    src/core/OpuChip.cpp
    src/core/Resampler.cpp
    src/core/RomData.cpp
    src/core/TechnoBank.cpp
    src/core/Voice.cpp)
target_include_directories(pss_core
    PUBLIC src/core
    PRIVATE ${ymfm_SOURCE_DIR}/src)
if(MSVC)
    target_compile_options(pss_core PRIVATE /W3)
else()
    target_compile_options(pss_core PRIVATE -Wall -Wextra)
endif()

if(PSS_BUILD_TESTS)
    enable_testing()

    add_executable(pss480-render src/tools/render.cpp src/tools/WavWriter.cpp)
    target_link_libraries(pss480-render PRIVATE pss_core)

    add_executable(pss480-regtrace src/tools/regtrace.cpp)
    target_link_libraries(pss480-regtrace PRIVATE pss_core)

    add_executable(pss_tests tests/test_core.cpp)
    target_link_libraries(pss_tests PRIVATE pss_core)
    add_test(NAME core COMMAND pss_tests)
endif()

if(PSS_BUILD_PLUGIN)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.6
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(juce)

    # update check, shared by all Lloyd Stellar plug-ins (MIT, see its README)
    FetchContent_Declare(lloydstellar_update_check
        GIT_REPOSITORY https://github.com/lloydstellar/update-check.git
        GIT_TAG v1.0.0
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(lloydstellar_update_check)

    set(PSS_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND PSS_FORMATS AU)
    elseif(UNIX)
        list(APPEND PSS_FORMATS LV2)
    endif()

    juce_add_plugin(ThriftStoreFM
        COMPANY_NAME "Lloyd Stellar"
        BUNDLE_ID com.lloydstellar.thriftstorefm
        PRODUCT_NAME "Thrift Store FM"
        PLUGIN_MANUFACTURER_CODE Lstl
        PLUGIN_CODE Tsfm
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        NEEDS_CURL TRUE # https on Linux, for the update check
        VST3_CATEGORIES Instrument Synth
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        LV2URI "https://github.com/lloydstellar/thrift-store-fm"
        FORMATS ${PSS_FORMATS})

    # circuit models for the vintage filter module (third_party/README.md)
    add_library(pss_filters STATIC
        third_party/jc303/dfl_DiodeLadderFilter.cpp
        third_party/jc303/dfl_MS20Filter.cpp
        third_party/jc303/dfl_WaspFilter.cpp
        third_party/jc303/GlobalFunctions.cpp
        third_party/jc303/rosic_RealFunctions.cpp
        third_party/jc303/rosic_NumberManipulations.cpp)
    target_include_directories(pss_filters SYSTEM PUBLIC
        third_party/jc303 third_party/mz101 third_party/moogladders)
    set_target_properties(pss_filters PROPERTIES POSITION_INDEPENDENT_CODE ON)
    # MSVC only defines M_PI and M_PI_2 in <cmath> when _USE_MATH_DEFINES is set.
    # PUBLIC, because the plugin includes these filter headers too.
    if(MSVC)
        target_compile_definitions(pss_filters PUBLIC _USE_MATH_DEFINES)
    endif()

    target_sources(ThriftStoreFM PRIVATE
        src/plugin/PluginProcessor.cpp
        src/plugin/PluginEditor.cpp
        src/plugin/UserBank.cpp
        src/plugin/VintageFilter.cpp
        src/plugin/ui/Theme.cpp)

    # logo, rendered keyboard and fonts, baked into the plugin
    file(GLOB PSS_KEY_IMAGES CONFIGURE_DEPENDS assets/keyboard/*.png)
    file(GLOB PSS_FONTS CONFIGURE_DEPENDS assets/fonts/*.ttf)
    juce_add_binary_data(ThriftStoreFMAssets SOURCES
        assets/logo.png
        assets/keyboard/keys.json
        ${PSS_KEY_IMAGES}
        ${PSS_FONTS})

    lloydstellar_add_update_check(ThriftStoreFM)

    target_compile_definitions(ThriftStoreFM PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(ThriftStoreFM
        PRIVATE
            pss_core
            pss_filters
            ThriftStoreFMAssets
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

    # headless screenshot of the editor, for reviewing the UI
    juce_add_console_app(pss480-ui-snapshot PRODUCT_NAME "pss480-ui-snapshot")
    target_sources(pss480-ui-snapshot PRIVATE
        src/tools/ui_snapshot.cpp
        src/plugin/PluginProcessor.cpp
        src/plugin/PluginEditor.cpp
        src/plugin/UserBank.cpp
        src/plugin/VintageFilter.cpp
        src/plugin/ui/Theme.cpp)
    target_include_directories(pss480-ui-snapshot PRIVATE src/plugin)
    lloydstellar_add_update_check(pss480-ui-snapshot)
    target_compile_definitions(pss480-ui-snapshot PRIVATE
        JucePlugin_Name="Thrift Store FM"
        JucePlugin_VersionString="${PROJECT_VERSION}"
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(pss480-ui-snapshot PRIVATE
        pss_core pss_filters ThriftStoreFMAssets juce::juce_audio_utils juce::juce_gui_extra juce::juce_dsp
        juce::juce_recommended_config_flags)

    # frequency response of the filter module, for the manual
    juce_add_console_app(pss480-filter-response PRODUCT_NAME "pss480-filter-response")
    target_sources(pss480-filter-response PRIVATE
        src/tools/filter_response.cpp
        src/plugin/VintageFilter.cpp)
    target_include_directories(pss480-filter-response PRIVATE src/plugin)
    target_compile_definitions(pss480-filter-response PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(pss480-filter-response PRIVATE
        pss_filters juce::juce_dsp juce::juce_recommended_config_flags)
endif()
