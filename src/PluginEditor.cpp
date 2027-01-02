#include "PluginEditor.h"

VocalSwellEditor::VocalSwellEditor (VocalSwellProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      swellAttachment (p.getSwellParameter(), swellKnob),
      mixAttachment (p.getMixParameter(), mixKnob),
      depthAttachment (p.getDepthParameter(), depthKnob),
      gateAttachment (p.getGateParameter(), [this] (float index)
      {
          gateButtons[(size_t) juce::roundToInt (index)].setToggleState (true, juce::dontSendNotification);
      })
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

    for (int i = 0; i < (int) gateButtons.size(); ++i)
    {
        auto& button = gateButtons[(size_t) i];
        button.setButtonText (processor.getGateParameter().choices[i]);
        button.setClickingTogglesState (true);
        button.setRadioGroupId (1);
        button.onClick = [this, i]
        {
            if (gateButtons[(size_t) i].getToggleState())
                gateAttachment.setValueAsCompleteGesture ((float) i);
        };
        addAndMakeVisible (button);
    }

    gateAttachment.sendInitialUpdate();

    swellKnob.setMouseDragSensitivity (120); // circa 40 pixel per scatto
    mixKnob.setMouseDragSensitivity (200);
    depthKnob.setMouseDragSensitivity (200);

    recordButton.setColour (juce::TextButton::buttonColourId, theme::accent);
    recordButton.setColour (juce::TextButton::textColourOffId, theme::background);

    for (auto* component : std::initializer_list<juce::Component*> { &swellKnob, &mixKnob, &depthKnob, &recordButton,
                                                                     &clearButton, &listenButton, &loopButton, &dryButton })
        addAndMakeVisible (component);

    setSize (720, 600);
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
    else if (listening)
    {
        repaint (processor.isPlayingDry() ? waveArea : swellArea); // cursore di riproduzione
    }

    wasRecording = recording;
    wasListening = listening;

    listenButton.setEnabled (! recording && processor.hasSwell());
    dryButton.setEnabled (! listening);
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

// Forma d'onda specchiata e piena, dai picchi
template <typename PeakAt>
static juce::Path wavePath (juce::Rectangle<float> area, PeakAt&& peakAt)
{
    constexpr int bins = VocalSwellProcessor::numBins;
    const auto point = [&] (int i, float direction)
    {
        const float height = juce::jmax (0.7f, juce::jmin (1.0f, peakAt (i)) * area.getHeight() * 0.5f);
        return juce::Point<float> (area.getX() + area.getWidth() * (float) i / (float) (bins - 1),
                                   area.getCentreY() + direction * height);
    };

    juce::Path path;
    path.startNewSubPath (point (0, -1.0f));

    for (int i = 1; i < bins; ++i)
        path.lineTo (point (i, -1.0f));

    for (int i = bins; --i >= 0;)
        path.lineTo (point (i, 1.0f));

    path.closeSubPath();
    return path;
}

void VocalSwellEditor::drawBackground()
{
    background = juce::Image (juce::Image::RGB, getWidth() * 2, getHeight() * 2, false);
    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (2.0f));

    const auto bounds = getLocalBounds().toFloat();
    g.setGradientFill ({ theme::card, bounds.getCentreX(), 0.0f,
                         theme::background, bounds.getCentreX(), bounds.getHeight() * 0.55f, false });
    g.fillAll();

    // Grana leggera, sempre uguale
    juce::Random random (1);
    g.setColour (theme::text.withAlpha (0.03f));

    for (int i = getWidth() * getHeight() / 10; --i >= 0;)
        g.fillRect (random.nextFloat() * bounds.getWidth(), random.nextFloat() * bounds.getHeight(), 1.0f, 1.0f);

    // Testata
    g.setColour (theme::accent);
    g.fillRect (24, 20, 6, 36);
    g.setColour (theme::text);
    g.setFont (lookAndFeel.display (36.0f));
    g.drawText ("VOCAL SWELL", 42, 18, 320, 40, juce::Justification::centredLeft);

    for (auto area : { swellArea, waveArea })
    {
        g.setColour (theme::input);
        g.fillRect (area);
        g.setColour (theme::border);
        g.drawRect (area);
    }

    // Angoli dorati sul riquadro principale
    const auto frame = swellArea.toFloat().expanded (4.0f);
    g.setColour (theme::gold);

    for (auto corner : { frame.getTopLeft(), frame.getTopRight(), frame.getBottomLeft(), frame.getBottomRight() })
    {
        const float dx = corner.x < frame.getCentreX() ? 18.0f : -18.0f;
        const float dy = corner.y < frame.getCentreY() ? 18.0f : -18.0f;
        g.drawLine ({ corner, corner.translated (dx, 0.0f) }, 2.0f);
        g.drawLine ({ corner, corner.translated (0.0f, dy) }, 2.0f);
    }

    g.setColour (theme::textMuted);
    g.setFont (lookAndFeel.display (15.0f));

    for (auto [knob, name] : { std::pair { &swellKnob, "SWELL" }, { &mixKnob, "MIX" }, { &depthKnob, "GATE DEPTH" } })
        g.drawText (name, knob->getBounds().withY (knob->getBottom()).withHeight (20), juce::Justification::centred);
}

