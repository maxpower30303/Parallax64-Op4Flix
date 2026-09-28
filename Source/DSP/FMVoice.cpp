#include "FMVoice.h"
#include "FMSynthEngine.h"
#include <cmath>

namespace p64
{
    // Phase deviation in turns at a matrix depth of 1.0 (~ 8*pi radians, roughly
    // twice the DX7 maximum). Lower it for cleaner tones, raise it for mayhem.
    static constexpr float kDeviation = 4.0f;
    // Headroom trim: four operators can sum up at full level per voice.
    static constexpr float kVoiceTrim = 0.5f;
    // Output level of one voice (applied AFTER the soft clip, so the FM character stays
    // the same). With the equal-power pan this is roughly 6 dB quieter than v0.3.93 overall.
    static constexpr float kVoiceOut = 0.6f;

    FMVoice::FMVoice(FMSynthEngine& e, int idx) : engine(e), voiceIndex(idx)
    {
    }

    bool FMVoice::canPlaySound(juce::SynthesiserSound*)
    {
        return voiceIndex == 0 || engine.shared.mono == nullptr
            || engine.shared.mono->load(std::memory_order_relaxed) < 0.5f;
    }

    void FMVoice::startNote(int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheel)
    {
        const double sr = getSampleRate();

        // STEAL DETECTION: if this voice is still ringing (all voices busy and
        // the synth reuses the oldest one), we must NOT hard-reset envelopes or
        // phase - that was the source of the micro-clicks on dense playing.
        const bool steal = running && ampEnv.isActive();

        const float oldActual = baseFreq * std::exp2f(glideS.getCurrentValue());
        baseFreq = (float)juce::MidiMessage::getMidiNoteInHertz(midiNote);

        // PORTAMENTO: start from where the pitch is now (steal) or from the last
        // note played anywhere (fresh voice); ramp linearly in octaves to 0
        {
            const float gt = engine.shared.glide != nullptr ? engine.shared.glide->load(std::memory_order_relaxed) : 0.0f;
            const float last = engine.shared.lastFreq.load(std::memory_order_relaxed);
            const float from = steal ? oldActual : last;
            glideS.reset(sr, (double)juce::jmax(gt, 0.0f));
            const bool legatoOnly = engine.shared.legato != nullptr
                && engine.shared.legato->load(std::memory_order_relaxed) > 0.5f;
            if (gt > 0.001f && from > 1.0f && (!legatoOnly || engine.isLegatoNote(midiNote)))
            {
                glideS.setCurrentAndTargetValue(std::log2(from / baseFreq));
                glideS.setTargetValue(0.0f);
            }
            else
            {
                glideS.setCurrentAndTargetValue(0.0f);
            }
            engine.shared.lastFreq.store(baseFreq, std::memory_order_relaxed);
        }
        velocityGain = 0.15f + 0.85f * velocity;
        velNorm = velocity;
        wheelNorm = juce::jlimit(-1.0f, 1.0f, (float)(pitchWheel - 8192) / 8192.0f);   // new notes start bent
        keyNorm = juce::jlimit(0.0f, 1.0f, ((float)midiNote - 36.0f) / 60.0f);
        nyq = 0.45f * (float)sr;

        engine.shared.noteFlash.fetch_add(1, std::memory_order_relaxed);

        ampEnv.setSampleRate(sr);
        filterEnv.setSampleRate(sr);
        // on a steal the operators/filter keep phase, envelope and state (soft
        // retrigger below); only a fresh voice is reset
        for (auto& o : ops)
        {
            if (steal) o.setSampleRate(sr);
            else       o.prepare(sr);
        }

        if (!steal)
        {
            svfA.reset();
            svfB.reset();
        }
        ctrlCount = 0;

        computeMods();
        {
            auto snapMod = [&](juce::SmoothedValue<float>& sv, float v)
                {
                    sv.reset(sr, 0.01);
                    if (steal) sv.setTargetValue(v);
                    else       sv.setCurrentAndTargetValue(v);
                };
            snapMod(modCutS, mCut);
            snapMod(modPitchS, mPitch);
            snapMod(modVolS, mVol);
            for (int o = 0; o < 4; ++o)
                snapMod(modOpS[o], mOp[o]);
        }

        if (!steal)
        {
            // golden-ratio sequence: consecutive notes land far apart. MONO stays centred.
            const bool mono = engine.shared.mono != nullptr
                && engine.shared.mono->load(std::memory_order_relaxed) > 0.5f;
            const unsigned c = engine.shared.panCounter.fetch_add(1, std::memory_order_relaxed);
            const float frac = std::fmod((float)(c % 65536u) * 0.618034f, 1.0f);
            panPos = mono ? 0.0f : frac * 2.0f - 1.0f;
            // start at the target so the first block does not ramp from the old position
            const float w = engine.shared.width != nullptr ? engine.shared.width->load() : 0.0f;
            const float a = (panPos * w * 0.5f + 0.5f) * juce::MathConstants<float>::halfPi;
            panGainL = std::cos(a);   // equal power: centre = -3 dB, never louder than the centre
            panGainR = std::sin(a);
        }

        auto snap = [sr](juce::SmoothedValue<float>& sv, float v)
            {
                sv.reset(sr, 0.02);
                sv.setCurrentAndTargetValue(v);
            };

        for (int i = 0; i < 16; ++i)
        {
            const float v = engine.shared.matrix[i]->load(std::memory_order_relaxed);
            if (steal) matrixSmooth[i].setTargetValue(v);   // glide, no jump
            else       snap(matrixSmooth[i], v);
        }

        for (int o = 0; o < 4; ++o)
        {
            const float lv = engine.shared.op[o].level->load(std::memory_order_relaxed);
            const float rt = engine.shared.op[o].ratio->load(std::memory_order_relaxed);
            if (steal)
            {
                levelSmooth[o].setTargetValue(lv);
                ratioSmooth[o].setTargetValue(rt);
                ops[o].retrigger();              // envelope continues from its level
            }
            else
            {
                snap(levelSmooth[o], lv);
                snap(ratioSmooth[o], rt);
                ops[o].reset();
                ops[o].noteOn();
            }
        }

        auto& F = engine.shared.filter;
        const float cut = F.cutoff->load();
        const float res = F.reso->load();
        const float envA = F.env->load();
        if (steal)
        {
            cutoffS.setTargetValue(cut);
            resoS.setTargetValue(res);
            envAmtS.setTargetValue(envA);
        }
        else
        {
            snap(cutoffS, cut);
            snap(resoS, res);
            snap(envAmtS, envA);
        }

        for (int l = 0; l < 2; ++l)
        {
            auto& L = engine.shared.lfo[l];
            const float pv = L.pitch->load();
            const float cv = L.cutoff->load();
            const float tv = L.trem->load();
            if (steal)
            {
                (l == 0 ? pitch1S : pitch2S).setTargetValue(pv);
                (l == 0 ? cut1S : cut2S).setTargetValue(cv);
                (l == 0 ? trem1S : trem2S).setTargetValue(tv);
            }
            else
            {
                snap(l == 0 ? pitch1S : pitch2S, pv);
                snap(l == 0 ? cut1S : cut2S, cv);
                snap(l == 0 ? trem1S : trem2S, tv);
            }
        }

        // envelopes: soft on steal (continue from current level), hard otherwise
        if (!steal)
        {
            filterEnv.reset();
            ampEnv.reset();
        }
        filterEnv.noteOn();
        ampEnv.noteOn();
        running = true;
    }

