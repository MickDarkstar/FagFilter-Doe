#include "PluginProcessor.h"
#include "PluginEditor.h"

ProQCloneAudioProcessor::ProQCloneAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)) {}

void ProQCloneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    sampleFifo.prepare(samplesPerBlock); // Initialize FIFO buffer size

    juce::dsp::ProcessSpec spec{sampleRate, static_cast<juce::uint32>(samplesPerBlock), 2};

    for (auto &band : bands)
    {
        band.filter.prepare(spec);
        band.filter.setType(juce::dsp::StateVariableTPTFilterType::bandpass);

        band.envelopeFollower.prepare(spec);
        band.envelopeFollower.setAttackTime(15.0f);   // 15ms attack
        band.envelopeFollower.setReleaseTime(100.0f); // 100ms release
    }
}

void ProQCloneAudioProcessor::releaseResources() {}

void ProQCloneAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &)
{
    sampleFifo.push(buffer.getReadPointer(0), buffer.getNumSamples());
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // Create a copy for sidechain/bandpass detection
    juce::AudioBuffer<float> detectionBuffer;
    detectionBuffer.makeCopyOf(buffer);

    for (auto &band : bands)
    {
        if (!band.active.load())
            continue; // Skip inactive bands

        // 1. Update static filter parameters
        band.filter.setCutoffFrequency(band.frequency);
        band.filter.setResonance(band.q);

        // 2. Process sample-by-sample for smooth dynamic modulation
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float maxEnv = 0.0f;

            // Detect level across channels for stereo-linked dynamics
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float inputSample = detectionBuffer.getSample(ch, sample);
                float filtered = band.filter.processSample(ch, inputSample);
                float env = band.envelopeFollower.processSample(ch, std::abs(filtered));
                maxEnv = std::max(maxEnv, env);
            }

            // Convert envelope to dB and calculate dynamic gain offset
            float envDb = juce::Decibels::gainToDecibels(maxEnv, -100.0f);
            float activeGainDb = band.gainDb;

            if (band.isDynamic && envDb > band.thresholdDb)
            {
                float overDb = envDb - band.thresholdDb;
                float reduction = juce::jlimit(-std::abs(band.dynamicRangeDb), std::abs(band.dynamicRangeDb), overDb);
                activeGainDb += (band.dynamicRangeDb < 0.0f) ? -reduction : reduction;
            }

            // Apply peaking EQ gain (simplified wet/dry bell approximation via SVF)
            float linearGain = juce::Decibels::decibelsToGain(activeGainDb) - 1.0f;
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float dry = buffer.getSample(ch, sample);
                float bandSignal = band.filter.processSample(ch, dry);
                buffer.setSample(ch, sample, dry + (bandSignal * linearGain));
            }
        }
    }
}
// Add at the bottom of PluginProcessor.cpp:
juce::AudioProcessorEditor *ProQCloneAudioProcessor::createEditor()
{
    return new ProQCloneAudioProcessorEditor(*this);
}
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new ProQCloneAudioProcessor();
}