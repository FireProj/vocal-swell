#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

// Genera lo swell (stereo, "length" campioni) che termina sull'attacco della voce catturata.
// Restituisce un buffer vuoto se la cattura è silenziosa.
juce::AudioBuffer<float> renderSwell (const juce::AudioBuffer<float>& capture, double sampleRate, int length);

// Gate a tempo, allineato alla fine dello swell: l'ultimo mezzo periodo prima della voce è aperto.
struct SwellGate
{
    float gain = 1.0f;

    float next (int samplesToEnd, double period, float depth, float smoothing)
    {
        const bool open = std::fmod ((double) samplesToEnd, period) <= period * 0.5;
        gain += smoothing * ((open ? 1.0f : 1.0f - depth) - gain); // transizioni senza click
        return gain;
    }
};
