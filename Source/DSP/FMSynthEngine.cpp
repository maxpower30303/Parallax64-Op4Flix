#include "FMSynthEngine.h"
#include "../Parameters/ParameterIDs.h"
#include <algorithm>

namespace p64
{
    void FMSynthEngine::attachParameters(juce::AudioProcessorValueTreeState& state)
    {
        for (int o = 0; o < 4; ++o)
        {
            auto& p = shared.op[o];
            p.mode = state.getRawParameterValue(pid::op(o, "mode"));
            p.wave = state.getRawParameterValue(pid::op(o, "wave"));
            p.ratio = state.getRawParameterValue(pid::op(o, "ratio"));
            p.fixed = state.getRawParameterValue(pid::op(o, "fixed"));
            p.level = state.getRawParameterValue(pid::op(o, "level"));
            p.attack = state.getRawParameterValue(pid::op(o, "attack"));
            p.decay = state.getRawParameterValue(pid::op(o, "decay"));
            p.sustain = state.getRawParameterValue(pid::op(o, "sustain"));
            p.release = state.getRawParameterValue(pid::op(o, "release"));
        }
        shared.amp.attack = state.getRawParameterValue(pid::amp ("attack"));
        shared.amp.decay = state.getRawParameterValue(pid::amp ("decay"));
        shared.amp.sustain = state.getRawParameterValue(pid::amp ("sustain"));
        shared.amp.release = state.getRawParameterValue(pid::amp ("release"));

        shared.filter.type = state.getRawParameterValue(pid::filter("type"));
        shared.filter.cutoff = state.getRawParameterValue(pid::filter("cutoff"));
        shared.filter.reso = state.getRawParameterValue(pid::filter("reso"));
        shared.filter.kbt = state.getRawParameterValue(pid::filter("kbt"));
        shared.filter.env = state.getRawParameterValue(pid::filter("env"));
        shared.filter.envs.attack = state.getRawParameterValue(pid::filter("attack"));
        shared.filter.envs.decay = state.getRawParameterValue(pid::filter("decay"));
        shared.filter.envs.sustain = state.getRawParameterValue(pid::filter("sustain"));
        shared.filter.envs.release = state.getRawParameterValue(pid::filter("release"));

        for (int l = 0; l < 2; ++l)
        {
            shared.lfo[l].wave = state.getRawParameterValue(pid::lfo(l, "wave"));
            shared.lfo[l].sync = state.getRawParameterValue(pid::lfo(l, "sync"));
            shared.lfo[l].rate = state.getRawParameterValue(pid::lfo(l, "rate"));
            shared.lfo[l].pitch = state.getRawParameterValue(pid::lfo(l, "pitch"));
            shared.lfo[l].cutoff = state.getRawParameterValue(pid::lfo(l, "cutoff"));
            shared.lfo[l].trem = state.getRawParameterValue(pid::lfo(l, "trem"));
            shared.lfo[l].envs.attack = state.getRawParameterValue(pid::lfo(l, "eA"));
            shared.lfo[l].envs.decay = state.getRawParameterValue(pid::lfo(l, "eD"));
            shared.lfo[l].envs.sustain = state.getRawParameterValue(pid::lfo(l, "eS"));
            shared.lfo[l].envs.release = state.getRawParameterValue(pid::lfo(l, "eR"));
        }

        shared.arp.on = state.getRawParameterValue(pid::arp("on"));
        shared.arp.sync = state.getRawParameterValue(pid::arp("sync"));
        shared.arp.mode = state.getRawParameterValue(pid::arp("mode"));
        shared.arp.rate = state.getRawParameterValue(pid::arp("rate"));
        shared.arp.octaves = state.getRawParameterValue(pid::arp("octaves"));
        shared.arp.gate = state.getRawParameterValue(pid::arp("gate"));
        for (int i = 0; i < 8; ++i)
            shared.arp.steps[i] = state.getRawParameterValue(pid::arpStep(i));

        for (int s = 0; s < 4; ++s)
            for (int d = 0; d < 4; ++d)
                shared.matrix[s * 4 + d] = state.getRawParameterValue(pid::matrix(s, d));

        shared.masterGain = state.getRawParameterValue("master.gain");
        for (int i = 0; i < 4; ++i)
        {
            shared.modSlot[i].src = state.getRawParameterValue(pid::modSlot(i, "src"));
            shared.modSlot[i].dst = state.getRawParameterValue(pid::modSlot(i, "dst"));
            shared.modSlot[i].amt = state.getRawParameterValue(pid::modSlot(i, "amt"));
        }
        shared.bend = state.getRawParameterValue(pid::amp("bend"));
        shared.legato = state.getRawParameterValue(pid::amp("legato"));
        shared.glide = state.getRawParameterValue(pid::amp("glide"));
        shared.width = state.getRawParameterValue("master.width");
        shared.mono = state.getRawParameterValue(pid::amp("mono"));
    }