    void FMVoice::stopNote(float, bool)
    {
        // p64::Adsr releases from ANY state (attack/decay included) - short
        // key presses can no longer leave hanging voices behind.
        ampEnv.noteOff();
        filterEnv.noteOff();
        for (auto& o : ops)
            o.noteOff();
    }

    void FMVoice::pitchWheelMoved(int newValue)
    {
        // range comes from the BEND choice (applied per block); only affects
        // Ratio-mode ops, Fixed ops stay put
        wheelNorm = juce::jlimit(-1.0f, 1.0f, (float)(newValue - 8192) / 8192.0f);
    }

    // amount > 0: source 0 -> (1-amt), source 1 -> full; amount < 0 inverts.
    // Never boosts above the knob value, so it cannot blow up the FM matrix.
    static inline float attenuate(float amt, float src) noexcept
    {
        return amt >= 0.0f ? 1.0f - amt * (1.0f - src) : 1.0f + amt * src;
    }

    void FMVoice::computeMods()
    {
        mCut = 0.0f; mPitch = 0.0f; mVol = 1.0f;
        for (auto& o : mOp) o = 1.0f;

        for (auto& slot : engine.shared.modSlot)
        {
            const int srcI = (int)slot.src->load(std::memory_order_relaxed);
            if (srcI == 0)
                continue;

            float sv = 0.0f;
            switch (srcI)
            {
            case 1:  sv = velNorm; break;
            case 2:  sv = engine.shared.modWheel.load(std::memory_order_relaxed); break;
            case 3:  sv = engine.shared.aftertouch.load(std::memory_order_relaxed); break;
            default: sv = keyNorm; break;
            }

            const float amt = slot.amt->load(std::memory_order_relaxed);
            const int dst = (int)slot.dst->load(std::memory_order_relaxed);
            if (dst == 0)                 mCut += amt * sv * 4.0f;      // octaves
            else if (dst >= 1 && dst <= 4) mOp[dst - 1] *= attenuate(amt, sv);
            else if (dst == 5)            mPitch += amt * sv * 12.0f;   // semitones
            else                          mVol *= attenuate(amt, sv);
        }
    }

