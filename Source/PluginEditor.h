#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ProQCloneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit ProQCloneAudioProcessorEditor(ProQCloneAudioProcessor &);
    ~ProQCloneAudioProcessorEditor() override = default;

    void paint(juce::Graphics &) override;
    void resized() override;

    // Mouse interaction for Pro-Q style draggable nodes & double-click creation
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::Rectangle<float> getPlotBounds() const
    {
        return getLocalBounds().toFloat().withTrimmedLeft(40.0f).withTrimmedRight(40.0f).withTrimmedTop(56.0f).withTrimmedBottom(30.0f);
    }

private:
    void timerCallback() override;
    void drawBackgroundGrid(juce::Graphics &g, juce::Rectangle<float> bounds);
    void drawSpectrum(juce::Graphics &g, juce::Rectangle<float> bounds);
    void drawEQCurveAndNodes(juce::Graphics &g, juce::Rectangle<float> bounds);
    juce::Image logoImage;

    // Coordinate mapping helpers (Logarithmic Frequency <-> Pixel X, dB <-> Pixel Y)
    float freqToX(float freq, juce::Rectangle<float> bounds) const;
    float xToFreq(float x, juce::Rectangle<float> bounds) const;
    float dbToY(float db, juce::Rectangle<float> bounds) const;
    float yToDb(float y, juce::Rectangle<float> bounds) const;

    ProQCloneAudioProcessor &audioProcessor;

    // FFT Setup (2048 samples = Order 11)
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    juce::dsp::FFT forwardFFT{fftOrder};
    juce::dsp::WindowingFunction<float> window{fftSize, juce::dsp::WindowingFunction<float>::hann};

    std::array<float, fftSize> fifoBuffer{};
    std::array<float, fftSize * 2> fftData{};
    std::array<float, fftSize / 2> scopeData{};
    int fifoIndex = 0;

    // UI Interaction State
    int selectedBand = -1;
    int draggedBand = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProQCloneAudioProcessorEditor)
};
