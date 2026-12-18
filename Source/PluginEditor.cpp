#include "PluginEditor.h"

FagFilterAudioProcessorEditor::FagFilterAudioProcessorEditor(
    FagFilterAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    titleLabel.setText("FagFilter Doe", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setFont(juce::Font(juce::FontOptions(32.0f, juce::Font::bold)));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffffffff));
    addAndMakeVisible(titleLabel);

    const auto configureSlider = [this](juce::Slider& slider, juce::Label& label,
                                        const juce::String& text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xffdadce0));
        addAndMakeVisible(label);

        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 20);
        addAndMakeVisible(slider);
    };

    configureSlider(frequencySlider, frequencyLabel, "Frequency");
    configureSlider(gainSlider, gainLabel, "Gain");
    configureSlider(qSlider, qLabel, "Q");

    frequencyAttachment = std::make_unique<SliderAttachment>(
        audioProcessor.parameters, "frequency", frequencySlider);
    gainAttachment = std::make_unique<SliderAttachment>(
        audioProcessor.parameters, "gain", gainSlider);
    qAttachment = std::make_unique<SliderAttachment>(
        audioProcessor.parameters, "q", qSlider);

    setSize(480, 300);
}

void FagFilterAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(juce::Colour(0xff202124));
    graphics.setColour(juce::Colour(0xffdadce0));
    graphics.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 8.0f, 1.0f);
}

void FagFilterAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(18);
    titleLabel.setBounds(area.removeFromTop(50));
    area.removeFromTop(8);

    const auto columnWidth = area.getWidth() / 3;
    const auto setColumn = [](juce::Rectangle<int> column, juce::Label& label,
                              juce::Slider& slider)
    {
        label.setBounds(column.removeFromTop(28));
        slider.setBounds(column);
    };

    setColumn(area.removeFromLeft(columnWidth), frequencyLabel, frequencySlider);
    setColumn(area.removeFromLeft(columnWidth), gainLabel, gainSlider);
    setColumn(area, qLabel, qSlider);
}
