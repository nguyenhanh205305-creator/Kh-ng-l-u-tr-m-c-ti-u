#include "VSTHost.h"

VSTHost::VSTHost() {
    juce::addHeadlessDefaultFormatsToManager(formatManager);
}

juce::StringArray VSTHost::scanDefaultVST3Folders() {
    juce::StringArray names;
    juce::AudioPluginFormat* format = nullptr;

    for (int i = 0; i < formatManager.getNumFormats(); ++i) {
        auto* candidate = formatManager.getFormat(i);
        if (candidate != nullptr && candidate->getName().containsIgnoreCase("VST3")) {
            format = candidate;
            break;
        }
    }

    if (format == nullptr)
        return names;

    juce::FileSearchPath paths;
    paths.add(juce::File("C:\\Program Files\\Common Files\\VST3"));
    paths.add(juce::File("C:\\Program Files (x86)\\Common Files\\VST3"));

    juce::PluginDirectoryScanner scanner(
        knownPlugins, *format, paths, true,
        juce::File::getSpecialLocation(juce::File::tempDirectory)
            .getChildFile("LiveVocalProPluginScan.txt"),
        true
    );

    juce::String pluginBeingScanned;
    while (scanner.scanNextFile(true, pluginBeingScanned)) {}

    for (const auto& type : knownPlugins.getTypes())
        names.add(type.name);

    names.removeDuplicates(false);
    names.sort(true);
    return names;
}
