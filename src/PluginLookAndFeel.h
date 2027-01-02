#pragma once

#include <BinaryData.h>
#include <juce_audio_processors/juce_audio_processors.h>

// Token del design system: scuro, contrasto alto, angoli netti.
namespace theme
{
    const juce::Colour background { 0xff0b1a12 }, card { 0xff11261b }, elevated { 0xff183626 },
                       input { 0xff07110c }, border { 0xff244734 }, gold { 0xffc5a059 },
                       accent { 0xfff06400 }, accentHover { 0xffff7a1a },
                       text { 0xfff4f1ea }, textMuted { 0xffa3b1a8 };

    constexpr float radius = 2.0f;
}

class PluginLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    PluginLookAndFeel()
    {
        setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        setColour (juce::TextButton::buttonOnColourId, theme::accent);
        setColour (juce::TextButton::textColourOffId, theme::text);
        setColour (juce::TextButton::textColourOnId, theme::background);
    }

    juce::Font display (float height) const { return make (displayFace, height).withExtraKerningFactor (0.04f); }
    juce::Font body (float height) const    { return make (bodyFace, height); }
    juce::Font mono (float height) const    { return make (monoFace, height); }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return display (15.0f); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& colour,
                               bool over, bool down) override
    {
        const auto area = button.getLocalBounds().toFloat().reduced (0.5f);
        const float alpha = button.isEnabled() ? 1.0f : 0.35f;
        const bool filled = ! colour.isTransparent();
        const auto fill = filled ? (over || down ? theme::accentHover : colour)
                                 : (over || down ? theme::elevated : colour);

        g.setColour (fill.withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (area, theme::radius);
        g.setColour ((filled ? fill : theme::gold).withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (area, theme::radius, 1.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool) override
    {
        const auto id = button.getToggleState() ? juce::TextButton::textColourOnId
                                                : juce::TextButton::textColourOffId;
        g.setColour (button.findColour (id).withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.35f));
        g.setFont (getTextButtonFont (button, button.getHeight()));
        g.drawText (button.getButtonText().toUpperCase(), button.getLocalBounds(), juce::Justification::centred);
    }

    // Corona di tacche, arco del valore e valore scritto al centro
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
        const auto centre = area.getCentre();
        const float outer = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 1.0f;
        const float radius = outer - 11.0f;
        const float angle = startAngle + position * (endAngle - startAngle);
        constexpr int ticks = 31;

        for (int i = 0; i < ticks; ++i)
        {
            const float tick = (float) i / (float) (ticks - 1);
            const float a = startAngle + tick * (endAngle - startAngle);
            g.setColour (tick <= position + 0.001f ? theme::accent : theme::border);
            g.drawLine ({ centre.getPointOnCircumference (outer - 5.0f, a),
                          centre.getPointOnCircumference (outer, a) }, 2.0f);
        }

        juce::Path track, value;
        track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
        value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (theme::input);
        g.strokePath (track, juce::PathStrokeType (7.0f));
        g.setColour (theme::accent.withAlpha (0.22f));       // alone
        g.strokePath (value, juce::PathStrokeType (13.0f));
        g.setColour (theme::accent);
        g.strokePath (value, juce::PathStrokeType (6.0f));

        const auto face = juce::Rectangle<float> (radius * 2.0f - 18.0f, radius * 2.0f - 18.0f).withCentre (centre);
        g.setGradientFill ({ theme::elevated, centre.x, face.getY(), theme::input, centre.x, face.getBottom(), false });
        g.fillEllipse (face);
        g.setColour (theme::gold.withAlpha (0.55f));
        g.drawEllipse (face, 1.2f);

        g.setColour (theme::text);
        g.drawLine ({ centre.getPointOnCircumference (face.getWidth() * 0.5f - 9.0f, angle),
                      centre.getPointOnCircumference (face.getWidth() * 0.5f - 2.0f, angle) }, 3.0f);
        g.setFont (display (juce::jmax (15.0f, radius * 0.42f)));
        g.drawText (slider.getTextFromValue (slider.getValue()).toUpperCase(), face, juce::Justification::centred);
    }

private:
    static juce::Font make (const juce::Typeface::Ptr& face, float height)
    {
        return juce::Font (juce::FontOptions (face).withHeight (height));
    }

    const juce::Typeface::Ptr displayFace = juce::Typeface::createSystemTypefaceFor (BinaryData::Oswald_ttf, BinaryData::Oswald_ttfSize);
    const juce::Typeface::Ptr bodyFace = juce::Typeface::createSystemTypefaceFor (BinaryData::Inter_ttf, BinaryData::Inter_ttfSize);
    const juce::Typeface::Ptr monoFace = juce::Typeface::createSystemTypefaceFor (BinaryData::JetBrainsMono_ttf, BinaryData::JetBrainsMono_ttfSize);
};
