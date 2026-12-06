cmake_minimum_required(VERSION 3.22)

project(SonolumiClipper VERSION 1.0.0 LANGUAGES C CXX)
option(SONOLUMI_AUTO_INSTALL "Copy plugins after build" ON)
option(SONOLUMI_ENABLE_LINK "Unused" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version" FORCE)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE/CMakeLists.txt")
    add_subdirectory(third_party/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(SonolumiData
    SOURCES
        Assets/Fonts/Montserrat-Medium.ttf
        Assets/Fonts/Montserrat-SemiBold.ttf
        Assets/Fonts/Rajdhani-Medium.ttf
        Assets/Fonts/Rajdhani-SemiBold.ttf
        Assets/Fonts/Michroma-Regular.ttf
)

juce_add_plugin(SonolumiClipper
    COMPANY_NAME "Sonolumi Audio"
    BUNDLE_ID "com.sonolumi.clipper"
    PLUGIN_MANUFACTURER_CODE Snlm
    PLUGIN_CODE Snl1
    PRODUCT_NAME "Sonolumi Clipper"
    DESCRIPTION "Mastering-grade clipper with four-band, mid/side and oversampled processing."
    FORMATS VST3 AU Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${SONOLUMI_AUTO_INSTALL}
    VST3_CATEGORIES "Fx Dynamics"
    AU_MAIN_TYPE "kAudioUnitType_Effect"
)

target_sources(SonolumiClipper
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/LookAndFeel.cpp
        Source/Components.cpp
        Source/Licensing/LicenseManager.cpp
)

# Optional Pro Tools target. Enable with -DSONOLUMI_ENABLE_AAX=ON
# and -DAAX_SDK_PATH=/path/to/AAX_SDK after accepting the Avid SDK licence.
option(SONOLUMI_ENABLE_AAX "Build the AAX (Pro Tools) target" OFF)
if(SONOLUMI_ENABLE_AAX)
    if(NOT DEFINED AAX_SDK_PATH OR AAX_SDK_PATH STREQUAL "")
        message(FATAL_ERROR "AAX_SDK_PATH must point to an Avid AAX SDK")
    endif()
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    juce_add_plugin(SonolumiClipper_AAX
        COMPANY_NAME            "Sonolumi Audio"
        BUNDLE_ID               "com.sonolumi.clipper.aax"
        IS_SYNTH                FALSE
        NEEDS_MIDI_INPUT        FALSE
        NEEDS_MIDI_OUTPUT       FALSE
        PLUGIN_MANUFACTURER_CODE Pclp
        PLUGIN_CODE             Pcl2
        FORMATS                 AAX
        AAX_CATEGORIES          "AAX_ePlugInCategory_Dynamics"
        PRODUCT_NAME            "Sonolumi Clipper AAX")
    target_sources(SonolumiClipper_AAX PRIVATE
        Source/PluginProcessor.cpp Source/PluginEditor.cpp
        Source/LookAndFeel.cpp Source/Components.cpp
        Source/Licensing/LicenseManager.cpp)
    target_include_directories(SonolumiClipper_AAX PRIVATE Source)
    target_link_libraries(SonolumiClipper_AAX PRIVATE SonolumiData juce::juce_audio_utils
        juce::juce_dsp juce::juce_gui_extra
        juce::juce_cryptography juce::juce_recommended_config_flags)
    juce_generate_juce_header(SonolumiClipper_AAX)
endif()

# macOS AU + VST3 are produced by the main target on macOS (FORMATS includes AU).
# Build on a Mac with Xcode, then sign and notarise the pkg.

target_include_directories(SonolumiClipper PRIVATE Source)

target_compile_definitions(SonolumiClipper
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        SONOLUMI_LICENSING=0
)

target_link_libraries(SonolumiClipper
    PRIVATE
        SonolumiData
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(SonolumiClipper)

if(APPLE)
    set_target_properties(SonolumiClipper_VST3 PROPERTIES
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
    )
endif()

# Developer-only offline DSP quality probe. Not part of the shipped plugin.
juce_add_console_app(SonolumiOfflineTest PRODUCT_NAME "Sonolumi Offline Test")

target_sources(SonolumiOfflineTest PRIVATE Tests/OfflineTest.cpp)
target_include_directories(SonolumiOfflineTest PRIVATE Source)

target_compile_definitions(SonolumiOfflineTest
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        SONOLUMI_LICENSING=0
)

target_link_libraries(SonolumiOfflineTest
    PRIVATE
        juce::juce_dsp
        juce::juce_audio_basics
        juce::juce_core
)

juce_generate_juce_header(SonolumiOfflineTest)


# Developer-only headless proof that knobs/sliders brighten with value.
juce_add_console_app(SonolumiLuminosityTest PRODUCT_NAME "Sonolumi Luminosity Test")

target_sources(SonolumiLuminosityTest PRIVATE Tests/LuminosityTest.cpp Source/LookAndFeel.cpp)
target_include_directories(SonolumiLuminosityTest PRIVATE Source)

target_compile_definitions(SonolumiLuminosityTest
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        SONOLUMI_LICENSING=0
)

target_link_libraries(SonolumiLuminosityTest
    PRIVATE
        SonolumiData
        juce::juce_gui_basics
        juce::juce_graphics
        juce::juce_core
        juce::juce_recommended_config_flags
)

juce_generate_juce_header(SonolumiLuminosityTest)

juce_add_console_app(SonoMaterialProbe PRODUCT_NAME "Sono Material Probe")
target_sources(SonoMaterialProbe PRIVATE Tests/MaterialProbe.cpp)
target_include_directories(SonoMaterialProbe PRIVATE Source)
target_link_libraries(SonoMaterialProbe PRIVATE juce::juce_dsp juce::juce_audio_basics juce::juce_core juce::juce_recommended_config_flags)
juce_generate_juce_header(SonoMaterialProbe)

juce_add_console_app(SonoBenchmarkProbe PRODUCT_NAME "Sono Benchmark Probe")
target_sources(SonoBenchmarkProbe PRIVATE Tests/BenchmarkProbe.cpp)
target_include_directories(SonoBenchmarkProbe PRIVATE Source)
target_link_libraries(SonoBenchmarkProbe PRIVATE juce::juce_dsp juce::juce_audio_basics juce::juce_core juce::juce_recommended_config_flags)
juce_generate_juce_header(SonoBenchmarkProbe)

juce_add_console_app(SonoVst3Benchmark PRODUCT_NAME "Sono VST3 Benchmark")
target_sources(SonoVst3Benchmark PRIVATE Tests/Vst3Benchmark.cpp)
target_include_directories(SonoVst3Benchmark PRIVATE Source)
target_link_libraries(SonoVst3Benchmark PRIVATE juce::juce_audio_processors_headless juce::juce_audio_formats juce::juce_audio_basics juce::juce_dsp juce::juce_core juce::juce_recommended_config_flags)
target_compile_definitions(SonoVst3Benchmark PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1)
juce_generate_juce_header(SonoVst3Benchmark)

juce_add_console_app(SonoVst3Minimal PRODUCT_NAME "Sono VST3 Minimal")
target_sources(SonoVst3Minimal PRIVATE Tests/Vst3Minimal.cpp)
target_link_libraries(SonoVst3Minimal PRIVATE juce::juce_audio_processors_headless juce::juce_audio_formats juce::juce_audio_basics juce::juce_dsp juce::juce_core juce::juce_recommended_config_flags)
target_compile_definitions(SonoVst3Minimal PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1)

juce_add_console_app(SonoStaticProbe PRODUCT_NAME "Sono Static Probe")
target_sources(SonoStaticProbe PRIVATE Tests/StaticProbe.cpp)
target_link_libraries(SonoStaticProbe PRIVATE juce::juce_audio_processors_headless juce::juce_audio_basics juce::juce_dsp juce::juce_core juce::juce_recommended_config_flags)
target_compile_definitions(SonoStaticProbe PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1)

juce_add_console_app(SonoVst3Probe PRODUCT_NAME "Sono VST3 Probe")
target_sources(SonoVst3Probe PRIVATE Tests/Vst3Probe.cpp)
target_link_libraries(SonoVst3Probe PRIVATE juce::juce_audio_processors_headless juce::juce_core juce::juce_recommended_config_flags)
target_compile_definitions(SonoVst3Probe PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1)
