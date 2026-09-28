#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <cstring>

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
        // maxHarm limits the additive shapes (band-limited variants for high notes).
        explicit SinTable(int wave = 0, int maxHarm = 24)
        {
            const float twoPi = juce::MathConstants<float>::twoPi;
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
        static constexpr int numLevels = 4;   // band-limited variants: 24 / 12 / 6 / 3 harmonics

        static const WaveBank& instance()
        {
            static WaveBank b;
            return b;
        }

        // level 0 = fullest spectrum (low notes) .. 3 = fewest harmonics (high notes).
        // Sine, half-sine and abs-sine have no such variants (same table for all levels).
        const SinTable& get(int wave, int level = 0) const noexcept
        {
            return *tables[(size_t)juce::jlimit(0, numWaves - 1, wave)][(size_t)juce::jlimit(0, numLevels - 1, level)];
        }

    private:
        WaveBank()
        {
            static constexpr int harm[numLevels] = { 24, 12, 6, 3 };
            for (int w = 0; w < numWaves; ++w)
            {
                if (w < 3)
                {
                    auto t = std::make_shared<SinTable>(w);
                    for (auto& slot : tables[(size_t)w]) slot = t;
                }
                else
                {
                    for (int l = 0; l < numLevels; ++l)
                        tables[(size_t)w][(size_t)l] = std::make_shared<SinTable>(w, harm[l]);
                }
            }
        }

        std::array<std::array<std::shared_ptr<SinTable>, numLevels>, numWaves> tables;
    };

    // Fast tanh: 7th-order rational, |error| < 1.1e-4, clamped to +-1 beyond |x| = 5.
    inline float fastTanh(float x) noexcept
    {
        if (x >= 5.0f)  return  1.0f;
        if (x <= -5.0f) return -1.0f;
        const float x2 = x * x;
        return x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)))
            / (135135.0f + x2 * (62370.0f + x2 * (3150.0f + 28.0f * x2)));
    }

    // Fast exp(-t) for t >= 0 (2^x with range reduction, rel. error < 4e-6).
    inline float fastExpNeg(float t) noexcept
    {
        const float v = -juce::jmin(t, 30.0f) * 1.44269504f;
        const float r = std::floor(v + 0.5f);
        const float f = v - r;
        const float p = 1.0f + f * (0.693147181f + f * (0.240226507f + f * (0.0555041087f
            + f * (0.00961812911f + f * 0.00133335581f))));
        const int bits = ((int)r + 127) << 23;
        float scale;
        std::memcpy(&scale, &bits, sizeof(scale));
        return p * scale;
    }

    // Transparent safety stage: exactly linear up to |x| = 0.7, then a smooth knee that
    // approaches +-1. Unlike softClip it does not colour normal signal levels.
    inline float softKnee(float x) noexcept
    {
        constexpr float T = 0.7f;
        const float ax = std::abs(x);
        if (ax <= T)
            return x;
        const float y = T + (1.0f - T) * fastTanh((ax - T) / (1.0f - T));
        return x < 0.0f ? -y : y;
    }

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