    void FMVoice::refreshBlockParams()
    {
        {
            static constexpr float ranges[7] = { 1.0f, 2.0f, 3.0f, 5.0f, 7.0f, 12.0f, 24.0f };
            const int ri = juce::jlimit(0, 6, (int)engine.shared.bend->load(std::memory_order_relaxed));
            bendFactor = wheelNorm == 0.0f ? 1.0f : std::exp2f(wheelNorm * ranges[ri] * (1.0f / 12.0f));
        }

        computeMods();
        modCutS.setTargetValue(mCut);
        modPitchS.setTargetValue(mPitch);
        modVolS.setTargetValue(mVol);
        for (int o = 0; o < 4; ++o)
            modOpS[o].setTargetValue(mOp[o]);

        for (int o = 0; o < 4; ++o)
        {
            auto& src = engine.shared.op[o];
            modes[o] = (int)src.mode->load(std::memory_order_relaxed);
            fixedHz[o] = src.fixed->load(std::memory_order_relaxed);
            ops[o].setWave((int)src.wave->load(std::memory_order_relaxed));

            Adsr::Parameters p;
            p.attack = src.attack->load();
            p.decay = src.decay->load();
            p.sustain = src.sustain->load();
            p.release = src.release->load();
            ops[o].setEnvelope(p);

            levelSmooth[o].setTargetValue(src.level->load(std::memory_order_relaxed));
            ratioSmooth[o].setTargetValue(src.ratio->load(std::memory_order_relaxed));
        }

        Adsr::Parameters a;
        a.attack = engine.shared.amp.attack->load();
        a.decay = engine.shared.amp.decay->load();
        a.sustain = engine.shared.amp.sustain->load();
        a.release = engine.shared.amp.release->load();
        ampEnv.setParameters(a);

        // filter
        auto& F = engine.shared.filter;
        filterType = (int)F.type->load(std::memory_order_relaxed);
        lp24 = (filterType == 2);

        cutoffS.setTargetValue(F.cutoff->load());
        resoS.setTargetValue(F.reso->load());
        envAmtS.setTargetValue(F.env->load());

        const float kbt = F.kbt->load(std::memory_order_relaxed);
        kt = std::pow(baseFreq / 261.626f, kbt);

        Adsr::Parameters fe;
        fe.attack = F.envs.attack->load();
        fe.decay = F.envs.decay->load();
        fe.sustain = F.envs.sustain->load();
        fe.release = F.envs.release->load();
        filterEnv.setParameters(fe);

        // lfo bus depths
        for (int l = 0; l < 2; ++l)
        {
            auto& L = engine.shared.lfo[l];
            (l == 0 ? pitch1S : pitch2S).setTargetValue(L.pitch->load());
            (l == 0 ? cut1S : cut2S).setTargetValue(L.cutoff->load());
            (l == 0 ? trem1S : trem2S).setTargetValue(L.trem->load());
        }

        for (int i = 0; i < 16; ++i)
            matrixSmooth[i].setTargetValue(engine.shared.matrix[i]->load(std::memory_order_relaxed));
    }

