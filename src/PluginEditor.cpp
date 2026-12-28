#include "PluginEditor.h"

VocalSwellEditor::VocalSwellEditor (VocalSwellProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      swellAttachment (p.getSwellParameter(), swellKnob)
{
    recordButton.onClick = [this]
    {
        if (processor.isRecording())
            processor.stopRecording();
        else
            processor.startRecording();

        timerCallback();
    };

    clearButton.onClick = [this]
    {
        processor.clearCapture();
        timerCallback();
    };

    listenButton.onClick = [this]
    {
        processor.toggleListen();
        timerCallback();
    };

    addAndMakeVisible (listenButton);
    addAndMakeVisible (swellKnob);
    addAndMakeVisible (recordButton);
    addAndMakeVisible (clearButton);

    setSize (520, 360);
    updateSwellPeaks();
    timerCallback();
    startTimerHz (30);
}

void VocalSwellEditor::timerCallback()
{
    const bool recording = processor.isRecording();
    recordButton.setButtonText (recording ? "Stop" : "Record");
    recordButton.setColour (juce::TextButton::buttonColourId,
                            juce::Colour (recording ? 0xffc0392b : 0xff2d3340));
    listenButton.setButtonText (processor.isListening() ? "Stop listen" : "Listen");

    if (processor.updateSwell())
        updateSwellPeaks();

    listenButton.setEnabled (! recording && processor.getSwell().getNumSamples() > 0);
    repaint();
}

void VocalSwellEditor::updateSwellPeaks()
{
    const auto& swell = processor.getSwell();
    const int length = swell.getNumSamples();

    for (int i = 0; i < VocalSwellProcessor::numBins; ++i)
    {
        const int start = (int) ((juce::int64) length * i / VocalSwellProcessor::numBins);
        const int end = (int) ((juce::int64) length * (i + 1) / VocalSwellProcessor::numBins);
        swellPeaks[(size_t) i] = length > 0 ? swell.getMagnitude (start, end - start) : 0.0f;
    }
}

void VocalSwellEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff15181f));

    const auto drawWave = [&g] (juce::Rectangle<int> bounds, juce::Colour colour, auto&& peakAt)
    {
        g.setColour (juce::Colour (0xff0d0f14));
        g.fillRect (bounds);

        const auto area = bounds.toFloat();
        const float binWidth = area.getWidth() / (float) VocalSwellProcessor::numBins;
        g.setColour (colour);

        for (int i = 0; i < VocalSwellProcessor::numBins; ++i)
        {
            const float height = juce::jmin (1.0f, peakAt (i)) * area.getHeight();
            g.fillRect (area.getX() + (float) i * binWidth, area.getCentreY() - height * 0.5f,
                        binWidth, juce::jmax (1.0f, height));
        }
    };

    drawWave (waveArea, juce::Colour (0xff5ad1c8), [this] (int i) { return processor.getPeak (i); });
    drawWave (swellArea, juce::Colour (0xffb48cf2), [this] (int i) { return swellPeaks[(size_t) i]; });

    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.drawText ("Voce " + juce::String (processor.getFillRatio() * VocalSwellProcessor::maxSeconds, 1) + " s",
                waveArea.reduced (8), juce::Justification::topLeft);
    g.drawText ("Swell " + juce::String (processor.getSwellSeconds(), 2) + " s",
                swellArea.reduced (8), juce::Justification::topLeft);
}

void VocalSwellEditor::resized()
{
    auto area = getLocalBounds().reduced (12);
    auto controls = area.removeFromBottom (110);

    swellKnob.setBounds (controls.removeFromRight (110));
    auto buttons = controls.removeFromBottom (32);
    recordButton.setBounds (buttons.removeFromLeft (120));
    buttons.removeFromLeft (8);
    clearButton.setBounds (buttons.removeFromLeft (90));
    buttons.removeFromLeft (8);
    listenButton.setBounds (buttons.removeFromLeft (120));

    area.removeFromBottom (12);
    waveArea = area.removeFromTop ((area.getHeight() - 8) / 2);
    area.removeFromTop (8);
    swellArea = area;
}
