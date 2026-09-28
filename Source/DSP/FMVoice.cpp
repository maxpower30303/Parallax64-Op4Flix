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

    FMVoice::FMVoice(FMSynthEngine& e) : engine(e)
    {
    }

    void FMVoice::startNote(int midiNote, float velocity, juce::SynthesiserSound*, int)
    {
        const double sr = getSampleRate();

        // STEAL DETECTION: if this voice is still ringing (all voices busy and
        // the synth reuses the oldest one), we must NOT hard-reset envelopes or
        // phase - that was the source of the micro-clicks on dense playing.
        const bool steal = running && ampEnv.isActive();

        baseFreq = (float)juce::MidiMessage::getMidiNoteInHertz(midiNote);
        velocityGain = 0.15f + 0.85f * velocity;
        nyq = 0.45f * (float)sr;

        engine.shared.noteFlash.fetch_add(1, std::memory_order_relaxed);

        ampEnv.setSampleRate(sr);
        filterEnv.setSampleRate(sr);
        for (auto& o : ops)
            o.prepare(sr);

        svfA.reset();
        svfB.reset();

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
        // +-2 semitones; only affects Ratio-mode ops (Fixed ops stay put)
        bendFactor = std::pow(2.0f, (float)(newValue - 8192) / 8192.0f * 2.0f / 12.0f);
    }

    void FMVoice::refreshBlockParams()
    {
        for (int o = 0; o < 4; ++o)
        {
            auto& src = engine.shared.op[o];
            modes[o] = (int)src.mode->load(std::memory_order_relaxed);
            fixedHz[o] = src.fixed->load(std::memory_order_relaxed);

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

        // index into the engine's per-sample LFO buffers, aligned to startSample
        // (voices can start mid-block - a fixed 0 here caused tiny mod jumps)
        int idx = startSample;
        while (--numSamples >= 0)
        {
            const float lv0 = engine.lfoBuf[0][(size_t)idx];
            const float lv1 = engine.lfoBuf[1][(size_t)idx];
            ++idx;

            // smooth all mod amounts once per sample (regardless of filter state)
            const float p1 = pitch1S.getNextValue();
            const float p2 = pitch2S.getNextValue();
            const float c1 = cut1S.getNextValue();
            const float c2 = cut2S.getNextValue();
            const float t1 = trem1S.getNextValue();
            const float t2 = trem2S.getNextValue();
            const float eA = envAmtS.getNextValue();
            const float co = cutoffS.getNextValue();
            const float re = resoS.getNextValue();

            const float f0 = baseFreq * bendFactor * std::exp2f(p1 * lv0 + p2 * lv1);

            float inc[4], lvl[4], m[16];
            for (int o = 0; o < 4; ++o)
            {
                const float rat = ratioSmooth[o].getNextValue();
                const float f = (modes[o] == 0 ? f0 * rat : fixedHz[o]);
                inc[o] = f * invSR;
                lvl[o] = levelSmooth[o].getNextValue() * velocityGain;
            }
            for (int i = 0; i < 16; ++i)
                m[i] = matrixSmooth[i].getNextValue();

            // Column sums: how much modulation each destination operator receives
            // from all four sources (matrix index = src*4 + dst).
            float mod[4];
            for (int d = 0; d < 4; ++d)
                mod[d] = m[0 * 4 + d] * ops[0].out
                + m[1 * 4 + d] * ops[1].out
                + m[2 * 4 + d] * ops[2].out
                + m[3 * 4 + d] * ops[3].out;

            float sum = 0.0f;
            for (int o = 0; o < 4; ++o)
            {
                sum += ops[o].process(mod[o] * kDeviation, inc[o], lvl[o]);
                opMax[o] = juce::jmax(opMax[o], std::abs(ops[o].out));
            }

            // per-voice soft clip: the primary stability net of the free matrix
            float s = softClip(sum * kVoiceTrim);

            // per-voice filter: FM sum -> filter -> amp
            if (filterType != 0)
            {
                const float oct = eA * filterEnv.getNextSample() + c1 * lv0 + c2 * lv1;
                float fc = co * kt * std::exp2f(oct);
                fc = juce::jlimit(20.0f, nyq, fc);

                const float g = std::tan(juce::MathConstants<float>::pi * fc / srLocal);
                const float k = juce::jlimit(0.08f, 2.0f,
                    1.0f / juce::jmax(0.5f, re));   // k = 1/Q

                float y = svfA.process(s, g, k, filterType);
                if (lp24)
                    y = svfB.process(y, g, k, 0);   // second lowpass stage -> 24 dB
                s = y;
            }

            // tremolo busses (unipolar LFO halves, dip to zero at full depth)
            const float u1 = 0.5f + 0.5f * lv0;
            const float u2 = 0.5f + 0.5f * lv1;
            const float tremGain = (1.0f - t1 * (1.0f - u1)) * (1.0f - t2 * (1.0f - u2));

            const float sample = s * tremGain * ampEnv.getNextSample();
            *outL++ += sample;
            *outR++ += sample;

            if (!ampEnv.isActive())
            {
                while (--numSamples >= 0) { *outL++ += 0.0f; *outR++ += 0.0f; }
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