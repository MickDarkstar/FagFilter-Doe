#include "PluginEditor.h"
#include "BinaryData.h"

ProQCloneAudioProcessorEditor::ProQCloneAudioProcessorEditor(ProQCloneAudioProcessor &p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(960, 540);
    setResizable(true, true);
    setResizeLimits(640, 360, 1920, 1080);

    scopeData.fill(-100.0f);
    startTimerHz(60); // 60 FPS refresh rate

    logoImage = juce::ImageCache::getFromMemory(BinaryData::fagfilterdoe1_png,
                                                BinaryData::fagfilterdoe1_pngSize);
}

void ProQCloneAudioProcessorEditor::timerCallback()
{
    // Pull available samples from the audio thread
    float tempBuffer[512];
    int pulled = audioProcessor.sampleFifo.pull(tempBuffer, 512);

    for (int i = 0; i < pulled; ++i)
    {
        fifoBuffer[fifoIndex++] = tempBuffer[i];

        if (fifoIndex == fftSize)
        {
            std::copy(fifoBuffer.begin(), fifoBuffer.end(), fftData.begin());
            window.multiplyWithWindowingTable(fftData.data(), fftSize);
            forwardFFT.performFrequencyOnlyForwardTransform(fftData.data());

            const float minDb = -90.0f;
            const float maxDb = 0.0f;

            for (int bin = 0; bin < fftSize / 2; ++bin)
            {
                float skewedGain = fftData[bin] / static_cast<float>(fftSize);
                float db = juce::Decibels::gainToDecibels(skewedGain, minDb);
                // Smooth temporal decay (Pro-Q analyzer ballistics)
                scopeData[bin] = std::max(db, scopeData[bin] - 1.8f);
            }
            fifoIndex = 0;
        }
    }
    repaint();
}

void ProQCloneAudioProcessorEditor::paint(juce::Graphics &g)
{
    g.fillAll(juce::Colour(0xff141619));

    auto plotBounds = getPlotBounds();

    drawBackgroundGrid(g, plotBounds);
    drawSpectrum(g, plotBounds);

    // Exact 3:1 aspect ratio (1728x576 -> 210x70 px) overlapping top-left of the EQ grid
    if (logoImage.isValid())
    {
        const float targetWidth = 240.0f;
        const float targetHeight = 80.0f;

        g.setOpacity(1.0f); // Force full brightness (resets alpha from grid lines)
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(logoImage,
                    juce::Rectangle<float>(plotBounds.getX() + 10.0f, -4.0f, targetWidth, targetHeight),
                    juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid);
    }

    drawEQCurveAndNodes(g, plotBounds);
}

void ProQCloneAudioProcessorEditor::drawBackgroundGrid(juce::Graphics &g, juce::Rectangle<float> bounds)
{
    g.setFont(11.0f);

    // Frequency vertical lines
    const std::vector<float> freqs = {20, 30, 50, 100, 200, 300, 500, 1000, 2000, 3000, 5000, 10000, 20000};
    for (float f : freqs)
    {
        float x = freqToX(f, bounds);
        g.setColour(juce::Colours::white.withAlpha(f == 100.0f || f == 1000.0f || f == 10000.0f ? 0.15f : 0.06f));
        g.drawVerticalLine(static_cast<int>(x), bounds.getY(), bounds.getBottom());

        g.setColour(juce::Colours::grey);
        juce::String label = (f >= 1000.0f) ? juce::String(f / 1000.0f, 0) + "k" : juce::String(f, 0);
        g.drawText(label, static_cast<int>(x - 15), static_cast<int>(bounds.getBottom() + 4), 30, 16, juce::Justification::centred);
    }

    // Gain horizontal lines (-24 dB to +24 dB)
    const std::vector<float> gains = {-24, -18, -12, -6, 0, 6, 12, 18, 24};
    for (float db : gains)
    {
        float y = dbToY(db, bounds);
        g.setColour(juce::Colours::white.withAlpha(db == 0.0f ? 0.25f : 0.06f));
        g.drawHorizontalLine(static_cast<int>(y), bounds.getX(), bounds.getRight());

        g.setColour(juce::Colours::grey);
        g.drawText(juce::String(db, 0), static_cast<int>(bounds.getX() - 34), static_cast<int>(y - 8), 28, 16, juce::Justification::centredRight);
    }
}

