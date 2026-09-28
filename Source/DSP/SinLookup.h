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
        SinTable()
        {
            for (int i = 0; i < size; ++i)
                table[i] = std::sin(juce::MathConstants<float>::twoPi * (float)i / (float)size);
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