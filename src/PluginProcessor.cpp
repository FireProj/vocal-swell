#include "PluginEditor.h"
#include "SwellRenderer.h"

VocalSwellProcessor::VocalSwellProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo())
                          .withOutput ("Output", juce::AudioChannelSet::stereo()))
{
    addParameter (swellLength = new juce::AudioParameterChoice (
                      { "swell", 1 }, "Swell", { "1/4", "1/2", "1 bar", "2 bar" }, 2));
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
    swell.setSize (0, 0);
}

void VocalSwellProcessor::resetCapture()
{
    writePos = 0;
    filled = 0;
    ring.clear();
    listening = false;
    previewGain = 0.0f;
    ++captureId;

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

void VocalSwellProcessor::toggleListen()
{
    const juce::SpinLock::ScopedLockType guard (lock);

    if (listening)
    {
        listening = false;
    }
    else if (! recording && swell.getNumSamples() > 0)
    {
        playPos = 0;
        listening = true;
    }
}

double VocalSwellProcessor::getSwellSeconds() const
{
    // Valori in quarti, assumendo un tempo in 4/4
    constexpr std::array<double, 4> beats { 1.0, 2.0, 4.0, 8.0 };
    return beats[(size_t) swellLength->getIndex()] * 60.0 / bpm;
}

bool VocalSwellProcessor::updateSwell()
{
    const int length = juce::roundToInt (getSwellSeconds() * currentRate);

    if (recording || (captureId == renderedId && length == renderedLength))
        return false;

    juce::AudioBuffer<float> capture (2, filled);

    {
        const juce::SpinLock::ScopedLockType guard (lock);
        const int count = capture.getNumSamples();
        const int start = count < capacity ? 0 : writePos.load();
        const int head = juce::jmin (count, capacity - start);

        for (int ch = 0; ch < 2; ++ch)
        {
            capture.copyFrom (ch, 0, ring, ch, start, head);
            capture.copyFrom (ch, head, ring, ch, 0, count - head);
        }
    }

    // Il calcolo avviene fuori dal lock, per non fermare l'audio
    auto rendered = renderSwell (capture, currentRate, length);
    renderedId = captureId;
    renderedLength = length;

    const juce::SpinLock::ScopedLockType guard (lock);
    std::swap (swell, rendered);
    listening = false;
    previewGain = 0.0f;
    return true;
}

void VocalSwellProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
            if (const auto tempo = position->getBpm())
                bpm = *tempo;

    const juce::SpinLock::ScopedTryLockType guard (lock);

    if (! guard.isLocked() || buffer.getNumChannels() == 0)
        return;

    if (recording)
        record (buffer);

    preview (buffer);
}

void VocalSwellProcessor::preview (juce::AudioBuffer<float>& buffer)
{
    const int length = swell.getNumSamples();

    if (length == 0 || (! listening && previewGain <= 0.0f))
        return;

    const float step = (float) (1.0 / (currentRate * 0.01));

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        previewGain = juce::jlimit (0.0f, 1.0f, previewGain + (listening ? step : -step));

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const float wet = playPos < length ? swell.getSample (juce::jmin (ch, 1), playPos) : 0.0f;
            const float dry = buffer.getSample (ch, i);
            buffer.setSample (ch, i, dry + previewGain * (wet - dry));
        }

        if (++playPos >= length)
            listening = false;
    }
}

void VocalSwellProcessor::record (const juce::AudioBuffer<float>& buffer)
{
    const int channels = buffer.getNumChannels();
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

void VocalSwellProcessor::getStateInformation (juce::MemoryBlock& data)
{
    juce::MemoryOutputStream (data, false).writeInt (swellLength->getIndex());
}

void VocalSwellProcessor::setStateInformation (const void* data, int size)
{
    if (size >= (int) sizeof (int))
        *swellLength = juce::MemoryInputStream (data, (size_t) size, false).readInt();
}

juce::AudioProcessorEditor* VocalSwellProcessor::createEditor()
{
    return new VocalSwellEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalSwellProcessor();
}
