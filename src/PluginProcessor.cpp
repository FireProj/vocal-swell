#include "PluginEditor.h"

VocalSwellProcessor::VocalSwellProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo())
                          .withOutput ("Output", juce::AudioChannelSet::stereo()))
{
    addParameter (swellLength = new juce::AudioParameterChoice (
                      { "swell", 1 }, "Swell", { "1/4", "1/2", "1 bar", "2 bar" }, 2));

    const auto percent = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int) { return juce::String (juce::roundToInt (value)) + " %"; });
    const juce::NormalisableRange<float> range (0.0f, 100.0f, 1.0f);

    addParameter (mix = new juce::AudioParameterFloat ({ "mix", 1 }, "Mix", range, 100.0f, percent));
    addParameter (gateRate = new juce::AudioParameterChoice ({ "gate", 1 }, "Gate", { "1/16", "1/8", "1/4" }, 1));
    addParameter (gateDepth = new juce::AudioParameterFloat ({ "depth", 1 }, "Depth", range, 0.0f, percent));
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
    mixAmount.reset (sampleRate, 0.02);
    mixAmount.setCurrentAndTargetValue (*mix / 100.0f);
    capacity = juce::roundToInt (sampleRate * maxSeconds / numBins) * numBins;
    ring.setSize (2, capacity);
    recording = false;
    resetCapture();
    capture.setSize (0, 0);
    swell.setSize (0, 0);
}

void VocalSwellProcessor::resetCapture()
{
    writePos = 0;
    filled = 0;
    ring.clear();
    listening = false;
    resumeListen = false;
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
        previewSource = dry ? &capture : &swell;
        playPos = 0;
        gate = {};
        listening = true;
    }
}

float VocalSwellProcessor::getPlayRatio() const
{
    const int length = previewSource->getNumSamples();
    return length > 0 ? juce::jmin (1.0f, (float) playPos.load() / (float) length) : 0.0f;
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

    // Se sta suonando, prima sfuma: rigenera al giro successivo, senza click
    if (listening)
    {
        resumeListen = looping;
        listening = false;
        return false;
    }

    juce::AudioBuffer<float> voice (2, filled);

    {
        const juce::SpinLock::ScopedLockType guard (lock);
        const int count = voice.getNumSamples();
        const int start = count < capacity ? 0 : writePos.load();
        const int head = juce::jmin (count, capacity - start);

        for (int ch = 0; ch < 2; ++ch)
        {
            voice.copyFrom (ch, 0, ring, ch, start, head);
            voice.copyFrom (ch, head, ring, ch, 0, count - head);
        }
    }

    // Il calcolo avviene fuori dal lock, per non fermare l'audio
    auto rendered = renderSwell (voice, currentRate, length);
    renderedId = captureId;
    renderedLength = length;

    // Dissolvenze di 5 ms sulla voce originale, per l'ascolto Dry
    const int fade = juce::jmin (voice.getNumSamples(), juce::roundToInt (currentRate * 0.005));
    voice.applyGainRamp (0, fade, 0.0f, 1.0f);
    voice.applyGainRamp (voice.getNumSamples() - fade, fade, 1.0f, 0.0f);

    const juce::SpinLock::ScopedLockType guard (lock);
    std::swap (swell, rendered);
    std::swap (capture, voice);
    previewGain = 0.0f;
    playPos = 0;
    listening = resumeListen && swell.getNumSamples() > 0;
    resumeListen = false;
    return true;
}

double VocalSwellProcessor::getGatePeriod() const
{
    constexpr std::array<double, 3> beats { 0.25, 0.5, 1.0 };
    return beats[(size_t) gateRate->getIndex()] * 60.0 / bpm * currentRate;
}

float VocalSwellProcessor::getGateSmoothing() const
{
    return (float) (1.0 - std::exp (-1.0 / (currentRate * 0.002))); // 2 ms
}

juce::AudioBuffer<float> VocalSwellProcessor::getGatedSwell() const
{
    juce::AudioBuffer<float> gated;
    gated.makeCopyOf (swell);

    const int length = gated.getNumSamples();
    const double period = getGatePeriod();
    const float depth = *gateDepth / 100.0f;
    const float smoothing = getGateSmoothing();
    SwellGate offlineGate;

    for (int i = 0; i < length; ++i)
    {
        const float gain = offlineGate.next (length - i, period, depth, smoothing);

        for (int ch = 0; ch < gated.getNumChannels(); ++ch)
            gated.setSample (ch, i, gated.getSample (ch, i) * gain);
    }

    return gated;
}

juce::File VocalSwellProcessor::exportSwell (const juce::File& folder) const
{
    if (swell.getNumSamples() == 0 || ! folder.createDirectory())
        return {};

    // Nome sempre nuovo: l'host continua a leggere i file già trascinati
    const auto file = folder.getChildFile ("swell " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S") + ".wav")
                          .getNonexistentSibling();

    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();

    if (stream == nullptr)
        return {};

    const auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                                           .withSampleRate (currentRate)
                                                                           .withNumChannels (2)
                                                                           .withBitsPerSample (24));

    if (writer == nullptr || ! writer->writeFromAudioSampleBuffer (getGatedSwell(), 0, swell.getNumSamples()))
        return {};

    return file;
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
    const auto& source = *previewSource;
    const int length = source.getNumSamples();

    if (length == 0 || (! listening && previewGain <= 0.0f))
        return;

    const float step = (float) (1.0 / (currentRate * 0.01));
    const bool isSwell = previewSource == &swell; // Mix e Gate non toccano l'ascolto Dry
    const double period = getGatePeriod();
    const float depth = *gateDepth / 100.0f;
    const float smoothing = getGateSmoothing();
    mixAmount.setTargetValue (*mix / 100.0f);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        previewGain = juce::jlimit (0.0f, 1.0f, previewGain + (listening ? step : -step));

        const float blend = mixAmount.getNextValue();
        const float amount = previewGain * (isSwell ? blend : 1.0f);
        const float gateGain = isSwell ? gate.next (length - playPos.load(), period, depth, smoothing) : 1.0f;

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const float wet = playPos < length ? source.getSample (juce::jmin (ch, 1), playPos) : 0.0f;
            const float input = buffer.getSample (ch, i);
            buffer.setSample (ch, i, input + amount * (wet * gateGain - input));
        }

        if (++playPos >= length)
        {
            if (looping && listening)
                playPos = 0;
            else
                listening = false;
        }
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
    juce::MemoryOutputStream stream (data, false);
    stream.writeInt (swellLength->getIndex());
    stream.writeFloat (*mix);
    stream.writeInt (gateRate->getIndex());
    stream.writeFloat (*gateDepth);
}

void VocalSwellProcessor::setStateInformation (const void* data, int size)
{
    juce::MemoryInputStream stream (data, (size_t) size, false);

    if (stream.getNumBytesRemaining() >= 4)
        *swellLength = stream.readInt();

    // I progetti salvati con le versioni precedenti contengono solo lo Swell
    if (stream.getNumBytesRemaining() >= 12)
    {
        *mix = stream.readFloat();
        *gateRate = stream.readInt();
        *gateDepth = stream.readFloat();
    }
}

juce::AudioProcessorEditor* VocalSwellProcessor::createEditor()
{
    return new VocalSwellEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalSwellProcessor();
}
