#pragma once
#include <JuceHeader.h>
#include "FmOperator.h"

namespace p64
{
    class FMSynthEngine;

    class FMVoice : public juce::SynthesiserVoice
    {
    public:
        FMVoice(FMSynthEngine& engine, int voiceIndex);

        // in MONO mode only voice 0 accepts new notes (already ringing voices finish their release)
        bool canPlaySound(juce::SynthesiserSound*) override;
        // JUCE 9: startNote now takes the current pitch wheel position as 4th arg
        void startNote(int midiNote, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition) override;
        void stopNote(float velocity, bool allowTailOff) override;
        void pitchWheelMoved(int newValue) override;
        void controllerMoved(int, int) override {}
        bool isVoiceActive() const override { return ampEnv.isActive(); }
        void renderNextBlock(juce::AudioBuffer<float>&, int startSample, int numSamples) override;

    private:
        void refreshBlockParams();
        void computeMods();   // performance-mod slots -> mCut/mPitch/mVol/mOp

        FMSynthEngine& engine;
        const int voiceIndex;
        FmOperator ops[4];
        Adsr ampEnv;

        // Minimal TPT state-variable filter (trapezoidal integration, exact
        // bilinear response, unconditionally stable for k > 0). One instance
        // gives lowpass/bandpass/highpass/notch from the same state pair;
        // LP24 simply chains two instances. Own implementation on purpose:
        // immune to JUCE version differences in dsp::StateVariableTPTFilter.
        struct SvfState
        {
            float s1 = 0.0f, s2 = 0.0f;

            void reset() { s1 = 0.0f; s2 = 0.0f; }

            // type: 0 = lowpass, 3 = bandpass, 4 = highpass, 5 = notch
            float process(float x, float g, float k, int type)
            {
                const float h = 0.5f * g;
                const float bp = (s1 + h * (x - s2)) / (1.0f + h * k + h * h);
                const float lp = s2 + h * bp;
                const float hp = x - k * bp - lp;
                s1 += g * hp;
                s2 += g * bp;

                switch (type)
                {
                case 3:  return bp;             // bandpass
                case 4:  return hp;             // highpass
                case 5:  return x - k * bp;     // notch (= hp + lp)
                default: return lp;             // lowpass
                }
            }
        };

        SvfState svfA, svfB;   // svfB is only used for the LP24 second stage
        Adsr filterEnv;
        int  filterType = 0;
        bool lp24 = false;
        float kt = 1.0f;          // keytrack factor, per block
        float nyq = 20000.0f;     // cutoff clamp, set on note start
        float fltG = 0.0f, fltK = 1.0f;   // cached filter coefficients (control rate)
        int   ctrlCount = 0;              // samples until the next coefficient refresh

        // per-voice parameter smoothers (~20 ms) for click-free automation
        juce::SmoothedValue<float> matrixSmooth[16];
        juce::SmoothedValue<float> levelSmooth[4];
        juce::SmoothedValue<float> ratioSmooth[4];
        juce::SmoothedValue<float> cutoffS, resoS, envAmtS;
        juce::SmoothedValue<float> pitch1S, pitch2S, cut1S, cut2S, trem1S, trem2S;

        int   modes[4] = { 0, 0, 0, 0 };
        float fixedHz[4] = { 220.0f, 220.0f, 220.0f, 220.0f };

        // performance modulation (velocity / modwheel / aftertouch / key), smoothed ~10 ms
        float velNorm = 1.0f, keyNorm = 0.5f;
        float mCut = 0.0f, mPitch = 0.0f, mVol = 1.0f, mOp[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        juce::SmoothedValue<float> glideS;   // octave offset from the target pitch, ramps to 0
        juce::SmoothedValue<float> modCutS, modPitchS, modVolS, modOpS[4];

        float baseFreq = 440.0f;
        float wheelNorm = 0.0f;    // pitch wheel, -1..1
        float bendFactor = 1.0f;   // from wheel x BEND range, refreshed per block
        float velocityGain = 1.0f;
        bool running = false;

        // stereo placement: pan position in [-1,1] chosen per note, scaled by the
        // WIDTH knob; gains are ramped across each block (no zipper on the knob)
        float panPos = 0.0f;
        float panGainL = 0.7071f, panGainR = 0.7071f;
    };
}