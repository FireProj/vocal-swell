#pragma once

#include "PluginProcessor.h"

class VocalSwellEditor final : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    explicit VocalSwellEditor (VocalSwellProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void updateSwellPeaks();

    VocalSwellProcessor& processor;
    juce::TextButton recordButton, clearButton { "Clear" }, listenButton, loopButton { "Loop" }, dryButton { "Dry" };
    juce::Slider swellKnob { juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow };
    juce::SliderParameterAttachment swellAttachment;
    juce::Rectangle<int> waveArea, swellArea;
    bool dragStarted = false;
    std::array<float, VocalSwellProcessor::numBins> swellPeaks {};
};