void ProQCloneAudioProcessorEditor::drawSpectrum(juce::Graphics &g, juce::Rectangle<float> bounds)
{
    juce::Path spectrumPath;
    spectrumPath.startNewSubPath(bounds.getX(), bounds.getBottom());

    double sampleRate = audioProcessor.getSampleRate() > 0 ? audioProcessor.getSampleRate() : 44100.0;

    for (int bin = 1; bin < fftSize / 2; ++bin)
    {
        float freq = (bin * static_cast<float>(sampleRate)) / static_cast<float>(fftSize);
        if (freq < 20.0f || freq > 20000.0f)
            continue;

        float x = freqToX(freq, bounds);
        float y = juce::jmap(scopeData[bin], -90.0f, 0.0f, bounds.getBottom(), bounds.getY());
        spectrumPath.lineTo(x, y);
    }

    spectrumPath.lineTo(bounds.getRight(), bounds.getBottom());
    spectrumPath.closeSubPath();

    // Subtle translucent spectrum fill
    juce::ColourGradient grad(juce::Colour(0x444aa3ff), 0, bounds.getY(),
                              juce::Colour(0x054aa3ff), 0, bounds.getBottom(), false);
    g.setGradientFill(grad);
    g.fillPath(spectrumPath);

    g.setColour(juce::Colour(0x886bb5ff));
    g.strokePath(spectrumPath, juce::PathStrokeType(1.2f));
}

void ProQCloneAudioProcessorEditor::drawEQCurveAndNodes(juce::Graphics &g, juce::Rectangle<float> bounds)
{
    // Pro-Q 4 inspired vibrant color palette
    const std::array<juce::Colour, 8> palette = {
        juce::Colour(0xff9b5de5), // Violet / Purple (matches Pro-Q 4 reference!)
        juce::Colour(0xff00bbf9), // Cyan
        juce::Colour(0xff00f5d4), // Mint Green
        juce::Colour(0xffffb703), // Amber
        juce::Colour(0xfff15bb5), // Magenta
        juce::Colour(0xff4cc9f0), // Sky Blue
        juce::Colour(0xfff77f00), // Orange
        juce::Colour(0xffff595e)  // Coral
    };

    const float zeroY = dbToY(0.0f, bounds);

    // 1. Draw colored translucent fills for each ACTIVE band (anchored to 0 dB)
    for (int i = 0; i < ProQCloneAudioProcessor::numBands; ++i)
    {
        const auto &band = audioProcessor.bands[i];
        if (!band.active.load())
            continue;

        auto bandColor = palette[i % palette.size()];
        juce::Path bandFillPath;
        bandFillPath.startNewSubPath(bounds.getX(), zeroY);

        for (float x = bounds.getX(); x <= bounds.getRight(); x += 2.0f)
        {
            float freq = xToFreq(x, bounds);
            float ratio = std::log2(freq / band.frequency);
            float bandwidth = 1.0f / std::max(0.1f, band.q);
            float bell = std::exp(-0.5f * std::pow(ratio / (bandwidth * 0.5f), 2.0f));
            float bandDb = band.gainDb * bell;

            bandFillPath.lineTo(x, dbToY(bandDb, bounds));
        }

        bandFillPath.lineTo(bounds.getRight(), zeroY);
        bandFillPath.closeSubPath();

        // Selected band gets richer opacity; unselected bands get subtle translucent shading
        float peakAlpha = (selectedBand == i) ? 0.34f : 0.16f;
        float baseAlpha = (selectedBand == i) ? 0.08f : 0.03f;

        float nodeY = dbToY(band.gainDb, bounds);
        juce::ColourGradient fillGrad(bandColor.withAlpha(peakAlpha), 0.0f, nodeY,
                                      bandColor.withAlpha(baseAlpha), 0.0f, zeroY, false);
        g.setGradientFill(fillGrad);
        g.fillPath(bandFillPath);

        // Subtle colored outline on the currently selected band's individual curve
        if (selectedBand == i)
        {
            g.setColour(bandColor.withAlpha(0.55f));
            g.strokePath(bandFillPath, juce::PathStrokeType(1.0f));
        }
    }

    // 2. Calculate & draw the composite yellow EQ curve on top of the fills
    juce::Path totalCurve;
    bool firstPoint = true;

    for (float x = bounds.getX(); x <= bounds.getRight(); x += 2.0f)
    {
        float freq = xToFreq(x, bounds);
        float totalDb = 0.0f;

        for (int i = 0; i < ProQCloneAudioProcessor::numBands; ++i)
        {
            const auto &band = audioProcessor.bands[i];
            if (!band.active.load())
                continue;

            float ratio = std::log2(freq / band.frequency);
            float bandwidth = 1.0f / std::max(0.1f, band.q);
            float bell = std::exp(-0.5f * std::pow(ratio / (bandwidth * 0.5f), 2.0f));
            totalDb += band.gainDb * bell;
        }

        float y = dbToY(totalDb, bounds);
        if (firstPoint)
        {
            totalCurve.startNewSubPath(x, y);
            firstPoint = false;
        }
        else
        {
            totalCurve.lineTo(x, y);
        }
    }

    g.setColour(juce::Colour(0xffffd166));
    g.strokePath(totalCurve, juce::PathStrokeType(2.2f));

    // 3. Draw active draggable nodes on top
    for (int i = 0; i < ProQCloneAudioProcessor::numBands; ++i)
    {
        const auto &band = audioProcessor.bands[i];
        if (!band.active.load())
            continue;

        auto color = palette[i % palette.size()];
        float nodeX = freqToX(band.frequency, bounds);
        float nodeY = dbToY(band.gainDb, bounds);
        float radius = (selectedBand == i) ? 8.5f : 6.5f;

        if (selectedBand == i)
        {
            g.setColour(color.withAlpha(0.28f));
            g.fillEllipse(nodeX - 15.0f, nodeY - 15.0f, 30.0f, 30.0f);
        }

        g.setColour(color);
        g.fillEllipse(nodeX - radius, nodeY - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colours::black);
        g.setFont(10.0f);
        g.drawText(juce::String(i + 1), static_cast<int>(nodeX - 6), static_cast<int>(nodeY - 6), 12, 12, juce::Justification::centred);
    }
}

