#include "PluginEditor.h"

VocalSwellEditor::VocalSwellEditor (VocalSwellProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      swellAttachment (p.getSwellParameter(), swellKnob),
      mixAttachment (p.getMixParameter(), mixKnob),
      gateAttachment (p.getGateParameter(), gateKnob),
      depthAttachment (p.getDepthParameter(), depthKnob)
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

    loopButton.setClickingTogglesState (true);
    loopButton.setToggleState (processor.isLooping(), juce::dontSendNotification);
    loopButton.onClick = [this] { processor.setLooping (loopButton.getToggleState()); };

    dryButton.setClickingTogglesState (true);
    dryButton.setToggleState (processor.isDry(), juce::dontSendNotification);
    dryButton.onClick = [this] { processor.setDry (dryButton.getToggleState()); };

    for (auto* button : { &loopButton, &dryButton })
        button->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2e7d76));

    swellKnob.setMouseDragSensitivity (120); // circa 40 pixel per scatto
    gateKnob.setMouseDragSensitivity (80);
    mixKnob.setMouseDragSensitivity (200);
    depthKnob.setMouseDragSensitivity (200);

    addAndMakeVisible (loopButton);
    addAndMakeVisible (dryButton);
    addAndMakeVisible (listenButton);
    for (auto* knob : { &swellKnob, &mixKnob, &gateKnob, &depthKnob })
        addAndMakeVisible (knob);

    addAndMakeVisible (recordButton);
    addAndMakeVisible (clearButton);

    setSize (520, 420);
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

    const bool rendered = processor.updateSwell();
    const int gate = processor.getGateParameter().getIndex();
    const float depth = processor.getDepthParameter().get();

    if (rendered || gate != shownGate || ! juce::exactlyEqual (depth, shownDepth))
    {
        shownGate = gate;
        shownDepth = depth;
        updateSwellPeaks();
    }

    listenButton.setEnabled (! recording && processor.hasSwell());
    dryButton.setEnabled (! processor.isListening());
    repaint();
}

void VocalSwellEditor::updateSwellPeaks()
{
    const auto swell = processor.getGatedSwell();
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

    if (processor.hasSwell())
        g.drawText ("Clic per ascoltare, trascina nella playlist",
                    swellArea.reduced (8), juce::Justification::bottomLeft);

    for (auto [knob, name] : { std::pair { &swellKnob, "Swell" }, { &mixKnob, "Mix" },
                               { &gateKnob, "Gate" }, { &depthKnob, "Depth" } })
        g.drawText (name, knob->getBounds().translated (0, -18).withHeight (18), juce::Justification::centred);
}

void VocalSwellEditor::mouseDown (const juce::MouseEvent&)
{
    dragStarted = false;
}

void VocalSwellEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (dragStarted || event.getDistanceFromDragStart() < 8
        || ! swellArea.contains (event.getMouseDownPosition()))
        return;

    dragStarted = true;

    const auto file = processor.exportSwell (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                                 .getChildFile ("Vocal Swell"));

    if (file.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
}

void VocalSwellEditor::mouseUp (const juce::MouseEvent& event)
{
    // Un clic senza trascinamento sullo swell equivale a Listen
    if (dragStarted || event.getDistanceFromDragStart() >= 8
        || ! swellArea.contains (event.getMouseDownPosition()))
        return;

    processor.toggleListen();
    timerCallback();
}

void VocalSwellEditor::resized()
{
    auto area = getLocalBounds().reduced (12);
    auto buttons = area.removeFromBottom (32);
    area.removeFromBottom (8);
    auto knobs = area.removeFromBottom (100);
    const int knobWidth = knobs.getWidth() / 4;

    for (auto* knob : { &swellKnob, &mixKnob, &gateKnob, &depthKnob })
        knob->setBounds (knobs.removeFromLeft (knobWidth).withTrimmedTop (18));


    for (auto [button, width] : { std::pair { &recordButton, 90 }, { &clearButton, 60 }, { &listenButton, 90 },
                                  { &loopButton, 60 }, { &dryButton, 60 } })
    {
        button->setBounds (buttons.removeFromLeft (width));
        buttons.removeFromLeft (6);
    }

    area.removeFromBottom (12);
    waveArea = area.removeFromTop ((area.getHeight() - 8) / 2);
    area.removeFromTop (8);
    swellArea = area;
}
