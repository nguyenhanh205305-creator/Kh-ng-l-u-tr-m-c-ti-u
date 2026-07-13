cmake_minimum_required(VERSION 3.22)
project(LiveVocalNative VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found. Place JUCE in native/JUCE")
endif()

add_subdirectory(JUCE)

juce_add_console_app(LiveVocalNative
    PRODUCT_NAME "LiveVocalNative"
    COMPANY_NAME "NhutTruongStudio"
    BUNDLE_ID "com.nhuttruongstudio.livevocalnative"
)

# Generate the combined JuceHeader.h for the target
juce_generate_juce_header(LiveVocalNative)

target_sources(LiveVocalNative PRIVATE
    Source/Main.cpp
    Source/AudioEngine.cpp
    Source/VocalDSP.cpp
    Source/VSTHost.cpp
)

target_include_directories(LiveVocalNative PRIVATE Source)

# Ensure the generated JuceLibraryCode (JuceHeader.h) is available to the target
target_include_directories(LiveVocalNative PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}_artefacts/JuceLibraryCode"
)

target_compile_definitions(LiveVocalNative PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_ASIO=1
    JUCE_VST3_HOST=1
)

target_link_libraries(LiveVocalNative PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_events
    juce::juce_core
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
