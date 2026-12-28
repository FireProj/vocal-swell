#include "PluginEditor.h"

VocalSwellEditor::VocalSwellEditor (VocalSwellProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      swellAttachment (p.getSwellParameter(), swellKnob),
      mixAttachment (p.getMixParameter(), mixKnob),
      gateAttachment (p.getGateParameter(), gateKnob),
      depthAttachment (p.getDepthParameter(), depthKnob)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);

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

    swellKnob.setMouseDragSensitivity (120); // circa 40 pixel per scatto
    gateKnob.setMouseDragSensitivity (80);
    mixKnob.setMouseDragSensitivity (200);
    depthKnob.setMouseDragSensitivity (200);

    addAndMakeVisible (loopButton);
    addAndMakeVisible (dryButton);
    addAndMakeVisible (listenButton);
    for (auto* knob : { &swellKnob, &mixKnob, &gateKnob, &depthKnob })
    {
        knob->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (knob);
    }

    addAndMakeVisible (recordButton);
    addAndMakeVisible (clearButton);

    setSize (560, 520);
    timerCallback();
    startTimerHz (30);
}

void VocalSwellEditor::timerCallback()
{
    const bool recording = processor.isRecording();
    recordButton.setButtonText (recording ? "Stop" : "Record");
    recordButton.setColour (juce::TextButton::buttonColourId, recording ? amaro::berry : amaro::parchment);
    recordButton.setColour (juce::TextButton::textColourOffId, recording ? amaro::parchment : amaro::ink);
    listenButton.setButtonText (processor.isListening() ? "Stop listen" : "Listen");

    const bool rendered = processor.updateSwell();
    const int gate = processor.getGateParameter().getIndex();
    const float depth = processor.getDepthParameter().get();

    // Si ridisegna solo quando qualcosa cambia
    if (rendered || recording != wasRecording || gate != shownGate || ! juce::exactlyEqual (depth, shownDepth))
    {
        shownGate = gate;
        shownDepth = depth;
        updateSwellPeaks();
        repaint();
    }
    else if (recording)
    {
        repaint (waveArea);
    }

    wasRecording = recording;

    listenButton.setEnabled (! recording && processor.hasSwell());
    dryButton.setEnabled (! processor.isListening());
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

// Rametto con foglie e bacche, dal punto "base" verso destra (o sinistra con direction = -1)
static void drawSprig (juce::Graphics& g, juce::Point<float> base, float direction)
{
    g.setColour (amaro::gold);
    g.drawLine ({ base, base.translated (direction * 92.0f, 0.0f) }, 1.5f);

    for (int i = 0; i < 4; ++i)
    {
        for (float side : { -1.0f, 1.0f })
        {
            juce::Path leaf;
            leaf.addEllipse (0.0f, -3.5f, 18.0f, 7.0f);
            g.fillPath (leaf, juce::AffineTransform::rotation (side * 0.6f)
                                  .scaled (direction, 1.0f)
                                  .translated (base.translated (direction * (float) (10 + i * 20), 0.0f)));
        }
    }

    for (float offset : { -5.0f, 0.0f, 5.0f })
        g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f)
                           .withCentre (base.translated (direction * (juce::exactlyEqual (offset, 0.0f) ? 100.0f : 95.0f), offset)));
}

void VocalSwellEditor::drawBackground()
{
    background = juce::Image (juce::Image::RGB, getWidth(), getHeight(), false);
    juce::Graphics g (background);
    const auto bounds = getLocalBounds().toFloat();

    g.setGradientFill ({ amaro::wineLight, bounds.getCentreX(), 0.0f,
                         amaro::wineDark, bounds.getCentreX(), bounds.getBottom(), false });
    g.fillAll();

    // Doppia cornice da etichetta
    g.setColour (amaro::gold);
    g.drawRoundedRectangle (bounds.reduced (6.0f), 10.0f, 2.5f);
    g.drawRoundedRectangle (bounds.reduced (11.0f), 7.0f, 0.8f);

    g.setFont (amaro::serif (34.0f, juce::Font::bold));
    g.drawText ("Vocal Swell", 0, 16, getWidth(), 40, juce::Justification::centred);
    g.setFont (amaro::serif (13.0f, juce::Font::italic));
    g.setColour (amaro::parchment);
    g.drawText ("riverbero d'erbe al contrario", 0, 54, getWidth(), 18, juce::Justification::centred);

    drawSprig (g, { 24.0f, 40.0f }, 1.0f);
    drawSprig (g, { bounds.getRight() - 24.0f, 40.0f }, -1.0f);

    for (auto area : { waveArea, swellArea })
    {
        g.setColour (amaro::parchment);
        g.fillRoundedRectangle (area.toFloat().expanded (4.0f), 5.0f);
        g.setColour (amaro::gold);
        g.drawRoundedRectangle (area.toFloat().expanded (4.0f), 5.0f, 2.0f);
    }

    g.setColour (amaro::gold);
    g.setFont (amaro::serif (14.0f, juce::Font::bold));

    for (auto [knob, name] : { std::pair { &swellKnob, "SWELL" }, { &mixKnob, "MIX" },
                               { &gateKnob, "GATE" }, { &depthKnob, "DEPTH" } })
        g.drawText (name, knob->getBounds().translated (0, -18).withHeight (18), juce::Justification::centred);
}

void VocalSwellEditor::paint (juce::Graphics& g)
{
    g.drawImageAt (background, 0, 0);

    const auto drawWave = [&g] (juce::Rectangle<int> bounds, juce::Colour colour, auto&& peakAt)
    {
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

    drawWave (waveArea, amaro::herb, [this] (int i) { return processor.getPeak (i); });
    drawWave (swellArea, amaro::berry, [this] (int i) { return swellPeaks[(size_t) i]; });

    g.setColour (amaro::ink);
    g.setFont (amaro::serif (14.0f, juce::Font::italic));
    g.drawText ("Voce " + juce::String (processor.getFillRatio() * VocalSwellProcessor::maxSeconds, 1) + " s",
                waveArea.reduced (6, 2), juce::Justification::topLeft);
    g.drawText ("Swell " + juce::String (processor.getSwellSeconds(), 2) + " s",
                swellArea.reduced (6, 2), juce::Justification::topLeft);

    if (processor.hasSwell())
        g.drawText ("Clic per ascoltare, trascina nella playlist",
                    swellArea.reduced (6, 2), juce::Justification::bottomLeft);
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
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (58);                     // titolo

    auto buttons = area.removeFromBottom (34);
    area.removeFromBottom (10);
    auto knobs = area.removeFromBottom (108);
    const int knobWidth = knobs.getWidth() / 4;

    for (auto* knob : { &swellKnob, &mixKnob, &gateKnob, &depthKnob })
        knob->setBounds (knobs.removeFromLeft (knobWidth).withTrimmedTop (18));

    for (auto [button, width] : { std::pair { &recordButton, 112 }, { &clearButton, 90 }, { &listenButton, 126 },
                                  { &loopButton, 80 }, { &dryButton, 80 } })
    {
        button->setBounds (buttons.removeFromLeft (width));
        buttons.removeFromLeft (6);
    }

    area.removeFromBottom (10);
    area = area.reduced (4);
    waveArea = area.removeFromTop ((area.getHeight() - 14) / 2);
    area.removeFromTop (14);
    swellArea = area;

    drawBackground();
}
