#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "SwellRenderer.h"

// Latenza zero: il segnale in ingresso non viene modificato, nessuna compensazione PDC.
class VocalSwellProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int numBins = 400;          // risoluzione della forma d'onda
    static constexpr double maxSeconds = 4.0;    // lunghezza del buffer circolare

    VocalSwellProcessor();

    // Comandi dall'interfaccia
    void startRecording();
    void stopRecording() { recording = false; }
    void clearCapture();
    void toggleListen();
    void setLooping (bool shouldLoop) { looping = shouldLoop; }
    void setDry (bool shouldBeDry) { dry = shouldBeDry; } // vale dal prossimo Listen
    juce::File exportSwell (const juce::File& folder) const; // File vuoto se fallisce
    bool updateSwell();                          // rigenera se serve; true se è cambiato

    // Letture per l'interfaccia
    bool isRecording() const { return recording; }
    float getFillRatio() const;
    float getPeak (int displayBin) const;        // 0 = il più vecchio
    bool isListening() const { return listening; }
    bool isLooping() const { return looping; }
    bool isDry() const { return dry; }
    bool isPlayingDry() const { return previewSource == &capture; }     // solo dal message thread
    float getPlayRatio() const;                                        // solo dal message thread
    double getBpm() const { return bpm; }
    bool hasSwell() const { return swell.getNumSamples() > 0; }        // solo dal message thread
    juce::AudioBuffer<float> getGatedSwell() const;                    // solo dal message thread
    double getSwellSeconds() const;
    juce::AudioParameterChoice& getSwellParameter() { return *swellLength; }
    juce::AudioParameterFloat& getMixParameter() { return *mix; }
    juce::AudioParameterChoice& getGateParameter() { return *gateRate; }
    juce::AudioParameterFloat& getDepthParameter() { return *gateDepth; }

    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    void resetCapture();
    void record (const juce::AudioBuffer<float>&);
    void preview (juce::AudioBuffer<float>&);
    double getGatePeriod() const;                // in campioni
    float getGateSmoothing() const;

    juce::SpinLock lock;                         // protegge buffer circolare, cattura e swell
    juce::AudioBuffer<float> ring;
    std::array<std::atomic<float>, numBins> peaks {};
    std::atomic<int> writePos { 0 }, filled { 0 }, capacity { 0 };
    std::atomic<bool> recording { false };
    double currentRate = 0.0;

    juce::AudioParameterChoice* swellLength = nullptr;
    juce::AudioParameterChoice* gateRate = nullptr;
    juce::AudioParameterFloat* mix = nullptr;
    juce::AudioParameterFloat* gateDepth = nullptr;
    juce::SmoothedValue<float> mixAmount;
    SwellGate gate;
    juce::AudioBuffer<float> capture, swell;    // voce originale in ordine e swell
    const juce::AudioBuffer<float>* previewSource = &swell;
    std::atomic<double> bpm { 120.0 };
    std::atomic<bool> listening { false }, looping { false }, dry { false };
    bool resumeListen = false;                   // riprende il loop dopo una rigenerazione
    std::atomic<int> playPos { 0 };
    float previewGain = 0.0f;                    // dissolvenza di 10 ms tra ingresso e swell
    int captureId = 0, renderedId = -1, renderedLength = 0;
};