    void FMVoice::renderNextBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
    {
        if (!running || numSamples <= 0 || buffer.getNumChannels() == 0)
            return;

        auto* outL = buffer.getWritePointer(0, startSample);
        auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1, startSample) : outL;

        refreshBlockParams();

        const float invSR = (float)(1.0 / getSampleRate());
        const float srLocal = (float)getSampleRate();
        float opMax[4]{ 0.0f, 0.0f, 0.0f, 0.0f };

        // equal-power pan target for this block, ramped from the previous gains
        const float width = engine.shared.width != nullptr ? engine.shared.width->load(std::memory_order_relaxed) : 0.0f;
        const float pa = (panPos * width * 0.5f + 0.5f) * juce::MathConstants<float>::halfPi;
        const float tgtL = std::cos(pa);
        const float tgtR = std::sin(pa);
        const float invN = 1.0f / (float)numSamples;
        const float stepL = (tgtL - panGainL) * invN, stepR = (tgtR - panGainR) * invN;

        // Matrix / level / ratio almost never move: when nothing is smoothing,
        // read them once per block and only visit the routes that are non-zero.
        bool moving = false;
        for (int i = 0; i < 16; ++i)  moving |= matrixSmooth[i].isSmoothing();
        for (int o = 0; o < 4; ++o)   moving |= levelSmooth[o].isSmoothing() || ratioSmooth[o].isSmoothing();

        float m[16], lvl[4], rat[4];
        int   routeSrc[16], routeDst[16], numRoutes = 0;
        float routeAmt[16];
        for (int i = 0; i < 16; ++i)
            m[i] = matrixSmooth[i].getTargetValue();
        for (int o = 0; o < 4; ++o)
        {
            lvl[o] = levelSmooth[o].getTargetValue() * velocityGain;
            rat[o] = ratioSmooth[o].getTargetValue();
        }
        if (!moving)
            for (int i = 0; i < 16; ++i)
                if (m[i] != 0.0f)
                {
                    routeSrc[numRoutes] = i >> 2;
                    routeDst[numRoutes] = i & 3;
                    routeAmt[numRoutes] = m[i];
                    ++numRoutes;
                }

        auto next = [](juce::SmoothedValue<float>& sv) noexcept
            {
                return sv.isSmoothing() ? sv.getNextValue() : sv.getTargetValue();
            };

        // filter coefficients are refreshed every kCtrl samples (tan/exp2 are costly)
        constexpr int kCtrl = 8;

