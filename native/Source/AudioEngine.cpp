#include "AudioEngine.h"

AudioEngine::AudioEngine() = default;
AudioEngine::~AudioEngine() { stop(); }

juce::String AudioEngine::start() {
    auto error = deviceManager.initialiseWithDefaultDevices(1, 2);
    if (error.isNotEmpty())
        return error;

    deviceManager.addAudioCallback(this);
    started = true;
    return {};
}

void AudioEngine::stop() {
    if (started) {
        deviceManager.removeAudioCallback(this);
        deviceManager.closeAudioDevice();
        started = false;
    }
}

void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device) {
    vocalDSP.prepare(device->getCurrentSampleRate(), device->getCurrentBufferSizeSamples(), 2);
}

void AudioEngine::audioDeviceStopped() {
    vocalDSP.reset();
}

void AudioEngine::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext&) {

    juce::AudioBuffer<float> block(outputChannelData, numOutputChannels, numSamples);
    block.clear();

    if (testToneActive.load()) {
        // generate a simple sine tone into the output buffer
        const double sr = deviceManager.getCurrentAudioDevice() ? deviceManager.getCurrentAudioDevice()->getCurrentSampleRate() : 44100.0;
        const double increment = (2.0 * juce::MathConstants<double>::pi * testFreq) / sr;
        for (int sample = 0; sample < numSamples; ++sample) {
            const float value = static_cast<float>(std::sin(testPhase));
            testPhase += increment;
            if (testPhase > juce::MathConstants<double>::twoPi) testPhase -= juce::MathConstants<double>::twoPi;
            for (int ch = 0; ch < numOutputChannels; ++ch)
                block.setSample(ch, sample, value * 0.25f);
        }
        inputLevel.store(0.0f);
    } else {
        if (numInputChannels > 0 && inputChannelData[0] != nullptr) {
            for (int ch = 0; ch < numOutputChannels; ++ch)
                block.copyFrom(ch, 0, inputChannelData[0], numSamples);
            inputLevel.store(block.getRMSLevel(0, 0, numSamples));
        } else {
            inputLevel.store(0.0f);
        }

        vocalDSP.process(block);
    }

    leftLevel.store(block.getRMSLevel(0, 0, numSamples));
    rightLevel.store(numOutputChannels > 1 ? block.getRMSLevel(1, 0, numSamples) : leftLevel.load());
}

juce::var AudioEngine::listAudioDevices() {
    auto* root = new juce::DynamicObject();
    juce::Array<juce::var> typesArray;

    auto& types = deviceManager.getAvailableDeviceTypes();
    for (auto* type : types) {
        if (type == nullptr)
            continue;

        type->scanForDevices();
        auto* typeObj = new juce::DynamicObject();
        typeObj->setProperty("type", type->getTypeName());

        juce::Array<juce::var> inputNames;
        for (const auto& name : type->getDeviceNames(true))
            inputNames.add(name);

        juce::Array<juce::var> outputNames;
        for (const auto& name : type->getDeviceNames(false))
            outputNames.add(name);

        typeObj->setProperty("inputDevices", juce::var(inputNames));
        typeObj->setProperty("outputDevices", juce::var(outputNames));
        typesArray.add(juce::var(typeObj));
    }

    root->setProperty("types", juce::var(typesArray));
    return juce::var(root);
}

juce::var AudioEngine::getAudioDeviceInfo() {
    auto* obj = new juce::DynamicObject();
    juce::AudioDeviceManager::AudioDeviceSetup setup;
    deviceManager.getAudioDeviceSetup(setup);
    obj->setProperty("deviceType", deviceManager.getCurrentAudioDeviceType());
    obj->setProperty("outputDevice", setup.outputDeviceName);
    obj->setProperty("inputDevice", setup.inputDeviceName);

    if (auto* dev = deviceManager.getCurrentAudioDevice()) {
        obj->setProperty("sampleRate", dev->getCurrentSampleRate());
        obj->setProperty("bufferSize", static_cast<int>(dev->getCurrentBufferSizeSamples()));
        obj->setProperty("inputChannels", dev->getActiveInputChannels().countNumberOfSetBits());
        obj->setProperty("outputChannels", dev->getActiveOutputChannels().countNumberOfSetBits());
    } else {
        obj->setProperty("sampleRate", 0.0);
        obj->setProperty("bufferSize", 0);
        obj->setProperty("inputChannels", 0);
        obj->setProperty("outputChannels", 0);
    }

    return juce::var(obj);
}

juce::String AudioEngine::applyAudioDeviceSetup(const juce::String& deviceType,
                                                 const juce::String& inputDeviceName,
                                                 const juce::String& outputDeviceName,
                                                 double sampleRate,
                                                 int bufferSize) {
    // Some JUCE versions return void from setCurrentAudioDeviceType; call it
    // directly and ignore a return value if present.
    deviceManager.setCurrentAudioDeviceType(deviceType, true);

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    deviceManager.getAudioDeviceSetup(setup);
    setup.inputDeviceName = inputDeviceName;
    setup.outputDeviceName = outputDeviceName;
    if (sampleRate > 0.0)
        setup.sampleRate = sampleRate;
    if (bufferSize > 0)
        setup.bufferSize = bufferSize;
    setup.useDefaultInputChannels = true;
    setup.useDefaultOutputChannels = true;

    return deviceManager.setAudioDeviceSetup(setup, true);
}

void AudioEngine::startTestTone() {
    // simple sine test tone toggle handled in callback
    testToneActive.store(true);
}

void AudioEngine::stopTestTone() {
    testToneActive.store(false);
}
