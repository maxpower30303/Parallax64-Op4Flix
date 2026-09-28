#pragma once
#include <JuceHeader.h>
#include "SinLookup.h"

namespace p64
{
    // One FM operator: sine oscillator with its own ADSR.
    // The last output sample is cached so the voice can feed the modulation
    // matrix with it (one sample of delay for ALL routes - cross-modulation,
    // cycles and self-feedback are handled by the exact same code path).
    class FmOperator
    {
    public:
        // sample rate only - keeps phase/envelope (used when a ringing voice is stolen)
        void setSampleRate(double sampleRate) { env.setSampleRate(sampleRate); }

        void prepare(double sampleRate)
        {
            setSampleRate(sampleRate);
            reset();
        }

        void reset()
        {
            phase = 0.0f;
            out = 0.0f;
            env.reset();
        }

        void setWave(int w)
        {
            for (int l = 0; l < WaveBank::numLevels; ++l)
                tabs[l] = &WaveBank::instance().get(w, l);
        }

        void setEnvelope(const Adsr::Parameters& p) { env.setParameters(p); }

        // hard start: new note, phase + envelope from zero
        void noteOn() { phase = 0.0f; env.reset(); env.noteOn(); }

        // soft retrigger (voice stealing): envelope CONTINUES from its current
        // value into attack and the phase is kept - no amplitude discontinuity,
        // no modulation-phase jump while the stolen voice was still ringing
        void retrigger() { env.noteOn(); }

        void noteOff() { env.noteOff(); }

        // modIn: phase deviation in turns (already scaled by the matrix),
        // inc: phase increment in turns per sample, levelVel: level * velocity
        inline float process(float modIn, float inc, float levelVel) noexcept
        {
            phase += inc;
            phase -= std::floor(phase);
            out = softClip(pickTable(inc)->get(phase + modIn) * env.getNextSample() * levelVel);
            return out;
        }

        float out = 0.0f; // last output sample, read by the matrix

    private:
        float phase = 0.0f;
        Adsr env;
        // band-limited table variant by phase increment (fewer harmonics for high notes)
        inline const SinTable* pickTable(float inc) const noexcept
        {
            return tabs[inc > 0.0833f ? 3 : inc > 0.0417f ? 2 : inc > 0.0208f ? 1 : 0];
        }

        const SinTable* tabs[WaveBank::numLevels] = { &WaveBank::instance().get(0), &WaveBank::instance().get(0),
                                                      &WaveBank::instance().get(0), &WaveBank::instance().get(0) };
    };
}