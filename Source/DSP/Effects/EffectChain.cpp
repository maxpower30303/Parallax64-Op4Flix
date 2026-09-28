#include "EffectChain.h"
#include <cmath>

namespace p64
{
    //==============================================================================
    void Biquad::makeLowShelf(double sr, double f0, double gainDb)
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * f0 / sr;
        const double cw = std::cos(w0), sw = std::sin(w0);
        const double alpha = sw / 2.0 * std::sqrt((A + 1.0 / A) * (1.0 / 1.0 - 1.0) + 2.0);
        const double sq = 2.0 * std::sqrt(A);
        const double a0 = (A + 1.0) + (A - 1.0) * cw + sq * alpha;
        const double b0n = A * ((A + 1.0) - (A - 1.0) * cw + sq * alpha);
        const double b1n = 2.0 * A * ((A - 1.0) - (A + 1.0) * cw);
        const double b2n = A * ((A + 1.0) - (A - 1.0) * cw - sq * alpha);
        const double a1n = -2.0 * ((A - 1.0) + (A + 1.0) * cw);
        const double a2n = (A + 1.0) + (A - 1.0) * cw - sq * alpha;
        b0 = (float)(b0n / a0); b1 = (float)(b1n / a0); b2 = (float)(b2n / a0);
        a1 = (float)(a1n / a0); a2 = (float)(a2n / a0);
    }

    void Biquad::makeHighShelf(double sr, double f0, double gainDb)
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * f0 / sr;
        const double cw = std::cos(w0), sw = std::sin(w0);
        const double alpha = sw / 2.0 * std::sqrt((A + 1.0 / A) * (1.0 / 1.0 - 1.0) + 2.0);
        const double sq = 2.0 * std::sqrt(A);
        const double a0 = (A + 1.0) - (A - 1.0) * cw + sq * alpha;
        const double b0n = A * ((A + 1.0) + (A - 1.0) * cw + sq * alpha);
        const double b1n = -2.0 * A * ((A - 1.0) + (A + 1.0) * cw);
        const double b2n = A * ((A + 1.0) + (A - 1.0) * cw - sq * alpha);
        const double a1n = 2.0 * ((A - 1.0) - (A + 1.0) * cw);
        const double a2n = (A + 1.0) - (A - 1.0) * cw - sq * alpha;
        b0 = (float)(b0n / a0); b1 = (float)(b1n / a0); b2 = (float)(b2n / a0);
        a1 = (float)(a1n / a0); a2 = (float)(a2n / a0);
    }

    void Biquad::makePeak(double sr, double f0, double q, double gainDb)
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * f0 / sr;
        const double cw = std::cos(w0), sw = std::sin(w0);
        const double alpha = sw / (2.0 * q);
        const double a0 = 1.0 + alpha / A;
        b0 = (float)((1.0 + alpha * A) / a0);
        b1 = (float)((-2.0 * cw) / a0);
        b2 = (float)((1.0 - alpha * A) / a0);
        a1 = (float)((-2.0 * cw) / a0);
        a2 = (float)((1.0 - alpha / A) / a0);
    }

    //==============================================================================
    void DistortionFx::prepare(double sr, int maxBlock)
    {
        sampleRate = sr;
        os2.initProcessing((size_t)maxBlock);
        os4.initProcessing((size_t)maxBlock);
        os2.reset();
        os4.reset();
        for (auto& d : dc) d.reset();
        lp[0] = lp[1] = 0.0f;
        dry.setSize(2, maxBlock);
    }

    double DistortionFx::latencySamples() const
    {
        if (os == nullptr)
            return 0.0;
        switch ((int)os->load())
        {
        case 1:  return os2.getLatencyInSamples();
        case 2:  return os4.getLatencyInSamples();
        default: return 0.0;
        }
    }

    void DistortionFx::process(juce::AudioBuffer<float>& buffer)
    {
        const int typeI = (int)type->load();
        const float driveV = drive->load();
        const float toneV = tone->load();
        const float mixV = mix->load();
        const int osI = (int)os->load();

        dry.makeCopyOf(buffer, true);

        const float g = 1.0f + driveV * driveV * 24.0f;
        const float toneCoef = 1.0f - (float)std::exp(
            -juce::MathConstants<double>::twoPi * (800.0 * std::pow(24.0, (double)toneV)) / sampleRate);

        // the shaper type is resolved once per block (no switch inside the sample loop)
        auto run = [&](juce::dsp::AudioBlock<float> blk, auto&& curve)
            {
                for (int ch = 0; ch < (int)blk.getNumChannels() && ch < 2; ++ch)
                {
                    auto* x = blk.getChannelPointer(ch);
                    for (int i = 0; i < (int)blk.getNumSamples(); ++i)
                    {
                        const float s = curve(x[i] * g);
                        lp[ch] += toneCoef * (s - lp[ch]);
                        x[i] = dc[ch].process(lp[ch]);   // DC blocker behind the shaper
                    }
                }
            };

        auto shape = [&](juce::dsp::AudioBlock<float> blk)
            {
                const auto& sinTab = SinTable::instance();
                switch (typeI)
                {
                case 1:  run(blk, [&](float s) { return sinTab.get(s * (1.7f / juce::MathConstants<float>::twoPi)); }); break; // wavefolder
                case 2:  run(blk, [](float s) { return softClip(s) * (s < 0.0f ? 0.72f : 1.0f); }); break;                  // asymmetric diode
                default: run(blk, [](float s) { return softClip(s); }); break;                                              // tanh
                }
            };

        juce::dsp::AudioBlock<float> block(buffer);
        if (osI == 1)
        {
            auto up = os2.processSamplesUp(block);
            shape(up);
            os2.processSamplesDown(block);
        }
        else if (osI == 2)
        {
            auto up = os4.processSamplesUp(block);
            shape(up);
            os4.processSamplesDown(block);
        }
        else
        {
            shape(block);
        }

        auto* l = buffer.getWritePointer(0);
        auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : l;
        const auto* dl = dry.getReadPointer(0);
        const auto* dr = dry.getNumChannels() > 1 ? dry.getReadPointer(1) : dl;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            l[i] = l[i] * mixV + dl[i] * (1.0f - mixV);
            r[i] = r[i] * mixV + dr[i] * (1.0f - mixV);
        }
    }

    //==============================================================================
    void CrushFx::process(juce::AudioBuffer<float>& buffer)
    {
        const int bitsI = juce::roundToInt(bits->load());
        const int divI = juce::jmax(1, juce::roundToInt(div->load()));
        const float mixV = mix->load();
        const bool quantize = bitsI < 16;
        const float levels = (float)juce::jmax(1, (1 << (bitsI - 1)) - 1);

        for (int ch = 0; ch < 2 && ch < buffer.getNumChannels(); ++ch)
        {
            auto* x = buffer.getWritePointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const float in = x[i];
                if (counter[ch] <= 0)
                {
                    counter[ch] = divI;
                    held[ch] = quantize ? std::round(in * levels) / levels : in;
                }
                --counter[ch];
                const float wet = dc[ch].process(held[ch]);
                x[i] = in + (wet - in) * mixV;
            }
        }
    }

    //==============================================================================
    void PhaserFx::process(juce::AudioBuffer<float>& buffer)
    {
        const float rateV = rate->load(), depthV = depth->load();
        const float fbV = fb->load(), mixV = mix->load();
        const int n = buffer.getNumSamples();

        const double fcMin = 150.0, fcMax = 4000.0;
        auto fcAt = [&](double ph)
            {
                const double lfo = std::sin(juce::MathConstants<double>::twoPi * ph);
                return fcMin * std::pow(fcMax / fcMin, 0.5 + 0.5 * (double)depthV * lfo);
            };
        const float lfoInc = rateV / (float)sampleRate;
        const float a0 = OnePoleAllpass::coefficientFor(sampleRate, fcAt(lfoPhase));
        const float a1 = OnePoleAllpass::coefficientFor(sampleRate, fcAt(lfoPhase + (double)lfoInc * n));
        lfoPhase += lfoInc * n;
        lfoPhase -= std::floor(lfoPhase);

        for (int ch = 0; ch < 2 && ch < buffer.getNumChannels(); ++ch)
        {
            auto* x = buffer.getWritePointer(ch);
            float fbv = fbState[ch];
            const float da = (a1 - a0) / (float)juce::jmax(1, n);
            float a = a0;
            for (int i = 0; i < n; ++i)
            {
                a += da;

                const float in = x[i];
                float y = in + fbv * fbV;
                for (auto& row : stages)
                    y = row[ch].processWith(y, a);
                fbv = softClip(y * 1.2f);

                x[i] = in * (1.0f - mixV) + y * mixV;
            }
            fbState[ch] = fbv;
        }

        for (auto& row : stages)
            for (auto& s : row)
                s.a = a1;   // keep the members in step with the end of the sweep
    }

    //==============================================================================
    void ChorusFx::process(juce::AudioBuffer<float>& buffer)
    {
        chorus.setRate(juce::jlimit(0.05f, 8.0f, rate->load()));   // rate in Hz
        chorus.setDepth(depth->load());
        chorus.setCentreDelay(10.0f + 40.0f * spread->load());
        chorus.setFeedback(0.25f);
        chorus.setMix(mix->load());

        // ProcessContextReplacing needs a named (lvalue) block
        juce::dsp::AudioBlock<float> block(buffer);
        chorus.process(juce::dsp::ProcessContextReplacing<float>(block));
    }

    //==============================================================================
    void EqFx::process(juce::AudioBuffer<float>& buffer)
    {
        const float vals[4] = { low->load(), mid->load(), midFreq->load(), high->load() };
        bool changed = false;
        for (int i = 0; i < 4; ++i)
            if (std::abs(vals[i] - last[i]) > 0.001f) { changed = true; last[i] = vals[i]; }

        if (changed)
        {
            // identical for both channels: compute once, copy the coefficients
            filt[0][0].makeLowShelf(sampleRate, 120.0, vals[0]);
            filt[0][1].makePeak(sampleRate, vals[2], 0.9, vals[1]);
            filt[0][2].makeHighShelf(sampleRate, 6000.0, vals[3]);
            for (int k = 0; k < 3; ++k)
            {
                auto& s = filt[0][k];
                auto& d = filt[1][k];
                d.b0 = s.b0; d.b1 = s.b1; d.b2 = s.b2; d.a1 = s.a1; d.a2 = s.a2;
            }
        }

        // completely flat: the filters are transparent, skip them (and clear their
        // state so nothing stale comes back when the EQ is used again)
        const bool flat = std::abs(vals[0]) < 0.01f && std::abs(vals[1]) < 0.01f && std::abs(vals[3]) < 0.01f;
        if (flat)
        {
            for (auto& f : filt)
                for (auto& b : f) b.reset();
            return;
        }

        for (int ch = 0; ch < 2 && ch < buffer.getNumChannels(); ++ch)
        {
            auto* x = buffer.getWritePointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                x[i] = filt[ch][2].process(filt[ch][1].process(filt[ch][0].process(x[i])));
        }
    }

    //==============================================================================
    void DelayFx::process(juce::AudioBuffer<float>& buffer, double bpm)
    {
        const int syncI = (int)sync->load();
        const float fbV = fb->load(), mixV = mix->load();

        float delaySec = time->load();
        if (syncI > 0)
        {
            static constexpr double factors[] = { 1.0, 1.0, 0.75, 0.5, 1.0 / 3.0, 0.25 };
            const double beat = 60.0 / (bpm > 10.0 ? bpm : 120.0);
            delaySec = (float)(beat * factors[syncI]);
        }

        const float target = (float)juce::jlimit(1.0, (double)(1 << 19) - 2.0, delaySec * sampleRate);
        if (std::abs(target - lastDelaySamples) > 0.01f)
        {
            line.setDelay(target);
            lastDelaySamples = target;
        }

        for (int ch = 0; ch < 2 && ch < buffer.getNumChannels(); ++ch)
        {
            auto* x = buffer.getWritePointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const float d = line.popSample(ch);
                line.pushSample(ch, x[i] + d * fbV);
                x[i] = x[i] + d * mixV;   // additive wet, dry stays untouched
            }
        }
    }

    //==============================================================================
    void ReverbFx::process(juce::AudioBuffer<float>& buffer)
    {
        const float cur[4] = { size->load(), damp->load(), width->load(), mix->load() };
        if (std::memcmp(cur, last, sizeof(cur)) != 0)
        {
            juce::dsp::Reverb::Parameters rp;
            rp.roomSize = cur[0];
            rp.damping = cur[1];
            rp.width = cur[2];
            rp.dryLevel = 1.0f;
            rp.wetLevel = cur[3];
            rp.freezeMode = 0.0f;
            reverb.setParameters(rp);
            std::memcpy(last, cur, sizeof(cur));
        }

        // ProcessContextReplacing needs a named (lvalue) block
        juce::dsp::AudioBlock<float> block(buffer);
        reverb.process(juce::dsp::ProcessContextReplacing<float>(block));
    }

    //==============================================================================
    void TubesFx::prepare(double sr, int maxBlock)
    {
        sampleRate = sr;
        os.initProcessing((size_t)maxBlock);
        os.reset();
        for (auto& d : dc) d.reset();
        for (auto& sh : shelf) sh.reset();
        lastBass = -999.0f;
        dry.setSize(2, maxBlock);
    }

    double TubesFx::latencySamples() const
    {
        return os.getLatencyInSamples();
    }

    void TubesFx::process(juce::AudioBuffer<float>& buffer)
    {
        const int typeI = (int)type->load();
        const float driveV = drive->load();
        const float biasV = bias->load();
        const float mixV = mix->load();
        const float bassV = bass->load();

        dry.makeCopyOf(buffer, true);

        // bass low-shelf: extra low end, the "warmth" fundament
        if (std::abs(bassV - lastBass) > 0.01f)
        {
            for (int ch = 0; ch < 2; ++ch)
                shelf[ch].makeLowShelf(sampleRate, 120.0, bassV);
            lastBass = bassV;
        }

        const float d = 1.0f + driveV * driveV * 9.0f;            // 1 .. 10
        const float pNorm = 1.0f / std::tanh(juce::jmin(d, 5.0f)); // pentode makeup
        const float b = biasV;
        const float bZero = b > 0.0f ? 1.0f - std::exp(-b) : -1.0f + std::exp(b);

        auto run = [&](juce::dsp::AudioBlock<float> blk, auto&& curve)
            {
                for (int ch = 0; ch < (int)blk.getNumChannels() && ch < 2; ++ch)
                {
                    auto* x = blk.getChannelPointer(ch);
                    for (int i = 0; i < (int)blk.getNumSamples(); ++i)
                        // DC blocker: bias + asymmetry create a DC component
                        x[i] = dc[ch].process(curve(x[i] * d));
                }
            };

        auto shape = [&](juce::dsp::AudioBlock<float> blk)
            {
                if (typeI == 0)
                {
                    // TRIODE: asymmetric curve (mainly 2nd harmonics = warm).
                    // Bias shifts the operating point; subtracting the curve
                    // value AT the bias re-centres small-signal output.
                    run(blk, [&](float s)
                        {
                            const float u = s + b;
                            const float y = u > 0.0f ? 1.0f - fastExpNeg(u) : -1.0f + fastExpNeg(-u);
                            return y - bZero;
                        });
                }
                else
                {
                    // PENTODE: symmetric tanh (odd harmonics = punch)
                    run(blk, [&](float s) { return fastTanh(s) * pNorm; });
                }
            };

        // 2x oversampling against aliasing of the nonlinear stage
        juce::dsp::AudioBlock<float> block(buffer);
        auto up = os.processSamplesUp(block);
        shape(up);
        os.processSamplesDown(block);

        // bass shelf after the tube, then dry/wet blend
        for (int ch = 0; ch < 2 && ch < buffer.getNumChannels(); ++ch)
        {
            auto* x = buffer.getWritePointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                x[i] = shelf[ch].process(x[i]);
        }

        auto* l = buffer.getWritePointer(0);
        auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : l;
        const auto* dl = dry.getReadPointer(0);
        const auto* dr = dry.getNumChannels() > 1 ? dry.getReadPointer(1) : dl;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            l[i] = l[i] * mixV + dl[i] * (1.0f - mixV);
            r[i] = r[i] * mixV + dr[i] * (1.0f - mixV);
        }
    }

    //==============================================================================
    void EffectChain::prepare(double sampleRate, int maxBlock, juce::AudioProcessorValueTreeState& state)
    {
        auto raw = [&](const juce::String& id) { return state.getRawParameterValue(id); };

        dist.type = raw(pid::fx("dist", "type"));
        dist.drive = raw(pid::fx("dist", "drive"));
        dist.tone = raw(pid::fx("dist", "tone"));
        dist.mix = raw(pid::fx("dist", "mix"));
        dist.os = raw(pid::fx("dist", "os"));
        crush.bits = raw(pid::fx("crush", "bits"));
        crush.div = raw(pid::fx("crush", "div"));
        crush.mix = raw(pid::fx("crush", "mix"));
        phaser.rate = raw(pid::fx("phaser", "rate"));
        phaser.depth = raw(pid::fx("phaser", "depth"));
        phaser.fb = raw(pid::fx("phaser", "fb"));
        phaser.mix = raw(pid::fx("phaser", "mix"));
        chorus.rate = raw(pid::fx("chorus", "rate"));
        chorus.depth = raw(pid::fx("chorus", "depth"));
        chorus.spread = raw(pid::fx("chorus", "spread"));
        chorus.mix = raw(pid::fx("chorus", "mix"));
        eq.low = raw(pid::fx("eq", "low"));
        eq.mid = raw(pid::fx("eq", "mid"));
        eq.midFreq = raw(pid::fx("eq", "midFreq"));
        eq.high = raw(pid::fx("eq", "high"));
        delayFx.time = raw(pid::fx("delay", "time"));
        delayFx.sync = raw(pid::fx("delay", "sync"));
        delayFx.fb = raw(pid::fx("delay", "fb"));
        delayFx.mix = raw(pid::fx("delay", "mix"));
        reverbFx.size = raw(pid::fx("reverb", "size"));
        reverbFx.damp = raw(pid::fx("reverb", "damp"));
        reverbFx.width = raw(pid::fx("reverb", "width"));
        reverbFx.mix = raw(pid::fx("reverb", "mix"));

        tubes.type = raw(pid::tubes("type"));
        tubes.drive = raw(pid::tubes("drive"));
        tubes.bias = raw(pid::tubes("bias"));
        tubes.bass = raw(pid::tubes("bass"));
        tubes.mix = raw(pid::tubes("mix"));

        bypass[0] = raw(pid::fx("dist", "bypass"));
        bypass[1] = raw(pid::fx("crush", "bypass"));
        bypass[2] = raw(pid::fx("phaser", "bypass"));
        bypass[3] = raw(pid::fx("chorus", "bypass"));
        bypass[4] = raw(pid::fx("eq", "bypass"));
        bypass[5] = raw(pid::fx("delay", "bypass"));
        bypass[6] = raw(pid::fx("reverb", "bypass"));
        bypass[7] = raw(pid::tubes("bypass"));

        dist.prepare(sampleRate, maxBlock);
        crush.prepare(maxBlock);
        phaser.prepare(sampleRate, maxBlock);
        tubes.prepare(sampleRate, maxBlock);

        const juce::dsp::ProcessSpec spec{ sampleRate, (juce::uint32)maxBlock, 2 };
        chorus.prepare(spec);
        eq.prepare(sampleRate, maxBlock);
        delayFx.prepare(spec);
        reverbFx.prepare(spec);
        limiter.prepare(spec);
        limiter.setThreshold(-1.0f);
        limiter.setRelease(120.0f);

        dryTmp.setSize(2, maxBlock);
        for (auto& g : slotGain)
        {
            g.reset(sampleRate, 0.015);
            g.setCurrentAndTargetValue(1.0f);
        }
    }

    void EffectChain::process(juce::AudioBuffer<float>& buffer, double bpm)
    {
        // fixed serial order: DIST > CRUSH > PHASER > CHORUS > EQ > DELAY > REVERB
        // > TUBES (warmth last, directly before the master limiter/sum)
        runSlot(slotGain[0], bypass[0], buffer, dryTmp, [&](juce::AudioBuffer<float>& b) { dist.process(b); });
        runSlot(slotGain[1], bypass[1], buffer, dryTmp, [&](juce::AudioBuffer<float>& b) { crush.process(b); });
        runSlot(slotGain[2], bypass[2], buffer, dryTmp, [&](juce::AudioBuffer<float>& b) { phaser.process(b); });
        runSlot(slotGain[3], bypass[3], buffer, dryTmp, [&](juce::AudioBuffer<float>& b) { chorus.process(b); });
        runSlot(slotGain[4], bypass[4], buffer, dryTmp, [&](juce::AudioBuffer<float>& b) { eq.process(b); });
        runSlot(slotGain[5], bypass[5], buffer, dryTmp, [&](juce::AudioBuffer<float>& b) { delayFx.process(b, bpm); });
        runSlot(slotGain[6], bypass[6], buffer, dryTmp, [&](juce::AudioBuffer<float>& b) { reverbFx.process(b); });
        runSlot(slotGain[7], bypass[7], buffer, dryTmp, [&](juce::AudioBuffer<float>& b) { tubes.process(b); });

        // master limiter: always-on safety net
        auto peakOf = [&buffer]()
            {
                float pk = 0.0f;
                for (int ch = 0; ch < juce::jmin(2, buffer.getNumChannels()); ++ch)
                    pk = juce::jmax(pk, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
                return pk;
            };

        const float before = peakOf();
        juce::dsp::AudioBlock<float> masterBlock(buffer);
        limiter.process(juce::dsp::ProcessContextReplacing<float>(masterBlock));
        const float after = peakOf();

        // only report when the limiter really pulled the level down
        limiterGrDb.store(before > 0.891f && after > 1.0e-6f
            ? juce::jmax(0.0f, juce::Decibels::gainToDecibels(before / after)) : 0.0f,
            std::memory_order_relaxed);
    }

    double EffectChain::tailSeconds() const
    {
        const bool delayOff = bypass[5] != nullptr && bypass[5]->load() > 0.5f;
        const bool reverbOff = bypass[6] != nullptr && bypass[6]->load() > 0.5f;
        if (delayOff && reverbOff)
            return 0.02;
        return 2.0 + (delayOff ? 0.0 : 1.5);
    }
}