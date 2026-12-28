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

    recordButton.setColour (juce::TextButton::buttonColourId, theme::accent);
    recordButton.setColour (juce::TextButton::textColourOffId, theme::background);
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
    const bool listening = processor.isListening();
    listenButton.setButtonText (listening ? "Stop listen" : "Listen");
    listenButton.setToggleState (listening, juce::dontSendNotification);

    const bool rendered = processor.updateSwell();
    const int gate = processor.getGateParameter().getIndex();
    const float depth = processor.getDepthParameter().get();

    // Si ridisegna solo quando qualcosa cambia
    if (rendered || recording != wasRecording || listening != wasListening || gate != shownGate || ! juce::exactlyEqual (depth, shownDepth))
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
    wasListening = listening;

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

void VocalSwellEditor::drawBackground()
{
    background = juce::Image (juce::Image::RGB, getWidth(), getHeight(), false);
    juce::Graphics g (background);
    g.fillAll (theme::background);

    // Grana leggera, sempre uguale
    juce::Random random (1);
    g.setColour (theme::text.withAlpha (0.03f));

    for (int i = getWidth() * getHeight() / 12; --i >= 0;)
        g.fillRect (random.nextInt (getWidth()), random.nextInt (getHeight()), 1, 1);

    g.setColour (theme::text);
    g.setFont (lookAndFeel.display (32.0f));
    g.drawText ("VOCAL SWELL", 24, 16, 300, 40, juce::Justification::centredLeft);
    g.setColour (theme::textMuted);
    g.setFont (lookAndFeel.mono (11.0f));
    g.drawText ("REVERSE REVERB", getWidth() - 224, 16, 200, 40, juce::Justification::centredRight);
    g.setColour (theme::gold.withAlpha (0.3f));
    g.fillRect (24, 62, getWidth() - 48, 1);

    const auto drawCard = [&g] (juce::Rectangle<int> area)
    {
        g.setColour (theme::card);
        g.fillRoundedRectangle (area.toFloat(), theme::radius);
        g.setColour (theme::border);
        g.drawRoundedRectangle (area.toFloat().reduced (0.5f), theme::radius, 1.0f);
    };

    for (auto area : { waveArea, swellArea })
    {
        drawCard (area);
        g.setColour (theme::input);
        g.fillRect (area.reduced (8).withTrimmedTop (16));
    }

    g.setFont (lookAndFeel.display (14.0f));

    for (auto [knob, name] : { std::pair { &swellKnob, "SWELL" }, { &mixKnob, "MIX" },
                               { &gateKnob, "GATE" }, { &depthKnob, "DEPTH" } })
    {
        const auto area = knob->getBounds().withTop (knob->getY() - 22).expanded (-3, 3);
        drawCard (area);
        g.setColour (theme::textMuted);
        g.drawText (name, area.withHeight (24), juce::Justification::centred);
    }
}

void VocalSwellEditor::paint (juce::Graphics& g)
{
    g.drawImageAt (background, 0, 0);

    const auto drawPanel = [&g, this] (juce::Rectangle<int> panel, const juce::String& title,
                                       juce::Colour colour, bool active, auto&& peakAt)
    {
        const auto area = panel.reduced (8).withTrimmedTop (16).toFloat();
        const float binWidth = area.getWidth() / (float) VocalSwellProcessor::numBins;
        g.setColour (colour);

        for (int i = 0; i < VocalSwellProcessor::numBins; ++i)
        {
            const float height = juce::jmin (1.0f, peakAt (i)) * area.getHeight();
            g.fillRect (area.getX() + (float) i * binWidth, area.getCentreY() - height * 0.5f,
                        binWidth, juce::jmax (1.0f, height));
        }

        g.setColour (theme::text);
        g.setFont (lookAndFeel.mono (11.0f));
        g.drawText (title, panel.reduced (8, 4), juce::Justification::topLeft);

        // Linea arancione sul pannello attivo
        if (active)
        {
            g.setColour (theme::accent);
            g.fillRect (panel.withHeight (2));
        }
    };

    drawPanel (waveArea,
               "VOCE " + juce::String (processor.getFillRatio() * VocalSwellProcessor::maxSeconds, 1) + " S",
               theme::textMuted, processor.isRecording(), [this] (int i) { return processor.getPeak (i); });
    drawPanel (swellArea, "SWELL " + juce::String (processor.getSwellSeconds(), 2) + " S",
               theme::accent, processor.isListening(), [this] (int i) { return swellPeaks[(size_t) i]; });

    if (processor.hasSwell())
    {
        g.setColour (theme::textMuted);
        g.setFont (lookAndFeel.body (11.0f));
        g.drawText ("Clic per ascoltare, trascina nella playlist",
                    swellArea.reduced (8, 4), juce::Justification::topRight);
    }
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
    area.removeFromTop (50);                     // titolo

    auto buttons = area.removeFromBottom (34);
    area.removeFromBottom (10);
    auto knobs = area.removeFromBottom (122).expanded (3, 0);
    const int knobWidth = knobs.getWidth() / 4;

    for (auto* knob : { &swellKnob, &mixKnob, &gateKnob, &depthKnob })
        knob->setBounds (knobs.removeFromLeft (knobWidth).withTrimmedTop (22).withTrimmedBottom (4));

    for (auto [button, width] : { std::pair { &recordButton, 112 }, { &clearButton, 90 }, { &listenButton, 126 },
                                  { &loopButton, 80 }, { &dryButton, 80 } })
    {
        button->setBounds (buttons.removeFromLeft (width));
        buttons.removeFromLeft (6);
    }

    area.removeFromBottom (10);
    waveArea = area.removeFromTop ((area.getHeight() - 10) / 2);
    area.removeFromTop (10);
    swellArea = area;

    drawBackground();
}