void VocalSwellEditor::paintSwell (juce::Graphics& g)
{
    const auto area = swellArea.toFloat().reduced (14.0f, 30.0f);

    g.setFont (lookAndFeel.mono (11.0f));
    g.setColour (theme::text);
    g.drawText ("SWELL " + juce::String (processor.getSwellSeconds(), 2) + " S",
                swellArea.reduced (12, 8), juce::Justification::topLeft);

    if (! processor.hasSwell())
    {
        g.setColour (theme::textMuted);
        g.setFont (lookAndFeel.display (20.0f));
        g.drawText (processor.isRecording() ? "IN ASCOLTO..." : "PREMI RECORD E FAI SUONARE LA FRASE",
                    swellArea, juce::Justification::centred);
        return;
    }

    // Griglia sui quarti, contata all'indietro dall'attacco della voce
    const double quarters = processor.getSwellSeconds() * processor.getBpm() / 60.0;
    g.setColour (theme::border.withAlpha (0.7f));

    for (int i = 1; i < juce::roundToInt (quarters); ++i)
        g.fillRect (area.getRight() - area.getWidth() * (float) (i / quarters), (float) swellArea.getY() + 1.0f,
                    1.0f, (float) swellArea.getHeight() - 2.0f);

    const auto path = wavePath (area, [this] (int i) { return std::pow (swellPeaks[(size_t) i], 0.6f); });
    const bool playing = processor.isListening() && ! processor.isPlayingDry();

    g.setGradientFill ({ theme::accent.withAlpha (0.35f), area.getX(), 0.0f,
                         theme::accentHover, area.getRight(), 0.0f, false });
    g.fillPath (path);
    g.setColour (theme::accent.withAlpha (0.25f));
    g.strokePath (path, juce::PathStrokeType (3.5f));

    // Linea dell'attacco: qui comincia la voce
    g.setColour (theme::gold);
    g.fillRect (area.getRight(), (float) swellArea.getY() + 24.0f, 2.0f, (float) swellArea.getHeight() - 48.0f);
    g.setColour (theme::textMuted);
    g.drawText ("CLIC PER ASCOLTARE  /  TRASCINA NELLA PLAYLIST",
                swellArea.reduced (12, 8), juce::Justification::bottomLeft);
    g.drawText ("ATTACCO VOCE", swellArea.reduced (12, 8), juce::Justification::topRight);

    if (playing)
    {
        const float x = area.getX() + area.getWidth() * processor.getPlayRatio();

        {
            const juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (juce::Rectangle<float> (area.getX(), area.getY(), x - area.getX(), area.getHeight())
                                    .getSmallestIntegerContainer());
            g.setColour (theme::text);
            g.fillPath (path);
        }

        g.setColour (theme::text);
        g.fillRect (x, (float) swellArea.getY() + 1.0f, 2.0f, (float) swellArea.getHeight() - 2.0f);
    }
}

void VocalSwellEditor::paintVoice (juce::Graphics& g)
{
    const auto area = waveArea.toFloat().reduced (14.0f, 8.0f);
    const float fill = processor.getFillRatio();

    g.setColour (theme::textMuted);
    g.fillPath (wavePath (area, [this] (int i) { return processor.getPeak (i); }));

    g.setColour (processor.isRecording() ? theme::accent : theme::text);
    g.setFont (lookAndFeel.mono (11.0f));
    g.drawText ("VOCE " + juce::String (fill * VocalSwellProcessor::maxSeconds, 1) + " S",
                waveArea.reduced (12, 6), juce::Justification::topLeft);

    if (processor.isRecording())
    {
        g.setColour (theme::accent);
        g.drawRect (waveArea, 2);
    }
    else if (processor.isListening() && processor.isPlayingDry())
    {
        g.setColour (theme::text);
        g.fillRect (area.getX() + area.getWidth() * fill * processor.getPlayRatio(),
                    (float) waveArea.getY() + 1.0f, 2.0f, (float) waveArea.getHeight() - 2.0f);
    }
}

void VocalSwellEditor::paint (juce::Graphics& g)
{
    g.drawImage (background, getLocalBounds().toFloat());

    g.setColour (theme::textMuted);
    g.setFont (lookAndFeel.mono (12.0f));
    g.drawText ("REVERSE REVERB  /  " + juce::String (processor.getBpm(), 0) + " BPM",
                getWidth() - 324, 18, 300, 40, juce::Justification::centredRight);

    paintSwell (g);
    paintVoice (g);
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
    area.removeFromTop (48);                     // testata

    auto buttons = area.removeFromBottom (40);
    area.removeFromBottom (14);
    auto controls = area.removeFromBottom (180);
    area.removeFromBottom (12);

    waveArea = area.removeFromBottom (60);
    area.removeFromBottom (10);
    swellArea = area.reduced (4);
    waveArea = waveArea.reduced (4, 0);

    // Swell grande al centro, Depth (con i tempi del Gate sotto) a sinistra, Mix a destra
    swellKnob.setBounds (controls.withSizeKeepingCentre (168, 180).withTrimmedBottom (20));
    const auto side = controls.withSizeKeepingCentre (112, 180).withTrimmedTop (10).withHeight (112);
    depthKnob.setBounds (side.translated (-210, 0));
    mixKnob.setBounds (side.translated (210, 0));

    auto segments = juce::Rectangle<int> (132, 30).withCentre ({ depthKnob.getBounds().getCentreX(),
                                                                controls.getBottom() - 16 });

    for (auto& button : gateButtons)
        button.setBounds (segments.removeFromLeft (44));

    for (auto [button, width] : { std::pair { &recordButton, 180 }, { &clearButton, 100 }, { &listenButton, 180 },
                                  { &loopButton, 90 }, { &dryButton, 90 } })
    {
        button->setBounds (buttons.removeFromLeft (width));
        buttons.removeFromLeft (8);
    }

    drawBackground();
}
