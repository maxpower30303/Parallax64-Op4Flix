#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace p64
{
    // Shared 4096-point sine lookup table with linear interpolation.
    // Phase is given in turns [0..1) and wraps automatically.
    class SinTable
    {
    public:
        // wave: 0 sine, 1 half-sine, 2 abs-sine, 3 saw, 4 square, 5 triangle.
        // Saw/square/triangle are built additively with a limited harmonic count
        // (Lanczos-smoothed) so they stay usable as FM carriers without heavy aliasing.
        explicit SinTable(int wave = 0)
        {
            const float twoPi = juce::MathConstants<float>::twoPi;
            constexpr int maxHarm = 24;
            for (int i = 0; i < size; ++i)
            {
                const float ph = (float)i / (float)size;
                const float x = twoPi * ph;
                float v = 0.0f;
                switch (wave)
                {
                case 1:  v = (std::max(0.0f, std::sin(x)) - 1.0f / juce::MathConstants<float>::pi) * 1.46f; break;
                case 2:  v = (std::abs(std::sin(x)) - 2.0f / juce::MathConstants<float>::pi) * 1.57f; break;
                case 3: case 4: case 5:
                {
                    for (int k = 1; k <= maxHarm; ++k)
                    {
                        if (wave != 3 && (k & 1) == 0)
                            continue;                                    // odd harmonics only
                        const float sig = std::sin(juce::MathConstants<float>::pi * (float)k / (float)(maxHarm + 1))
                            / (juce::MathConstants<float>::pi * (float)k / (float)(maxHarm + 1));
                        float amp = 1.0f / (float)k;                     // saw / square
                        float s = std::sin(x * (float)k);
                        if (wave == 5)
                        {
                            amp = 1.0f / (float)(k * k);
                            s = std::sin(x * (float)k) * (((k - 1) / 2) % 2 == 0 ? 1.0f : -1.0f);
                        }
                        v += sig * amp * s;
                    }
                    break;
                }
                default: v = std::sin(x); break;
                }
                table[i] = v;
            }

            // normalise the additive shapes to a peak of 1
            if (wave >= 3)
            {
                float pk = 0.0f;
                for (int i = 0; i < size; ++i) pk = std::max(pk, std::abs(table[i]));
                if (pk > 0.0f)
                    for (int i = 0; i < size; ++i) table[i] /= pk;
            }
        }

        inline float get(float phase) const noexcept
        {
            const float p = phase - std::floor(phase);
            const float x = p * (float)size;
            auto i0 = (int)x;
            const float frac = x - (float)i0;
            i0 &= mask;
            const auto i1 = (i0 + 1) & mask;
            return table[i0] + frac * (table[i1] - table[i0]);
        }

        static constexpr int size = 4096;
        static constexpr int mask = size - 1;

        static const SinTable& instance()
        {
            static SinTable t;
            return t;
        }

    private:
        float table[size]{};
    };

    // The operator waveforms, built once.
    class WaveBank
    {
    public:
        static constexpr int numWaves = 6;

        static const WaveBank& instance()
        {
            static WaveBank b;
            return b;
        }

        const SinTable& get(int i) const noexcept
        {
            return *tables[(size_t)juce::jlimit(0, numWaves - 1, i)];
        }

    private:
        WaveBank()
        {
            for (int i = 0; i < numWaves; ++i)
                tables[(size_t)i] = std::make_unique<SinTable>(i);
        }

        std::array<std::unique_ptr<SinTable>, numWaves> tables;
    };

    // Cheap tanh-like saturator, maps +-3 to +-1. Used per operator and on the
    // voice sum: this is the safety net that keeps wild matrices from exploding.
    inline float softClip(float x) noexcept
    {
        if (x >= 3.0f) return  1.0f;
        if (x <= -3.0f) return -1.0f;
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    // Simple one-pole DC blocker (used behind the engine and the nonlinear FX).
    struct DcBlocker
    {
        void reset() { x1 = 0.0f; y1 = 0.0f; }

        inline float process(float x) noexcept
        {
            const float y = x - x1 + 0.995f * y1;
            x1 = x;
            y1 = y;
            return y;
        }

        float x1 = 0.0f, y1 = 0.0f;
    };

    //==============================================================================
    // Linear ADSR with GUARANTEED release-from-any-state.
    // Unlike juce::ADSR (whose noteOff() only acts from the sustain state),
    // noteOff() here always starts the release from the CURRENT level - this
    // removes hanging notes and steal-clicks on very short key presses.
    //==============================================================================
    struct Adsr
    {
        enum class State { idle, attack, decay, sustain, release };

        struct Parameters
        {
            float attack = 0.01f, decay = 0.1f, sustain = 1.0f, release = 0.1f;
        };

        void setSampleRate(double sr)
        {
            sampleRate = sr > 0.0 ? sr : 44100.0;
            updateRates();
        }

        void setParameters(const Parameters& p)
        {
            params = p;
            params.attack = juce::jlimit(0.0005f, 10.0f, params.attack);
            params.decay = juce::jlimit(0.001f, 10.0f, params.decay);
            params.sustain = juce::jlimit(0.0f, 1.0f, params.sustain);
            params.release = juce::jlimit(0.001f, 10.0f, params.release);
            updateRates();
        }

        void reset() { value = 0.0f; state = State::idle; }
        void noteOn() { state = State::attack; }

        // THE FIX: releases from attack/decay too, from the current level
        void noteOff() { if (state != State::idle) state = State::release; }

        bool isActive() const { return state != State::idle; }

        float getNextSample()
        {
            switch (state)
            {
            case State::attack:
                value += attackRate;
                if (value >= 1.0f) { value = 1.0f; state = State::decay; }
                break;
            case State::decay:
                value -= decayRate;
                if (value <= sustainLevel) { value = sustainLevel; state = State::sustain; }
                break;
            case State::sustain:
                value = sustainLevel;
                break;
            case State::release:
                value -= releaseRate;
                if (value <= 0.0f) { value = 0.0f; state = State::idle; }
                break;
            default:
                value = 0.0f;
                break;
            }
            return value;
        }

    private:
        void updateRates()
        {
            sustainLevel = params.sustain;
            attackRate = (float)(1.0 / (params.attack * sampleRate));
            decayRate = (float)(juce::jmax(0.0, 1.0 - params.sustain)
                / (params.decay * sampleRate));
            releaseRate = (float)(1.0 / (params.release * sampleRate));
        }

        Parameters params;
        double sampleRate = 44100.0;
        float value = 0.0f, sustainLevel = 1.0f;
        float attackRate = 0.0f, decayRate = 0.0f, releaseRate = 0.0f;
        State state = State::idle;
    };
}