#pragma once
#include <JuceHeader.h>

class VSTHost {
public:
    VSTHost();
    juce::StringArray scanDefaultVST3Folders();

private:
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;
};
