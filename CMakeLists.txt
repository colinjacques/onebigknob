cmake_minimum_required(VERSION 3.22)

project(SingleKnobVST VERSION 1.0.0)

# Add JUCE
add_subdirectory(JUCE)

# Create the plugin target
juce_add_plugin(SingleKnobVST
    COMPANY_NAME "YourCompany"
    PLUGIN_MANUFACTURER_CODE YrCo
    PLUGIN_CODE SkV1
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Big Worthless Knob"
    DESCRIPTION "A big worthless knob with 50 effects"
    VERSION 1.0.0
    PLUGIN_MANUFACTURER "YourCompany"
)

# Disable VST2 to avoid parameter automation conflicts
target_compile_definitions(SingleKnobVST PRIVATE JUCE_VST3_CAN_REPLACE_VST2=0)

# Add source files
target_sources(SingleKnobVST
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
)


# Link JUCE modules
target_link_libraries(SingleKnobVST
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

