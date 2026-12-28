#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// Stile "etichetta di un vecchio amaro d'erbe": tutto disegnato in codice, nessuna immagine.
namespace amaro
{
    const juce::Colour wineLight { 0xff4a1a22 }, wineDark { 0xff17070a }, parchment { 0xffeadfc0 },
                       gold { 0xffc9a24b }, ink { 0xff3a1d14 }, herb { 0xff566b34 }, berry { 0xff7a1f2b };

    inline juce::Font serif (float height, int style = juce::Font::plain)
    {
        return juce::Font (juce::FontOptions ("Georgia", height, style));
    }
}

class AmaroLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    AmaroLookAndFeel()
    {
        setColour (juce::TextButton::buttonColourId, amaro::parchment);
        setColour (juce::TextButton::buttonOnColourId, amaro::gold);
        setColour (juce::TextButton::textColourOffId, amaro::ink);
        setColour (juce::TextButton::textColourOnId, amaro::ink);
        setColour (juce::Slider::textBoxTextColourId, amaro::parchment);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return amaro::serif (15.0f, juce::Font::bold); }
    juce::Font getLabelFont (juce::Label&) override { return amaro::serif (15.0f); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& colour,
                               bool over, bool down) override
    {
        const auto area = button.getLocalBounds().toFloat().reduced (1.0f);
        const float alpha = button.isEnabled() ? 1.0f : 0.4f;
        const auto fill = down ? colour.darker (0.2f) : over ? colour.brighter (0.15f) : colour;

        g.setColour (fill.withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (area, 5.0f);
        g.setColour (amaro::gold.withAlpha (alpha));
        g.drawRoundedRectangle (area, 5.0f, 2.0f);
        g.setColour (amaro::ink.withAlpha (0.5f * alpha));
        g.drawRoundedRectangle (area.reduced (3.0f), 3.0f, 0.8f);
    }

    // Manopola a forma di tappo zigrinato
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider&) override
    {
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
        const auto centre = area.getCentre();
        const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.0f;

        juce::Path cap;
        cap.addStar (centre, 28, radius * 0.9f, radius);
        g.setColour (amaro::gold);
        g.fillPath (cap);

        const auto face = juce::Rectangle<float> (radius * 1.6f, radius * 1.6f).withCentre (centre);
        g.setGradientFill ({ amaro::wineLight.brighter (0.2f), centre.x, face.getY(),
                             amaro::wineDark, centre.x, face.getBottom(), false });
        g.fillEllipse (face);
        g.setColour (amaro::parchment.withAlpha (0.5f));
        g.drawEllipse (face.reduced (3.0f), 1.0f);

        const float angle = startAngle + position * (endAngle - startAngle);
        juce::Path pointer;
        pointer.addRoundedRectangle (-2.0f, -radius * 0.72f, 4.0f, radius * 0.45f, 2.0f);
        g.setColour (amaro::parchment);
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
    }
};
