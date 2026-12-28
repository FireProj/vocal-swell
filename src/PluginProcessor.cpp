#include "PluginEditor.h"

VocalSwellProcessor::VocalSwellProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo())
                          .withOutput ("Output", juce::AudioChannelSet::stereo()))
{
}

bool VocalSwellProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void VocalSwellProcessor::prepareToPlay (double sampleRate, int)
{
    // L'host può richiamarla spesso: la registrazione si perde solo se cambia il sample rate
    if (juce::exactlyEqual (sampleRate, currentRate))
        return;

    const juce::SpinLock::ScopedLockType guard (lock);
    currentRate = sampleRate;
    capacity = juce::roundToInt (sampleRate * maxSeconds / numBins) * numBins;
    ring.setSize (2, capacity);
    recording = false;
    resetCapture();
}

void VocalSwellProcessor::resetCapture()
{
    writePos = 0;
    filled = 0;
    ring.clear();

    for (auto& peak : peaks)
        peak = 0.0f;
}

void VocalSwellProcessor::startRecording()
{
    const juce::SpinLock::ScopedLockType guard (lock);
    resetCapture();
    recording = capacity > 0;
}

void VocalSwellProcessor::clearCapture()
{
    const juce::SpinLock::ScopedLockType guard (lock);
    recording = false;
    resetCapture();
}

void VocalSwellProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const juce::SpinLock::ScopedTryLockType guard (lock);
    const int channels = buffer.getNumChannels();

    if (! guard.isLocked() || ! recording || channels == 0)
        return;

    const int size = capacity;
    const int binSize = size / numBins;
    int pos = writePos;

    for (int done = 0; done < buffer.getNumSamples();)
    {
        // Un blocco alla volta, senza superare il confine del bin corrente
        const int offset = pos % binSize;
        const int count = juce::jmin (buffer.getNumSamples() - done, binSize - offset);
        float peak = offset == 0 ? 0.0f : peaks[(size_t) (pos / binSize)].load();

        for (int ch = 0; ch < ring.getNumChannels(); ++ch)
        {
            const int source = juce::jmin (ch, channels - 1);
            ring.copyFrom (ch, pos, buffer, source, done, count);
            peak = juce::jmax (peak, buffer.getMagnitude (source, done, count));
        }

        peaks[(size_t) (pos / binSize)] = peak;
        done += count;
        pos = (pos + count) % size;
        filled = juce::jmin (size, filled + count);
    }

    writePos = pos;
}

float VocalSwellProcessor::getFillRatio() const
{
    const int size = capacity;
    return size > 0 ? (float) filled.load() / (float) size : 0.0f;
}

float VocalSwellProcessor::getPeak (int displayBin) const
{
    const int size = capacity;

    if (size == 0)
        return 0.0f;

    // A buffer pieno il bin più vecchio è quello subito dopo il punto di scrittura
    const int binSize = size / numBins;
    const int first = filled < size ? 0 : (writePos + binSize - 1) / binSize;
    return peaks[(size_t) ((first + displayBin) % numBins)];
}

juce::AudioProcessorEditor* VocalSwellProcessor::createEditor()
{
    return new VocalSwellEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalSwellProcessor();
}
