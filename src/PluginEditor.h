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
    void paintSwell (juce::Graphics&);
    void paintVoice (juce::Graphics&);

    struct Knob : juce::Slider
    {
        Knob() : juce::Slider (juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox) {}
    };

    VocalSwellProcessor& processor;
    PluginLookAndFeel lookAndFeel;
    juce::Image background;                      // disegnato una volta sola, a 2x
    juce::TextButton recordButton, clearButton { "Clear" }, listenButton, loopButton { "Loop" }, dryButton { "Dry" };
    std::array<juce::TextButton, 3> gateButtons;
    Knob swellKnob, mixKnob, depthKnob;
    juce::SliderParameterAttachment swellAttachment, mixAttachment, depthAttachment;
    juce::ParameterAttachment gateAttachment;
    juce::Rectangle<int> swellArea, waveArea;
    bool dragStarted = false;
    int shownGate = -1;
    float shownDepth = -1.0f;
    bool wasRecording = false, wasListening = false;
    std::array<float, VocalSwellProcessor::numBins> swellPeaks {};
};
