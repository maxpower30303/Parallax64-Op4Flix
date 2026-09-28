#pragma once
#include <JuceHeader.h>
#include <map>
#include <memory>
#include "DSP/FMSynthEngine.h"
#include "DSP/Effects/EffectChain.h"
#include "Parameters/parameterLayout.h"

class Parallax64Op4FlixAudioProcessor : public juce::AudioProcessor,
    private juce::AudioProcessorValueTreeState::Listener,
    private juce::AsyncUpdater
{
public:
    Parallax64Op4FlixAudioProcessor();
    ~Parallax64Op4FlixAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Parallax64-Op4Flix"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return fx.tailSeconds(); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // public so the editor can read UI telemetry
    p64::FMSynthEngine engine;
    std::atomic<float> uiPeak{ 0.0f };
    std::atomic<float> uiLimiter{ 0.0f };   // master limiter gain reduction in dB
    std::atomic<float> uiCpu{ 0.0f };   // smoothed fraction of block time used

    // ---- MIDI learn (message-thread API, audio thread stores pending CC) ----
    std::atomic<bool> learnActive{ false };
    juce::String learnParam;                 // message thread only
    void startLearn(const juce::String& paramId);
    void cancelLearn();
    bool completeLearnIfPending();           // returns true when a CC was mapped
    void unlearnParam(const juce::String& paramId);

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void updateLatency();
    void handleAsyncUpdate() override { updateLatency(); }
    void writeMapToState();                  // message thread only
    void readMapFromState();                 // message thread only

    p64::EffectChain fx;

    // copy-on-write CC -> parameter map; audio thread loads a shared snapshot
    std::atomic<std::shared_ptr<const std::map<int, juce::String>>> midiMap;
    // resolved parameter pointers for the audio thread (no string lookups per CC)
    std::atomic<std::shared_ptr<const std::map<int, juce::RangedAudioParameter*>>> midiParams;
    void rebuildParamMap();                  // message thread only
    std::atomic<int> learnCC{ -1 };         // CC captured on the audio thread

    // cpu measurement
    double currentSampleRate = 48000.0;
    double cpuSmoothed = 0.0;

    int fxIdleSamples = 0;   // consecutive silent samples in and out of the FX chain

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Parallax64Op4FlixAudioProcessor)
};