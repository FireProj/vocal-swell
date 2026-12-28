#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

// Genera lo swell (stereo, "length" campioni) che termina sull'attacco della voce catturata.
// Restituisce un buffer vuoto se la cattura è silenziosa.
juce::AudioBuffer<float> renderSwell (const juce::AudioBuffer<float>& capture, double sampleRate, int length);
