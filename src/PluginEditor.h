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

    VocalSwellProcessor& processor;
    juce::TextButton recordButton, clearButton { "Clear" };
    juce::Rectangle<int> waveArea;
};
