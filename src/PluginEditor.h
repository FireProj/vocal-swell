#pragma once

#include "PluginLookAndFeel.h"
#include "PluginProcessor.h"

class VocalSwellEditor final : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    explicit VocalSwellEditor (VocalSwellProcessor&);
    ~VocalSwellEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void updateSwellPeaks();
    void drawBackground();

    VocalSwellProcessor& processor;
    PluginLookAndFeel lookAndFeel;
    juce::Image background;                      // disegnato una volta sola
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
    bool wasRecording = false, wasListening = false;
    std::array<float, VocalSwellProcessor::numBins> swellPeaks {};
};
