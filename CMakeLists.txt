cmake_minimum_required(VERSION 3.22)
project(OszillosMegaScope VERSION 1.2.0)

# JUCE path - adjust to your installation
set(JUCE_DIR "C:/Users/MyFamilia/Documents/repositoriosclonaooosx/JUCE" CACHE PATH "Path to JUCE")

add_subdirectory(${JUCE_DIR} JUCE)

juce_set_vst2_sdk_path("C:/Users/MyFamilia/Documents/deepseek-harness/default-workspace/.build_deps/vst2sdk")

juce_add_plugin(OszillosMegaScope
    COMPANY_NAME "CXB & Dark Lord Releases"
    BUNDLE_ID "audio.cxb.xwaveform"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE "CxDB"
    PLUGIN_CODE "XWav"
    FORMATS VST3 VST Standalone
    PRODUCT_NAME "X WAVEFORM"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png"
)

juce_generate_juce_header(OszillosMegaScope)

target_sources(OszillosMegaScope PRIVATE
    src/PluginProcessor.cpp
    src/PluginProcessor.h
    src/PluginEditor.cpp
    src/PluginEditor.h
    src/StandaloneApp.cpp
)

add_compile_definitions(
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
)

target_compile_definitions(OszillosMegaScope PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
)

target_link_libraries(OszillosMegaScope PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_opengl
)