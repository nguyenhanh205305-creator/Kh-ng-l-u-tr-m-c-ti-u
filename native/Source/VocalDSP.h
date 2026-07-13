#pragma once
#include <JuceHeader.h>

class VocalDSP {
public:
    void prepare(double sampleRate, int maximumBlockSize, int channels);
    void reset();
    void process(juce::AudioBuffer<float>& buffer);

    void setInputGainDb(float db) noexcept { inputGainDb.store(db); }
    void setMasterGainDb(float db) noexcept { masterGainDb.store(db); }
    void setParameter(const juce::String& id, float value);
    void setBypassed(const juce::String& module, bool shouldBypass);

private:
    std::atomic<float> inputGainDb { 0.0f };
    std::atomic<float> masterGainDb { 0.0f };
    std::atomic<float> compressorAmount { 0.45f };
    std::atomic<float> reverbAmount { 0.20f };
    std::atomic<bool> eqBypassed { false };
    std::atomic<bool> compressorBypassed { false };
    std::atomic<bool> reverbBypassed { false };

    juce::dsp::Gain<float> inputGain;
    juce::dsp::Gain<float> masterGain;
    juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>> highPass;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::Reverb reverb;
};
