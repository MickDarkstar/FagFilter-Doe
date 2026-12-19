#pragma once
#include <JuceHeader.h>

struct SingleChannelSampleFifo
{
    void prepare(int bufferSize)
    {
        fifo.setTotalSize(bufferSize * 4);
        buffer.resize(bufferSize * 4, 0.0f);
    }

    void push(const float *data, int numSamples)
    {
        int start1, size1, start2, size2;
        fifo.prepareToWrite(numSamples, start1, size1, start2, size2);
        if (size1 > 0)
            std::copy(data, data + size1, buffer.begin() + start1);
        if (size2 > 0)
            std::copy(data + size1, data + size1 + size2, buffer.begin() + start2);
        fifo.finishedWrite(size1 + size2);
    }

    int pull(float *dest, int numSamples)
    {
        int start1, size1, start2, size2;
        fifo.prepareToRead(numSamples, start1, size1, start2, size2);
        if (size1 > 0)
            std::copy(buffer.begin() + start1, buffer.begin() + start1 + size1, dest);
        if (size2 > 0)
            std::copy(buffer.begin() + start2, buffer.begin() + start2 + size2, dest + size1);
        fifo.finishedRead(size1 + size2);
        return size1 + size2;
    }

    juce::AbstractFifo fifo{8192};
    std::vector<float> buffer;
};

struct EQBand
{
    std::atomic<bool> active{false}; // Starts inactive -> clean flat curve at startup!
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::BallisticsFilter<float> envelopeFollower;
    float frequency = 1000.0f;
    float q = 0.707f;
    float gainDb = 0.0f;
    float dynamicRangeDb = 0.0f;
    float thresholdDb = -20.0f;
    bool isDynamic = false;
};

class ProQCloneAudioProcessor : public juce::AudioProcessor
{
public:
    ProQCloneAudioProcessor();
    ~ProQCloneAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "FagFilter Doe"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override {}
    void setStateInformation(const void *, int) override {}

    static constexpr int numBands = 24;
    std::array<EQBand, numBands> bands;
    SingleChannelSampleFifo sampleFifo;

private:
    double currentSampleRate = 44100.0;
};
