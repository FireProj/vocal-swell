#include "PluginEditor.h"

VocalSwellEditor::VocalSwellEditor (VocalSwellProcessor& p)
    : AudioProcessorEditor (p), processor (p)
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

    addAndMakeVisible (recordButton);
    addAndMakeVisible (clearButton);

    setSize (520, 240);
    timerCallback();
    startTimerHz (30);
}

void VocalSwellEditor::timerCallback()
{
    const bool recording = processor.isRecording();
    recordButton.setButtonText (recording ? "Stop" : "Record");
    recordButton.setColour (juce::TextButton::buttonColourId,
                            juce::Colour (recording ? 0xffc0392b : 0xff2d3340));
    repaint (waveArea);
}

void VocalSwellEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff15181f));
    g.setColour (juce::Colour (0xff0d0f14));
    g.fillRect (waveArea);

    const auto area = waveArea.toFloat();
    const float binWidth = area.getWidth() / (float) VocalSwellProcessor::numBins;

    g.setColour (juce::Colour (0xff5ad1c8));

    for (int i = 0; i < VocalSwellProcessor::numBins; ++i)
    {
        const float height = juce::jmin (1.0f, processor.getPeak (i)) * area.getHeight();
        g.fillRect (area.getX() + (float) i * binWidth, area.getCentreY() - height * 0.5f,
                    binWidth, juce::jmax (1.0f, height));
    }

    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.drawText (juce::String (processor.getFillRatio() * VocalSwellProcessor::maxSeconds, 1) + " s",
                waveArea.reduced (8), juce::Justification::topRight);
}

void VocalSwellEditor::resized()
{
    auto area = getLocalBounds().reduced (12);
    auto buttons = area.removeFromBottom (32);

    recordButton.setBounds (buttons.removeFromLeft (120));
    buttons.removeFromLeft (8);
    clearButton.setBounds (buttons.removeFromLeft (90));

    area.removeFromBottom (12);
    waveArea = area;
}
