cmake_minimum_required(VERSION 3.22)
project(DRAVOX_FORGE_PRO_2027 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(DRAVOX_BUILD_PLUGIN "Build the JUCE VST3/Standalone plugin" ON)
option(DRAVOX_BUILD_DSP_TESTS "Build the JUCE-independent DSP regression suite" ON)

if(DRAVOX_BUILD_DSP_TESTS)
    enable_testing()
    set(DRAVOX_DSP_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/Source/DSP/MixAura")
    function(dravox_add_dsp_test target source)
        add_executable(${target} ${source} Source/DSP/MixAura/TuneEngine.cpp)
        target_include_directories(${target} PRIVATE "${DRAVOX_DSP_INCLUDE}")
        target_compile_features(${target} PRIVATE cxx_std_17)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /permissive-)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        add_test(NAME ${target} COMMAND ${target})
    endfunction()

    function(dravox_add_header_test target source)
        add_executable(${target} ${source})
        target_include_directories(${target} PRIVATE "${DRAVOX_DSP_INCLUDE}")
        target_compile_features(${target} PRIVATE cxx_std_17)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /permissive-)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        add_test(NAME ${target} COMMAND ${target})
    endfunction()

    dravox_add_header_test(DravoxScaleTests tests/MixAura/ScaleTests.cpp)
    dravox_add_header_test(DravoxKeyDetectorTests tests/MixAura/KeyDetectorTests.cpp)
    dravox_add_header_test(DravoxPsolaBoundaryTests tests/MixAura/PsolaBoundaryTests.cpp)
    dravox_add_dsp_test(DravoxParameterSanitizationTests tests/MixAura/EngineParameterSanitizationTests.cpp)
    dravox_add_dsp_test(DravoxLatencyModeTests tests/MixAura/LatencyModeTests.cpp)
    dravox_add_dsp_test(DravoxSmokeLiveStudio tests/MixAura/SmokeLiveStudio.cpp)
    dravox_add_dsp_test(DravoxEngineFuzz tests/MixAura/EngineFuzz100k.cpp)
    dravox_add_dsp_test(DravoxStress20k tests/MixAura/stress_20000_blocks.cpp)
    dravox_add_dsp_test(DravoxStress32k tests/MixAura/stress_32000_blocks.cpp)
    dravox_add_dsp_test(DravoxEngineRegressionTests tests/MixAura/EngineTests.cpp)
    dravox_add_dsp_test(DravoxRoboticRegressionTests tests/MixAura/RoboticRegressionTests.cpp)
    dravox_add_dsp_test(DravoxEngineFeatureTests tests/MixAura/EngineFeatureTests.cpp)
    add_test(NAME DravoxTwentyThousandParameterCases
             COMMAND DravoxEngineRegressionTests --stress-only)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME DravoxPresetJsonValidation
                 COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/MixAura/validate_dravox_presets.py")
    endif()
endif()

if(NOT DRAVOX_BUILD_PLUGIN)
    message(STATUS "DRAVOX_BUILD_PLUGIN=OFF: building portable DSP tests only; JUCE is not required")
    return()
endif()

# Prefer a user-provided JUCE checkout or an installed JUCE CMake package.
# Only fall back to FetchContent when neither is available. This makes the
# project buildable in offline environments that already have JUCE installed.
set(DRAVOX_JUCE_SOURCE_DIR "" CACHE PATH "Path to a local JUCE source checkout (e.g. JUCE 8.0.6)")

if(DRAVOX_JUCE_SOURCE_DIR)
    if(NOT EXISTS "${DRAVOX_JUCE_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "DRAVOX_JUCE_SOURCE_DIR does not contain JUCE CMakeLists.txt: ${DRAVOX_JUCE_SOURCE_DIR}")
    endif()
    message(STATUS "Using local JUCE source: ${DRAVOX_JUCE_SOURCE_DIR}")
    add_subdirectory("${DRAVOX_JUCE_SOURCE_DIR}" JUCE)
else()
    find_package(JUCE CONFIG QUIET)
    if(TARGET juce::juce_audio_utils)
        message(STATUS "Using installed JUCE CMake package")
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.6
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()
endif()

juce_add_plugin(DRAVOX_TUNE
    COMPANY_NAME "DRAVOX AUDIO"
    BUNDLE_ID com.dravox.tune
    PLUGIN_MANUFACTURER_CODE Drvx
    PLUGIN_CODE Dv01
    FORMATS VST3 Standalone
    PRODUCT_NAME "DRAVOX FORGE PRO 2027"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(DRAVOX_TUNE)

juce_add_binary_data(DRAVOX_ASSETS
    SOURCES
        Resources/Presets/Dravox_Presets_50.json)

target_sources(DRAVOX_TUNE PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DSP/PitchDetector.cpp
    Source/DSP/PitchAnalysisWorker.cpp
    Source/DSP/MixAura/TuneEngine.cpp)

target_compile_definitions(DRAVOX_TUNE PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DRAVOX_TUNE PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    DRAVOX_ASSETS
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
