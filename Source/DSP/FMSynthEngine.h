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
            std::atomic<float>* wave = nullptr;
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

        struct ModSlotParams
        {
            std::atomic<float>* src = nullptr;
            std::atomic<float>* dst = nullptr;
            std::atomic<float>* amt = nullptr;
        };

        struct Shared
        {
            ModSlotParams modSlot[4];
            std::atomic<float> modWheel{ 0.0f };     // CC1, 0..1
            std::atomic<float> aftertouch{ 0.0f };   // channel pressure, 0..1

            OpParams op[4];
            EnvParams amp;
            FilterParams filter;
            LfoParams lfo[2];
            ArpParams arp;
            std::atomic<float>* matrix[16]{};   // index = src*4 + dst
            std::atomic<float>* masterGain = nullptr;
            std::atomic<float>* mono = nullptr;
            std::atomic<float>* bend = nullptr;    // pitch bend range choice index
            std::atomic<float>* legato = nullptr;  // glide only between overlapping notes
            std::atomic<float>* glide = nullptr;   // portamento time in seconds
            std::atomic<float> lastFreq{ 0.0f };   // frequency of the previously started note
            std::atomic<float>* width = nullptr;   // per-voice stereo spread
            std::atomic<unsigned> panCounter{ 0 };  // golden-ratio pan sequence, one step per fresh note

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
                auto* v = new FMVoice(*this, i);
                voicePtrs[(size_t)i] = v;
                synth.addVoice(v);
            }
            synth.addSound(new AllSound());
        }

        // true when this note was played while another one was still held
        // (also true for every arpeggiator step); valid during the current block
        bool isLegatoNote(int note) const
        {
            return std::find(legatoNotes.begin(), legatoNotes.end(), note) != legatoNotes.end();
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

        // scratch containers, reserved in prepare() so the audio thread never allocates
        juce::MidiBuffer playMidi;
        std::vector<int> arpPitches, arpSeq;

        std::vector<int> legatoNotes;   // notes of this block that overlapped a held key
        std::vector<int> legatoHeld;    // keys currently held (persists across blocks)

        // MONO: notes currently held (last note = sounding one, last-note priority)
        std::vector<int> monoStack;

        // legato tracking for the GLOBAL LFO envelopes: retrigger only on the
        // 0->1 transition, release only when the last key goes up. Per-note
        // retriggering was the source of modulation jumps on fast playing.
        int heldKeyCount = 0;
    };
}