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
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void updateSwellPeaks();

    VocalSwellProcessor& processor;
    juce::TextButton recordButton, clearButton { "Clear" }, listenButton, loopButton { "Loop" }, dryButton { "Dry" };
    struct Knob : juce::Slider
    {
        Knob() : juce::Slider (juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow) {}
    };

    Knob swellKnob, mixKnob, gateKnob, depthKnob;
    juce::SliderParameterAttachment swellAttachment, mixAttachment, gateAttachment, depthAttachment;
    juce::Rectangle<int> waveArea, swellArea;
    bool dragStarted = false;
    int shownGate = -1;
    float shownDepth = -1.0f;
    std::array<float, VocalSwellProcessor::numBins> swellPeaks {};
};