        // index into the engine's per-sample LFO buffers, aligned to startSample
        // (voices can start mid-block - a fixed 0 here caused tiny mod jumps)
        int idx = startSample;
        while (--numSamples >= 0)
        {
            const float lv0 = engine.lfoBuf[0][(size_t)idx];
            const float lv1 = engine.lfoBuf[1][(size_t)idx];
            ++idx;

            // smooth all mod amounts once per sample (regardless of filter state)
            const float p1 = next(pitch1S);
            const float p2 = next(pitch2S);
            const float c1 = next(cut1S);
            const float c2 = next(cut2S);
            const float t1 = next(trem1S);
            const float t2 = next(trem2S);
            const float eA = next(envAmtS);
            const float co = next(cutoffS);
            const float re = next(resoS);

            const float mc = next(modCutS);
            const float mp = next(modPitchS);
            const float mv = next(modVolS);
            const float go = next(glideS);
            float mo[4];
            for (int o = 0; o < 4; ++o)
                mo[o] = next(modOpS[o]);

            const float f0 = (p1 != 0.0f || p2 != 0.0f || mp != 0.0f || go != 0.0f)
                ? baseFreq * bendFactor * std::exp2f(p1 * lv0 + p2 * lv1 + mp * (1.0f / 12.0f) + go)
                : baseFreq * bendFactor;

            if (moving)
            {
                for (int o = 0; o < 4; ++o)
                {
                    rat[o] = ratioSmooth[o].getNextValue();
                    lvl[o] = levelSmooth[o].getNextValue() * velocityGain;
                }
                for (int i = 0; i < 16; ++i)
                    m[i] = matrixSmooth[i].getNextValue();
            }

            float inc[4];
            for (int o = 0; o < 4; ++o)
                inc[o] = (modes[o] == 0 ? f0 * rat[o] : fixedHz[o]) * invSR;

            // Modulation each destination operator receives (matrix index = src*4 + dst)
            float mod[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            if (moving)
            {
                for (int d = 0; d < 4; ++d)
                    mod[d] = m[0 * 4 + d] * ops[0].out
                    + m[1 * 4 + d] * ops[1].out
                    + m[2 * 4 + d] * ops[2].out
                    + m[3 * 4 + d] * ops[3].out;
            }
            else
            {
                for (int r = 0; r < numRoutes; ++r)
                    mod[routeDst[r]] += routeAmt[r] * ops[routeSrc[r]].out;
            }

            float sum = 0.0f;
            for (int o = 0; o < 4; ++o)
            {
                sum += ops[o].process(mod[o] * kDeviation, inc[o], lvl[o] * mo[o]);
                opMax[o] = juce::jmax(opMax[o], std::abs(ops[o].out));
            }

            // per-voice soft clip: the primary stability net of the free matrix
            float s = softClip(sum * kVoiceTrim) * kVoiceOut;

            // per-voice filter: FM sum -> filter -> amp
            if (filterType != 0)
            {
                const float envV = filterEnv.getNextSample();   // advance every sample
                if (ctrlCount == 0)
                {
                    const float oct = eA * envV + c1 * lv0 + c2 * lv1 + mc;
                    float fc = co * kt * std::exp2f(oct);
                    fc = juce::jlimit(20.0f, nyq, fc);

                    fltG = std::tan(juce::MathConstants<float>::pi * fc / srLocal);
                    fltK = juce::jlimit(0.08f, 2.0f,
                        1.0f / juce::jmax(0.5f, re));   // k = 1/Q
                    ctrlCount = kCtrl;
                }
                --ctrlCount;

                float y = svfA.process(s, fltG, fltK, filterType);
                if (lp24)
                    y = svfB.process(y, fltG, fltK, 0);   // second lowpass stage -> 24 dB
                s = y;
            }

            // tremolo busses (unipolar LFO halves, dip to zero at full depth)
            const float u1 = 0.5f + 0.5f * lv0;
            const float u2 = 0.5f + 0.5f * lv1;
            const float tremGain = (1.0f - t1 * (1.0f - u1)) * (1.0f - t2 * (1.0f - u2));

            const float sample = s * tremGain * mv * ampEnv.getNextSample();
            panGainL += stepL;
            panGainR += stepR;
            *outL++ += sample * panGainL;
            *outR++ += sample * panGainR;

            if (!ampEnv.isActive())
            {
                running = false;
                for (auto& o : ops)
                    o.out = 0.0f;
                for (int o = 0; o < 4; ++o)
                    engine.shared.opOut[o].store(0.0f, std::memory_order_relaxed);
                return;
            }
        }

        // per-op output level for the UI meters
        for (int o = 0; o < 4; ++o)
            engine.shared.opOut[o].store(opMax[o], std::memory_order_relaxed);
    }
}