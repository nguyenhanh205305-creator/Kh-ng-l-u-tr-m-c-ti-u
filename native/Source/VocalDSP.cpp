#include "VocalDSP.h"

void VocalDSP::prepare(double sampleRate, int maximumBlockSize, int channels) {
    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32>(maximumBlockSize), static_cast<juce::uint32>(channels) };

    inputGain.prepare(spec);
    masterGain.prepare(spec);
    highPass.prepare(spec);
    compressor.prepare(spec);
    reverb.prepare(spec);

    *highPass.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, 90.0);
    compressor.setThreshold(-18.0f);
    compressor.setRatio(3.0f);
    compressor.setAttack(12.0f);
    compressor.setRelease(55.0f);

    juce::dsp::Reverb::Parameters p;
    p.roomSize = 0.48f;
    p.damping = 0.55f;
    p.wetLevel = 0.20f;
    p.dryLevel = 1.0f;
    p.width = 0.90f;
    reverb.setParameters(p);
}

void VocalDSP::reset() {
    inputGain.reset();
    masterGain.reset();
    highPass.reset();
    compressor.reset();
    reverb.reset();
}

void VocalDSP::setParameter(const juce::String& id, float value) {
    if (id == "inputGainDb") inputGainDb.store(value);
    else if (id == "masterGainDb") masterGainDb.store(value);
    else if (id == "compressor") compressorAmount.store(value);
    else if (id == "reverb") reverbAmount.store(value);
}

void VocalDSP::setBypassed(const juce::String& module, bool shouldBypass) {
    if (module == "eq") eqBypassed.store(shouldBypass);
    else if (module == "compressor") compressorBypassed.store(shouldBypass);
    else if (module == "reverb") reverbBypassed.store(shouldBypass);
}

void VocalDSP::process(juce::AudioBuffer<float>& buffer) {
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    inputGain.setGainDecibels(inputGainDb.load());
    masterGain.setGainDecibels(masterGainDb.load());

    inputGain.process(context);

    if (!eqBypassed.load())
        highPass.process(context);

    if (!compressorBypassed.load()) {
        compressor.setThreshold(juce::jmap(compressorAmount.load(), 0.0f, 1.0f, -8.0f, -30.0f));
        compressor.process(context);
    }

    if (!reverbBypassed.load()) {
        auto p = reverb.getParameters();
        p.wetLevel = juce::jlimit(0.0f, 0.45f, reverbAmount.load() * 0.45f);
        p.dryLevel = 1.0f;
        reverb.setParameters(p);
        reverb.process(context);
    }

    masterGain.process(context);
}
