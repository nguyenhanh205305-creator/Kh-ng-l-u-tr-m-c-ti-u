#pragma once
#include <JuceHeader.h>
#include "VocalDSP.h"

class AudioEngine final : public juce::AudioIODeviceCallback {
public:
    AudioEngine();
    ~AudioEngine() override;

    juce::String start();
    void stop();

    void audioDeviceIOCallbackWithContext(
        const float* const* inputChannelData,
        int numInputChannels,
        float* const* outputChannelData,
        int numOutputChannels,
        int numSamples,
        const juce::AudioIODeviceCallbackContext&) override;

    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    VocalDSP& dsp() noexcept { return vocalDSP; }
    float getInputLevel() const noexcept { return inputLevel.load(); }
    float getLeftLevel() const noexcept { return leftLevel.load(); }
    float getRightLevel() const noexcept { return rightLevel.load(); }

    // Audio device management helpers
    juce::var listAudioDevices();
    juce::var getAudioDeviceInfo();
    juce::String applyAudioDeviceSetup(const juce::String& deviceType, const juce::String& inputDeviceName, const juce::String& outputDeviceName, double sampleRate, int bufferSize);

    // Test tone
    void startTestTone();
    void stopTestTone();

private:
    juce::AudioDeviceManager deviceManager;
    VocalDSP vocalDSP;
    std::atomic<float> inputLevel { 0.0f };
    std::atomic<float> leftLevel { 0.0f };
    std::atomic<float> rightLevel { 0.0f };
    bool started = false;
    std::atomic<bool> testToneActive { false };
    double testPhase { 0.0 };
    double testFreq { 440.0 };
};
