#pragma once
#include <JuceHeader.h>
#include "FMVoice.h"

namespace p64
{
    class FMSynthEngine
    {
    public:
        struct OpParams
        {
            std::atomic<float>* mode = nullptr;
            std::atomic<float>* ratio = nullptr;
            std::atomic<float>* fixed = nullptr;
            std::atomic<float>* level = nullptr;
            std::atomic<float>* attack = nullptr;
            std::atomic<float>* decay = nullptr;
            std::atomic<float>* sustain = nullptr;
            std::atomic<float>* release = nullptr;
        };

        struct EnvParams
        {
            std::atomic<float>* attack = nullptr;
            std::atomic<float>* decay = nullptr;
            std::atomic<float>* sustain = nullptr;
            std::atomic<float>* release = nullptr;
        };

        struct FilterParams
        {
            std::atomic<float>* type = nullptr;
            std::atomic<float>* cutoff = nullptr;
            std::atomic<float>* reso = nullptr;
            std::atomic<float>* kbt = nullptr;
            std::atomic<float>* env = nullptr;
            EnvParams envs;
        };

        struct LfoParams
        {
            std::atomic<float>* wave = nullptr;
            std::atomic<float>* sync = nullptr;
            std::atomic<float>* rate = nullptr;
            std::atomic<float>* pitch = nullptr;
            std::atomic<float>* cutoff = nullptr;
            std::atomic<float>* trem = nullptr;
            EnvParams envs;                  // LFO envelope: scales the LFO depth
        };

        struct ArpParams
        {
            std::atomic<float>* on = nullptr;
            std::atomic<float>* sync = nullptr;   // lock steps to the host beat grid
            std::atomic<float>* mode = nullptr;
            std::atomic<float>* rate = nullptr;
            std::atomic<float>* octaves = nullptr;
            std::atomic<float>* gate = nullptr;
            std::atomic<float>* steps[8]{};
        };

        struct Shared
        {
            OpParams op[4];
            EnvParams amp;
            FilterParams filter;
            LfoParams lfo[2];
            ArpParams arp;
            std::atomic<float>* matrix[16]{};   // index = src*4 + dst
            std::atomic<float>* masterGain = nullptr;

            std::atomic<float> opOut[4]{};
            std::atomic<int>   activeVoices{ 0 };
            std::atomic<int>   noteFlash{ 0 };
            std::atomic<float> lfoUi[2]{};
        };

        Shared shared;

        std::vector<float> lfoBuf[2];

        static constexpr int kNumVoices = 8;

        FMSynthEngine()
        {
            for (int i = 0; i < kNumVoices; ++i)
            {
                auto* v = new FMVoice(*this);
                voicePtrs[(size_t)i] = v;
                synth.addVoice(v);
            }
            synth.addSound(new AllSound());
        }

        void attachParameters(juce::AudioProcessorValueTreeState& state);
        void prepare(double sampleRate, int samplesPerBlock);
        void render(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, double bpm,
            bool transportPlaying, double ppqQuarter);

    private:
        struct AllSound : juce::SynthesiserSound
        {
            bool appliesToNote(int) override { return true; }
            bool appliesToChannel(int) override { return true; }
        };

        struct LfoOsc
        {
            double phase = 0.0;
            float shValue = 0.0f;
            juce::Random rng{ 0 };
        };

        juce::Synthesiser synth;
        FMVoice* voicePtrs[kNumVoices]{};
        LfoOsc lfoOsc[2];
        Adsr lfoEnv[2];              // p64::Adsr: release-from-any-state
        double sr = 44100.0;
        DcBlocker dcL, dcR;
        juce::SmoothedValue<float> gainSmooth;

        // arpeggiator runtime (audio thread only)
        std::vector<std::pair<int, int>> heldNotes;              // (pitch, velocity)
        std::vector<std::pair<juce::uint64, int>> pendingOffs;   // (abs sample, pitch)
        juce::uint64 arpAbsSample = 0;
        double arpFrac = 0.0;
        int arpPos = 0;
        int arpSeqCounter = 0;
        int arpVel = 100;
        bool lastArpOn = false;   // edge detection: release ringing notes on OFF
        juce::Random arpRng{ 0x0A11CE };

        // legato tracking for the GLOBAL LFO envelopes: retrigger only on the
        // 0->1 transition, release only when the last key goes up. Per-note
        // retriggering was the source of modulation jumps on fast playing.
        int heldKeyCount = 0;
    };
}