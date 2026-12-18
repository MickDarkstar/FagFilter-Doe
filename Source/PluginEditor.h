#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class FagFilterAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit FagFilterAudioProcessorEditor(FagFilterAudioProcessor&);
    ~FagFilterAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    FagFilterAudioProcessor& audioProcessor;
    juce::Label titleLabel;
    juce::Label frequencyLabel;
    juce::Label gainLabel;
    juce::Label qLabel;
    juce::Slider frequencySlider;
    juce::Slider gainSlider;
    juce::Slider qSlider;
    std::unique_ptr<SliderAttachment> frequencyAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<SliderAttachment> qAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FagFilterAudioProcessorEditor)
};
