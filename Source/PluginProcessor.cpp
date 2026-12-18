#include "PluginProcessor.h"
#include "PluginEditor.h"

FagFilterAudioProcessor::FagFilterAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "Parameters", createParameterLayout())
{
}

void FagFilterAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const juce::dsp::ProcessSpec spec{
        sampleRate,
        static_cast<juce::uint32>(samplesPerBlock),
        static_cast<juce::uint32>(getTotalNumOutputChannels())
    };

    filter.prepare(spec);
    filterNeedsUpdate = true;
    updateFilter();
    filter.reset();
}

void FagFilterAudioProcessor::releaseResources()
{
}

bool FagFilterAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& input = layouts.getMainInputChannelSet();
    const auto& output = layouts.getMainOutputChannelSet();

    return input == output
        && (output == juce::AudioChannelSet::mono()
            || output == juce::AudioChannelSet::stereo());
}

void FagFilterAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    updateFilter();

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    filter.process(context);
}

juce::AudioProcessorEditor* FagFilterAudioProcessor::createEditor()
{
    return new FagFilterAudioProcessorEditor(*this);
}

bool FagFilterAudioProcessor::hasEditor() const
{
    return true;
}

const juce::String FagFilterAudioProcessor::getName() const
{
    return ProjectInfo::projectName;
}

bool FagFilterAudioProcessor::acceptsMidi() const
{
    return false;
}

bool FagFilterAudioProcessor::producesMidi() const
{
    return false;
}

bool FagFilterAudioProcessor::isMidiEffect() const
{
    return false;
}

double FagFilterAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int FagFilterAudioProcessor::getNumPrograms()
{
    return 1;
}

int FagFilterAudioProcessor::getCurrentProgram()
{
    return 0;
}

void FagFilterAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String FagFilterAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void FagFilterAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void FagFilterAudioProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    const auto state = parameters.copyState();
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destinationData);
}

void FagFilterAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout
FagFilterAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "frequency",
        "Frequency",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f),
        1000.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "gain",
        "Gain",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f),
        0.0f,
        "dB"));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "q",
        "Q",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f),
        1.0f));

    return layout;
}

void FagFilterAudioProcessor::updateFilter()
{
    const auto* frequencyParameter = parameters.getRawParameterValue("frequency");
    const auto* gainParameter = parameters.getRawParameterValue("gain");
    const auto* qParameter = parameters.getRawParameterValue("q");

    const auto frequency = juce::jlimit(
        20.0f,
        static_cast<float>(currentSampleRate * 0.45),
        frequencyParameter->load());
    const auto gain = gainParameter->load();
    const auto q = qParameter->load();

    if (!filterNeedsUpdate
        && frequency == lastFrequency
        && gain == lastGain
        && q == lastQ)
        return;

    filter.state = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        currentSampleRate,
        frequency,
        q,
        juce::Decibels::decibelsToGain(gain));

    lastFrequency = frequency;
    lastGain = gain;
    lastQ = q;
    filterNeedsUpdate = false;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FagFilterAudioProcessor();
}