void ProQCloneAudioProcessorEditor::mouseDown(const juce::MouseEvent &e)
{
    auto bounds = getPlotBounds();
    draggedBand = -1;
    selectedBand = -1;

    for (int i = 0; i < ProQCloneAudioProcessor::numBands; ++i)
    {
        if (!audioProcessor.bands[i].active.load())
            continue;

        float nx = freqToX(audioProcessor.bands[i].frequency, bounds);
        float ny = dbToY(audioProcessor.bands[i].gainDb, bounds);
        if (e.position.getDistanceFrom({nx, ny}) < 14.0f)
        {
            draggedBand = i;
            selectedBand = i;
            break;
        }
    }
    repaint();
}

void ProQCloneAudioProcessorEditor::mouseDoubleClick(const juce::MouseEvent &e)
{
    auto bounds = getPlotBounds();
    if (!bounds.contains(e.position))
        return;

    // 1. Double-clicking an existing node deletes it
    for (int i = 0; i < ProQCloneAudioProcessor::numBands; ++i)
    {
        if (!audioProcessor.bands[i].active.load())
            continue;

        float nx = freqToX(audioProcessor.bands[i].frequency, bounds);
        float ny = dbToY(audioProcessor.bands[i].gainDb, bounds);
        if (e.position.getDistanceFrom({nx, ny}) < 14.0f)
        {
            audioProcessor.bands[i].active.store(false);
            audioProcessor.bands[i].gainDb = 0.0f;
            audioProcessor.bands[i].filter.reset();
            if (selectedBand == i)
                selectedBand = -1;
            if (draggedBand == i)
                draggedBand = -1;
            repaint();
            return;
        }
    }

    // 2. Double-clicking empty space creates a new node at cursor
    for (int i = 0; i < ProQCloneAudioProcessor::numBands; ++i)
    {
        if (!audioProcessor.bands[i].active.load())
        {
            auto &band = audioProcessor.bands[i];
            band.frequency = juce::jlimit(20.0f, 20000.0f, xToFreq(e.position.x, bounds));
            band.gainDb = juce::jlimit(-24.0f, 24.0f, yToDb(e.position.y, bounds));
            band.q = 1.0f;
            band.filter.reset();
            band.active.store(true);

            selectedBand = i;
            draggedBand = i;
            repaint();
            return;
        }
    }
}

void ProQCloneAudioProcessorEditor::mouseDrag(const juce::MouseEvent &e)
{
    if (draggedBand < 0)
        return;

    auto bounds = getPlotBounds();
    auto &band = audioProcessor.bands[draggedBand];

    band.frequency = juce::jlimit(20.0f, 20000.0f, xToFreq(e.position.x, bounds));
    band.gainDb = juce::jlimit(-24.0f, 24.0f, yToDb(e.position.y, bounds));
    repaint();
}

void ProQCloneAudioProcessorEditor::mouseUp(const juce::MouseEvent &)
{
    draggedBand = -1;
}

void ProQCloneAudioProcessorEditor::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &wheel)
{
    if (selectedBand < 0)
        return;

    // Scroll wheel adjusts Q factor just like Pro-Q 4
    auto &band = audioProcessor.bands[selectedBand];
    float factor = (wheel.deltaY > 0) ? 1.12f : 0.89f;
    band.q = juce::jlimit(0.1f, 18.0f, band.q * factor);
    repaint();
}

void ProQCloneAudioProcessorEditor::resized() {}

// --- Coordinate Conversion Math ---
float ProQCloneAudioProcessorEditor::freqToX(float freq, juce::Rectangle<float> bounds) const
{
    float norm = std::log10(freq / 20.0f) / std::log10(20000.0f / 20.0f);
    return bounds.getX() + norm * bounds.getWidth();
}

float ProQCloneAudioProcessorEditor::xToFreq(float x, juce::Rectangle<float> bounds) const
{
    float norm = juce::jlimit(0.0f, 1.0f, (x - bounds.getX()) / bounds.getWidth());
    return 20.0f * std::pow(1000.0f, norm);
}

float ProQCloneAudioProcessorEditor::dbToY(float db, juce::Rectangle<float> bounds) const
{
    return juce::jmap(db, -24.0f, 24.0f, bounds.getBottom(), bounds.getY());
}

float ProQCloneAudioProcessorEditor::yToDb(float y, juce::Rectangle<float> bounds) const
{
    return juce::jmap(y, bounds.getBottom(), bounds.getY(), -24.0f, 24.0f);
}
