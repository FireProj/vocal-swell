#pragma once

#include "PluginProcessor.h"

class VocalSwellEditor final : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    explicit VocalSwellEditor (VocalSwellProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateSwellPeaks();

    VocalSwellProcessor& processor;
    juce::TextButton recordButton, clearButton { "Clear" }, listenButton;
    juce::Slider swellKnob { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::SliderParameterAttachment swellAttachment;
    juce::Rectangle<int> waveArea, swellArea;
    std::array<float, VocalSwellProcessor::numBins> swellPeaks {};
};
