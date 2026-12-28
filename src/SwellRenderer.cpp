#include "SwellRenderer.h"

juce::AudioBuffer<float> renderSwell (const juce::AudioBuffer<float>& capture, double sampleRate, int length)
{
    const float peak = capture.getMagnitude (0, capture.getNumSamples());

    if (peak < 1.0e-4f || length <= 0)
        return {};

    // Attacco: primo campione che supera il 10% del picco
    int onset = 0;

    while (std::abs (capture.getSample (0, onset)) < peak * 0.1f
           && std::abs (capture.getSample (1, onset)) < peak * 0.1f)
        ++onset;

    // Il riverbero è alimentato dal primo secondo di frase, letto al contrario
    const int sourceLength = juce::jmin (capture.getNumSamples() - onset, juce::roundToInt (sampleRate));
    juce::AudioBuffer<float> work (2, sourceLength + length);
    work.clear();

    for (int ch = 0; ch < 2; ++ch)
    {
        work.copyFrom (ch, 0, capture, ch, onset, sourceLength);
        work.reverse (ch, 0, sourceLength);
    }

    juce::Reverb reverb;
    reverb.setParameters ({ 0.85f, 0.4f, 1.0f / 3.0f, 0.0f, 1.0f, 0.0f }); // solo segnale wet
    reverb.setSampleRate (sampleRate);
    reverb.processStereo (work.getWritePointer (0), work.getWritePointer (1), work.getNumSamples());

    // Solo la coda dopo la sorgente, invertita: cresce e finisce sull'attacco
    juce::AudioBuffer<float> swell (2, length);

    for (int ch = 0; ch < 2; ++ch)
    {
        swell.copyFrom (ch, 0, work, ch, sourceLength, length);
        swell.reverse (ch, 0, length);

        auto* data = swell.getWritePointer (ch);

        for (int i = 0; i < length; ++i)
        {
            const float position = (float) i / (float) length;
            data[i] *= position * position;
        }
    }

    const float swellPeak = swell.getMagnitude (0, length);

    if (swellPeak > 0.0f)
        swell.applyGain (peak / swellPeak);

    // Dissolvenze anti-click ai bordi
    const int fadeIn = juce::jmin (length, juce::roundToInt (sampleRate * 0.01));
    const int fadeOut = juce::jmin (length, juce::roundToInt (sampleRate * 0.005));
    swell.applyGainRamp (0, fadeIn, 0.0f, 1.0f);
    swell.applyGainRamp (length - fadeOut, fadeOut, 1.0f, 0.0f);

    return swell;
}
