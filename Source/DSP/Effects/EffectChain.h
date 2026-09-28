#pragma once
#include <JuceHeader.h>
#include "../SinLookup.h"
#include "../../Parameters/ParameterIDs.h"

namespace p64
{
    // RBJ biquad, transposed direct form II, allocation-free coefficient updates.
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float z1 = 0, z2 = 0;

        inline float process(float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }

        void reset() { z1 = 0; z2 = 0; }
        void makeLowShelf(double sr, double f0, double gainDb);
        void makeHighShelf(double sr, double f0, double gainDb);
        void makePeak(double sr, double f0, double q, double gainDb);
    };

    // First-order allpass, coefficient modulated per block (linear interpolation
    // between block endpoints keeps it cheap).
    struct OnePoleAllpass
    {
        float a = 0.5f, x1 = 0, y1 = 0;

        inline float process(float x) noexcept
        {
            const float y = a * (x - y1) + x1;
            x1 = x;
            y1 = y;
            return y;
        }

        // same filter with an explicit coefficient (per-sample sweep without touching members)
        inline float processWith(float x, float coef) noexcept
        {
            const float y = coef * (x - y1) + x1;
            x1 = x;
            y1 = y;
            return y;
        }

        static float coefficientFor(double sr, double fc)
        {
            const double t = std::tan(juce::MathConstants<double>::pi * fc / sr);
            return (float)((t - 1.0) / (t + 1.0));
        }
    };

    struct DistortionFx
    {
        std::atomic<float>* type = nullptr;
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* tone = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* os = nullptr;

        juce::dsp::Oversampling<float> os2{ 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
        juce::dsp::Oversampling<float> os4{ 2, 4, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
        juce::AudioBuffer<float> dry;
        DcBlocker dc[2];
        float lp[2] = { 0, 0 };
        double sampleRate = 44100.0;

        void prepare(double sr, int maxBlock);
        double latencySamples() const;
        void process(juce::AudioBuffer<float>& buffer);
    };

    struct CrushFx
    {
        std::atomic<float>* bits = nullptr;
        std::atomic<float>* div = nullptr;
        std::atomic<float>* mix = nullptr;

        float held[2] = { 0, 0 };
        int counter[2] = { 0, 0 };
        DcBlocker dc[2];

        void prepare(int) { held[0] = held[1] = 0.0f; counter[0] = counter[1] = 0; }
        void process(juce::AudioBuffer<float>& buffer);
    };

    struct PhaserFx
    {
        std::atomic<float>* rate = nullptr;
        std::atomic<float>* depth = nullptr;
        std::atomic<float>* fb = nullptr;
        std::atomic<float>* mix = nullptr;

        OnePoleAllpass stages[6][2];
        float lfoPhase = 0.0f;
        float fbState[2] = { 0, 0 };
        double sampleRate = 44100.0;

        void prepare(double sr, int)
        {
            sampleRate = sr;
            for (auto& row : stages)
                for (auto& s : row) { s.x1 = 0; s.y1 = 0; }
            lfoPhase = 0.0f;
            fbState[0] = fbState[1] = 0.0f;
        }

        void process(juce::AudioBuffer<float>& buffer);
    };

    struct ChorusFx
    {
        std::atomic<float>* rate = nullptr;
        std::atomic<float>* depth = nullptr;
        std::atomic<float>* spread = nullptr;
        std::atomic<float>* mix = nullptr;
        juce::dsp::Chorus<float> chorus;

        void prepare(const juce::dsp::ProcessSpec& spec) { chorus.prepare(spec); chorus.reset(); }
        void process(juce::AudioBuffer<float>& buffer);
    };

    struct EqFx
    {
        std::atomic<float>* low = nullptr;
        std::atomic<float>* mid = nullptr;
        std::atomic<float>* midFreq = nullptr;
        std::atomic<float>* high = nullptr;

        Biquad filt[2][3];
        double sampleRate = 44100.0;
        float last[4] = { -999.0f, -999.0f, -999.0f, -999.0f };

        void prepare(double sr, int)
        {
            sampleRate = sr;
            for (auto& f : filt)
                for (auto& b : f) b.reset();
            for (auto& v : last) v = -999.0f;
        }

        void process(juce::AudioBuffer<float>& buffer);
    };

    struct DelayFx
    {
        std::atomic<float>* time = nullptr;
        std::atomic<float>* sync = nullptr;
        std::atomic<float>* fb = nullptr;
        std::atomic<float>* mix = nullptr;

        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> line{ 1 << 19 };
        double sampleRate = 44100.0;
        float lastDelaySamples = -1.0f;

        void prepare(const juce::dsp::ProcessSpec& spec)
        {
            sampleRate = spec.sampleRate;
            line.prepare(spec);
            line.reset();
            lastDelaySamples = -1.0f;
        }

        void process(juce::AudioBuffer<float>& buffer, double bpm);
    };

    struct ReverbFx
    {
        std::atomic<float>* size = nullptr;
        std::atomic<float>* damp = nullptr;
        std::atomic<float>* width = nullptr;
        std::atomic<float>* mix = nullptr;
        juce::dsp::Reverb reverb;
        float last[4] = { -1.0f, -1.0f, -1.0f, -1.0f };   // last pushed parameters

        void prepare(const juce::dsp::ProcessSpec& spec)
        {
            reverb.prepare(spec);
            reverb.reset();
            for (auto& v : last) v = -1.0f;   // force a parameter push on the next block
        }
        void process(juce::AudioBuffer<float>& buffer);
    };

    //==============================================================================
    // TUBES: analogue warmth stage at the END of the chain (before the master
    // sum / limiter). Two algorithms:
    //   TRIODE  - asymmetric transfer (Dattorro style) with BIAS: produces mainly
    //             even harmonics = warm, fat, softens the FM harshness
    //   PENTODE - symmetric tanh, loudness compensated: odd harmonics = punch
    // 2x oversampling against aliasing, DC blockers against the bias offset,
    // BASS low-shelf (120 Hz) for extra low end, MIX for dry/wet blending.
    //==============================================================================
    struct TubesFx
    {
        std::atomic<float>* type = nullptr;   // 0 = triode, 1 = pentode
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* bias = nullptr;
        std::atomic<float>* bass = nullptr;
        std::atomic<float>* mix = nullptr;

        juce::dsp::Oversampling<float> os{ 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
        juce::AudioBuffer<float> dry;
        DcBlocker dc[2];
        Biquad shelf[2];
        double sampleRate = 44100.0;
        float lastBass = -999.0f;

        void prepare(double sr, int maxBlock);
        double latencySamples() const;
        void process(juce::AudioBuffer<float>& buffer);
    };

    class EffectChain
    {
    public:
        void prepare(double sampleRate, int maxBlock, juce::AudioProcessorValueTreeState& state);
        void process(juce::AudioBuffer<float>& buffer, double bpm);
        double tailSeconds() const;

        // gain reduction of the master limiter in dB (0 = not limiting), for the UI LED
        std::atomic<float> limiterGrDb{ 0.0f };
        int latencySamples() const
        {
            return (int)std::ceil(dist.latencySamples() + tubes.latencySamples());
        }

    private:
        static constexpr int kNumSlots = 8;   // dist..reverb + tubes

        // Bypass with ~15 ms crossfade; the FX is skipped entirely once faded out.
        template <typename Fn>
        static void runSlot(juce::SmoothedValue<float>& gain, std::atomic<float>* bypassFlag,
            juce::AudioBuffer<float>& buffer, juce::AudioBuffer<float>& dry, Fn&& fx)
        {
            if (bypassFlag == nullptr)
                return;
            const bool bypassed = bypassFlag->load(std::memory_order_relaxed) > 0.5f;
            gain.setTargetValue(bypassed ? 0.0f : 1.0f);
            if (bypassed && !gain.isSmoothing())
                return;

            // settled fully-on: no crossfade needed, skip the copy + mix loop
            if (!bypassed && !gain.isSmoothing())
            {
                fx(buffer);
                return;
            }

            dry.makeCopyOf(buffer, true);
            fx(buffer);

            auto* l = buffer.getWritePointer(0);
            auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : l;
            const auto* dl = dry.getReadPointer(0);
            const auto* dr = dry.getNumChannels() > 1 ? dry.getReadPointer(1) : dl;

            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const float g = gain.getNextValue();
                l[i] = l[i] * g + dl[i] * (1.0f - g);
                r[i] = r[i] * g + dr[i] * (1.0f - g);
            }
        }

        DistortionFx dist;
        CrushFx crush;
        PhaserFx phaser;
        ChorusFx chorus;
        EqFx eq;
        DelayFx delayFx;
        ReverbFx reverbFx;
        TubesFx tubes;

        juce::dsp::Limiter<float> limiter;                // always-on safety net
        juce::SmoothedValue<float> slotGain[kNumSlots];
        std::atomic<float>* bypass[kNumSlots]{};
        juce::AudioBuffer<float> dryTmp;
    };
}