    void FMSynthEngine::prepare(double sampleRate, int samplesPerBlock)
    {
        sr = sampleRate;
        synth.setCurrentPlaybackSampleRate(sampleRate);

        for (int l = 0; l < 2; ++l)
        {
            lfoBuf[l].assign((size_t)juce::jmax(1, samplesPerBlock), 0.0f);
            lfoOsc[l].phase = 0.0;
            lfoOsc[l].shValue = 0.0f;
            lfoOsc[l].rng.setSeed(l == 0 ? 1010101 : 2020202);

            lfoEnv[l].setSampleRate(sampleRate);
            Adsr::Parameters p;
            p.attack = shared.lfo[l].envs.attack->load();
            p.decay = shared.lfo[l].envs.decay->load();
            p.sustain = shared.lfo[l].envs.sustain->load();
            p.release = shared.lfo[l].envs.release->load();
            lfoEnv[l].setParameters(p);
            lfoEnv[l].reset();
            lfoEnv[l].noteOn();   // active from the start (defaults are transparent)
        }

        heldNotes.clear();
        pendingOffs.clear();
        heldNotes.reserve(128);
        pendingOffs.reserve(128);
        arpPitches.reserve(128);
        arpSeq.reserve(128 * 4);
        monoStack.clear();
        monoStack.reserve(128);
        legatoNotes.clear();
        legatoNotes.reserve(128);
        legatoHeld.clear();
        legatoHeld.reserve(128);
        playMidi.clear();
        playMidi.ensureSize(8192);
        arpAbsSample = 0;
        arpFrac = 0.0;
        arpPos = 0;
        arpSeqCounter = 0;
        lastArpOn = false;
        heldKeyCount = 0;

        gainSmooth.reset(sampleRate, 0.03);
        const float g = shared.masterGain != nullptr ? shared.masterGain->load() : -6.0f;
        gainSmooth.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(g));
        dcL.reset();
        dcR.reset();
    }

    void FMSynthEngine::render(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, double bpm,
        bool transportPlaying, double ppqQuarter)
    {
        const int n = buffer.getNumSamples();

        //==========================================================================
        // GLOBAL LFO ENVELOPES - legato aware:
        // retrigger only when the key count goes 0 -> 1, release only when the
        // LAST key is lifted (N -> 0). Overlapping fast notes no longer reset
        // the envelope mid-flight (that was the modulation-jump / mini-blip).
        //==========================================================================
        const int prevKeys = heldKeyCount;
        legatoNotes.clear();
        for (const auto md : midi)
        {
            const auto& msg = md.getMessage();

            if (msg.isNoteOn())
            {
                if (!legatoHeld.empty())
                    legatoNotes.push_back(msg.getNoteNumber());
                if (std::find(legatoHeld.begin(), legatoHeld.end(), msg.getNoteNumber()) == legatoHeld.end())
                    legatoHeld.push_back(msg.getNoteNumber());
            }
            else if (msg.isNoteOff())
            {
                legatoHeld.erase(std::remove(legatoHeld.begin(), legatoHeld.end(), msg.getNoteNumber()),
                    legatoHeld.end());
            }

            if (msg.isController() && msg.getControllerNumber() == 1)
                shared.modWheel.store((float)msg.getControllerValue() / 127.0f, std::memory_order_relaxed);
            else if (msg.isChannelPressure())
                shared.aftertouch.store((float)msg.getChannelPressureValue() / 127.0f, std::memory_order_relaxed);

            if (msg.isNoteOn())        ++heldKeyCount;
            else if (msg.isNoteOff())   heldKeyCount = juce::jmax(0, heldKeyCount - 1);
        }
        const int nowKeys = heldKeyCount;

        if (prevKeys == 0 && nowKeys > 0)
        {
            for (int l = 0; l < 2; ++l)
            {
                Adsr::Parameters p;
                p.attack = shared.lfo[l].envs.attack->load();
                p.decay = shared.lfo[l].envs.decay->load();
                p.sustain = shared.lfo[l].envs.sustain->load();
                p.release = shared.lfo[l].envs.release->load();
                lfoEnv[l].setParameters(p);
                lfoEnv[l].noteOn();
            }
        }
        else if (prevKeys > 0 && nowKeys == 0)
        {
            for (auto& e : lfoEnv)
                e.noteOff();
        }

        // advance both LFOs sample by sample (scaled by their envelope)
        for (int l = 0; l < 2; ++l)
        {
            if ((int)lfoBuf[l].size() < n)
                lfoBuf[l].resize((size_t)n);

            auto& P = shared.lfo[l];
            const int waveI = (int)P.wave->load(std::memory_order_relaxed);
            const int syncI = (int)P.sync->load(std::memory_order_relaxed);
            float rateHz = P.rate->load();

            if (syncI > 0)
            {
                static constexpr double factors[] = { 1.0, 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 0.0625 };
                rateHz = (float)((bpm > 10.0 ? bpm : 120.0) / 60.0 / factors[syncI]);
            }
            rateHz = juce::jlimit(0.02f, 20.0f, rateHz);

            const float inc = rateHz / (float)sr;
            auto& o = lfoOsc[l];

            for (int i = 0; i < n; ++i)
            {
                const double prev = o.phase;
                o.phase += inc;
                o.phase -= std::floor(o.phase);

                float v = 0.0f;
                switch (waveI)
                {
                case 1:  v = 4.0f * (float)std::fabs(o.phase - 0.5) - 1.0f; break;
                case 2:  v = 2.0f * (float)o.phase - 1.0f; break;
                case 3:  v = (o.phase < 0.5 ? 1.0f : -1.0f); break;
                case 4:
                    if (o.phase < prev)
                        o.shValue = o.rng.nextFloat() * 2.0f - 1.0f;
                    v = o.shValue;
                    break;
                default: v = SinTable::instance().get((float)o.phase); break;
                }

                lfoBuf[l][(size_t)i] = v * lfoEnv[l].getNextSample();
            }
            if (n > 0)
                shared.lfoUi[l].store(lfoBuf[l][(size_t)(n - 1)], std::memory_order_relaxed);
        }

        //==========================================================================
        // arpeggiator
        //==========================================================================
        const bool arpOn = shared.arp.on != nullptr && shared.arp.on->load() > 0.5f;

        for (const auto md : midi)
        {
            const auto& m = md.getMessage();
            if (m.isNoteOn())
            {
                const int p = m.getNoteNumber();
                const int v = (int)m.getVelocity();
                bool found = false;
                for (auto& hn : heldNotes)
                    if (hn.first == p) { hn.second = v; found = true; }
                if (!found)
                    heldNotes.push_back({ p, v });
                arpVel = juce::jlimit(1, 127, v);
            }
            else if (m.isNoteOff())
            {
                const int p = m.getNoteNumber();
                for (auto it = heldNotes.begin(); it != heldNotes.end(); ++it)
                    if (it->first == p) { heldNotes.erase(it); break; }
            }
        }

        playMidi.clear();

        if (!arpOn)
        {
            const bool mono = shared.mono != nullptr && shared.mono->load(std::memory_order_relaxed) > 0.5f;
            if (!mono)
            {
                monoStack.clear();
                playMidi.addEvents(midi, 0, -1, 0);   // no allocation once capacity is reserved
            }
            else
            {
                // MONO, last-note priority: releasing the sounding key while others
                // are still held re-triggers the previous one (voice 0 is the only
                // voice that accepts notes, so it is stolen softly).
                for (const auto md : midi)
                {
                    const auto& m = md.getMessage();
                    const int pos = md.samplePosition;
                    if (m.isNoteOn())
                    {
                        const int note = m.getNoteNumber();
                        monoStack.erase(std::remove(monoStack.begin(), monoStack.end(), note), monoStack.end());
                        monoStack.push_back(note);
                        playMidi.addEvent(m, pos);
                    }
                    else if (m.isNoteOff())
                    {
                        const int note = m.getNoteNumber();
                        auto it = std::find(monoStack.begin(), monoStack.end(), note);
                        if (it == monoStack.end())
                        {
                            playMidi.addEvent(m, pos);   // e.g. played before switching to MONO
                            continue;
                        }
                        const bool wasTop = (it == monoStack.end() - 1);
                        monoStack.erase(it);
                        if (!wasTop)
                            continue;                     // a background key: nothing to do
                        playMidi.addEvent(m, pos);
                        if (!monoStack.empty())
                            playMidi.addEvent(juce::MidiMessage::noteOn(m.getChannel(), monoStack.back(),
                                (juce::uint8)arpVel), pos);
                    }
                    else
                    {
                        playMidi.addEvent(m, pos);
                    }
                }
            }

            // HANG FIX: when the arp was just switched off, any notes it started
            // and whose gate note-off is still pending must receive that note-off
            // NOW - otherwise those voices sustain forever.
            if (lastArpOn)
            {
                for (auto& po : pendingOffs)
                    playMidi.addEvent(juce::MidiMessage::noteOff(1, po.second), 0);
                pendingOffs.clear();
            }
        }
        else
        {
            // pass everything through EXCEPT note on/off (arp generates those)
            for (const auto md : midi)
            {
                const auto& m = md.getMessage();
                if (!m.isNoteOn() && !m.isNoteOff())
                    playMidi.addEvent(m, md.samplePosition);
            }

            // inject due note-offs (gate tail of previous steps)
            const juce::uint64 blockEnd = arpAbsSample + (juce::uint64)n;
            for (auto it = pendingOffs.begin(); it != pendingOffs.end();)
            {
                if (it->first < blockEnd)
                {
                    const int off = (int)juce::jmin<juce::uint64>(
                        it->first - arpAbsSample, (juce::uint64)juce::jmax(0, n - 1));
                    playMidi.addEvent(juce::MidiMessage::noteOff(1, it->second), off);
                    it = pendingOffs.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            // expand held pitches over octaves
            const int octaves = shared.arp.octaves != nullptr
                ? juce::jlimit(1, 4, (int)shared.arp.octaves->load()) : 1;
            auto& pitches = arpPitches;
            auto& seq = arpSeq;
            pitches.clear();
            for (auto& hn : heldNotes)
                pitches.push_back(hn.first);
            std::sort(pitches.begin(), pitches.end());
            seq.clear();
            for (int o = 0; o < octaves; ++o)
                for (int p : pitches)
                    seq.push_back(p + 12 * o);
            const int seqLen = (int)seq.size();

            const int rateI = juce::jlimit(0, 7, (int)shared.arp.rate->load());
            static constexpr double beatsPerStep[8] = { 4.0, 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
            const double stepSamples = juce::jmax(8.0,
                (60.0 / (bpm > 10.0 ? bpm : 120.0)) * beatsPerStep[rateI] * sr);
            const double gateFrac = shared.arp.gate != nullptr
                ? juce::jlimit(0.05, 1.0, (double)shared.arp.gate->load()) : 0.5;
            const int modeI = (int)shared.arp.mode->load();

            // GRID SYNC: with SYNC on and the transport rolling, lock the step
            // clock to the host beat position - steps fire on the grid, even
            // across tempo changes (re-aligned every block).
            const bool wantSync = shared.arp.sync != nullptr
                && shared.arp.sync->load(std::memory_order_relaxed) > 0.5f;
            if (wantSync && transportPlaying && ppqQuarter >= 0.0)
            {
                const double stepLenQ = beatsPerStep[rateI];
                const double stepsElapsed = ppqQuarter / stepLenQ;
                const double whole = std::floor(stepsElapsed);
                arpPos = ((int)whole) % 8;
                arpSeqCounter = (int)whole;
                arpFrac = (stepsElapsed - whole) * stepSamples;
            }

            for (int i = 0; i < n; ++i)
            {
                arpFrac += 1.0;
                if (arpFrac < stepSamples)
                    continue;
                arpFrac -= stepSamples;

                const int stepIdx = arpPos % 8;
                ++arpPos;

                const bool stepOn = shared.arp.steps[stepIdx] != nullptr
                    && shared.arp.steps[stepIdx]->load() > 0.5f;
                if (!stepOn || seqLen == 0)
                    continue;

                int ni = 0;
                switch (modeI)
                {
                case 1:  ni = seqLen - 1 - (arpSeqCounter % seqLen); ++arpSeqCounter; break;
                case 2:
                {
                    const int per = seqLen > 1 ? 2 * seqLen - 2 : 1;
                    const int t = arpSeqCounter % per;
                    ni = (t < seqLen) ? t : per - t;
                    ++arpSeqCounter;
                    break;
                }
                case 3:  ni = arpRng.nextInt(seqLen); break;
                default: ni = arpSeqCounter % seqLen; ++arpSeqCounter; break;
                }

                const int note = seq[(size_t)ni];
                legatoNotes.push_back(note);   // arp steps glide into each other
                playMidi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8)arpVel), i);
                pendingOffs.push_back({ arpAbsSample + (juce::uint64)i
                                             + (juce::uint64)juce::jmax(16.0, stepSamples * gateFrac),
                                         note });
                if (pendingOffs.size() > 64)
                    pendingOffs.erase(pendingOffs.begin());
            }
        }

        lastArpOn = arpOn;
        arpAbsSample += (juce::uint64)n;

        synth.renderNextBlock(buffer, playMidi, 0, n);

        int active = 0;
        for (int i = 0; i < kNumVoices; ++i)
            if (voicePtrs[(size_t)i]->isVoiceActive())
                ++active;
        shared.activeVoices.store(active, std::memory_order_relaxed);

        if (shared.masterGain == nullptr)
            return;

        gainSmooth.setTargetValue(juce::Decibels::decibelsToGain(shared.masterGain->load()));

        auto* l = buffer.getWritePointer(0);
        auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : l;

        for (int i = 0; i < n; ++i)
        {
            const float g = gainSmooth.getNextValue();
            // master gain first, THEN the safety stage: turning MASTER down really
            // lowers the distortion (the old order clipped before the gain)
            l[i] = dcL.process(softKnee(l[i] * g));
            r[i] = dcR.process(softKnee(r[i] * g));
        }
    }
}