#pragma once
#include <JuceHeader.h>
#include "ParameterIDs.h"

namespace p64
{
    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;
        const int v = 1; // parameter version hint

        auto flt = [&](const String& id, const String& name, NormalisableRange<float> r, float def)
            {
                layout.add(std::make_unique<AudioParameterFloat>(ParameterID{ id, v }, name, r, def));
            };

        auto choice = [&](const String& id, const String& name, const StringArray& items, int def)
            {
                layout.add(std::make_unique<AudioParameterChoice>(ParameterID{ id, v }, name, items, def));
            };

        auto bypass = [&](const char* slot)
            {
                layout.add(std::make_unique<AudioParameterBool>(
                    ParameterID{ pid::fx(slot, "bypass"), v },
                    String(slot).toUpperCase() + " Bypass", true));
            };

        // ---- operators -------------------------------------------------------
        const float ratios[4] = { 1.0f, 2.0f, 3.0f, 0.5f };
        const float levels[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
        const float atks[4] = { 0.005f, 0.002f, 0.002f, 0.002f };
        const float decs[4] = { 0.40f, 0.25f, 0.25f, 0.25f };
        const float sust[4] = { 0.80f, 0.35f, 0.35f, 0.35f };
        const float rels[4] = { 0.25f, 0.30f, 0.30f, 0.30f };

        for (int i = 0; i < 4; ++i)
        {
            const auto n = String(i + 1);

            choice(pid::op(i, "mode"), "Op" + n + " Mode", { "Ratio", "Fixed" }, 0);

            choice(pid::op(i, "wave"), "Op" + n + " Wave", { "Sine", "Half", "Abs", "Saw", "Square", "Tri" }, 0);

            NormalisableRange<float> rr(0.25f, 16.0f); rr.setSkewForCentre(1.0f);
            flt(pid::op(i, "ratio"), "Op" + n + " Ratio", rr, ratios[i]);

            NormalisableRange<float> fr(0.02f, 12000.0f); fr.setSkewForCentre(220.0f); fr.interval = 0.01f;
            flt(pid::op(i, "fixed"), "Op" + n + " Fixed Hz", fr, 220.0f);

            NormalisableRange<float> lv(0.0f, 1.0f); lv.interval = 0.01f;
            flt(pid::op(i, "level"), "Op" + n + " Out Level", lv, levels[i]);

            NormalisableRange<float> ar(0.001f, 5.0f); ar.setSkewForCentre(0.2f);
            flt(pid::op(i, "attack"), "Op" + n + " Attack", ar, atks[i]);

            NormalisableRange<float> dr(0.001f, 5.0f); dr.setSkewForCentre(0.3f);
            flt(pid::op(i, "decay"), "Op" + n + " Decay", dr, decs[i]);

            NormalisableRange<float> srng(0.0f, 1.0f); srng.interval = 0.01f;
            flt(pid::op(i, "sustain"), "Op" + n + " Sustain", srng, sust[i]);

            NormalisableRange<float> rl(0.005f, 8.0f); rl.setSkewForCentre(0.5f);
            flt(pid::op(i, "release"), "Op" + n + " Release", rl, rels[i]);
        }

        // ---- amp envelope ------------------------------------------------------
        NormalisableRange<float> aar(0.001f, 5.0f); aar.setSkewForCentre(0.2f);
        flt(pid::amp ("attack"), "Amp Attack", aar, 0.004f);
        NormalisableRange<float> adr(0.001f, 5.0f); adr.setSkewForCentre(0.3f);
        flt(pid::amp ("decay"), "Amp Decay", adr, 0.500f);
        NormalisableRange<float> asr(0.0f, 1.0f);  asr.interval = 0.01f;
        flt(pid::amp ("sustain"), "Amp Sustain", asr, 0.800f);
        NormalisableRange<float> arr(0.005f, 8.0f); arr.setSkewForCentre(0.5f);
        flt(pid::amp ("release"), "Amp Release", arr, 0.350f);

        layout.add(std::make_unique<AudioParameterBool>(ParameterID{ pid::amp("mono"), v }, "Mono", false));
        choice(pid::amp("bend"), "Pitch Bend Range", { "1", "2", "3", "5", "7", "12", "24" }, 1);
        layout.add(std::make_unique<AudioParameterBool>(ParameterID{ pid::amp("legato"), v }, "Glide Legato Only", false));
        NormalisableRange<float> glr(0.0f, 2.0f); glr.setSkewForCentre(0.2f);
        flt(pid::amp("glide"), "Glide Time", glr, 0.0f);

        // ---- performance modulation slots ---------------------------------------
        for (int i = 0; i < 4; ++i)
        {
            const auto n = String(i + 1);
            choice(pid::modSlot(i, "src"), "Mod" + n + " Source",
                { "Off", "Velocity", "ModWheel", "Aftertouch", "Key" }, 0);
            choice(pid::modSlot(i, "dst"), "Mod" + n + " Dest",
                { "Cutoff", "Op1 Level", "Op2 Level", "Op3 Level", "Op4 Level", "Pitch", "Volume" }, 0);
            flt(pid::modSlot(i, "amt"), "Mod" + n + " Amount", NormalisableRange<float>(-1.0f, 1.0f), 0.0f);
        }

        // ---- modulation matrix -------------------------------------------------
        NormalisableRange<float> mr(-1.0f, 1.0f); mr.interval = 0.01f;
        for (int s = 0; s < 4; ++s)
            for (int d = 0; d < 4; ++d)
                flt(pid::matrix(s, d), "Mtx S" + String(s + 1) + ">D" + String(d + 1), mr, 0.0f);

        // ---- filter (per voice, post-FM) ---------------------------------------
        choice(pid::filter("type"), "Filter Type", { "Off", "LP12", "LP24", "BP", "HP", "Notch" }, 0);
        NormalisableRange<float> fcut(20.0f, 20000.0f); fcut.setSkewForCentre(1000.0f);
        flt(pid::filter("cutoff"), "Filter Cutoff", fcut, 12000.0f);
        NormalisableRange<float> fres(0.5f, 12.0f); fres.setSkewForCentre(1.5f);
        flt(pid::filter("reso"), "Filter Reso", fres, 0.9f);
        flt(pid::filter("kbt"), "Filter Keytrack", NormalisableRange<float>(0.0f, 1.0f), 0.0f);
        flt(pid::filter("env"), "Filter Env Amount", NormalisableRange<float>(-4.0f, 4.0f), 0.0f);
        NormalisableRange<float> far(0.001f, 5.0f); far.setSkewForCentre(0.2f);
        flt(pid::filter("attack"), "Filter Attack", far, 0.005f);
        NormalisableRange<float> fdr(0.001f, 5.0f); fdr.setSkewForCentre(0.3f);
        flt(pid::filter("decay"), "Filter Decay", fdr, 0.30f);
        NormalisableRange<float> fsr(0.0f, 1.0f);  fsr.interval = 0.01f;
        flt(pid::filter("sustain"), "Filter Sustain", fsr, 0.50f);
        NormalisableRange<float> frr(0.005f, 8.0f); frr.setSkewForCentre(0.5f);
        flt(pid::filter("release"), "Filter Release", frr, 0.20f);

        // ---- lfos (global; env scales the LFO depth, defaults are transparent) --
        for (int l = 0; l < 2; ++l)
        {
            const auto n = String(l + 1);
            choice(pid::lfo(l, "wave"), "LFO" + n + " Wave", { "Sin", "Tri", "Saw", "Sqr", "S&H" }, 0);
            choice(pid::lfo(l, "sync"), "LFO" + n + " Sync", { "Free", "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16" }, 0);
            NormalisableRange<float> lr(0.02f, 20.0f); lr.setSkewForCentre(2.0f);
            flt(pid::lfo(l, "rate"), "LFO" + n + " Rate", lr, 5.0f);
            flt(pid::lfo(l, "pitch"), "LFO" + n + " Pitch", NormalisableRange<float>(-2.0f, 2.0f), 0.0f);
            flt(pid::lfo(l, "cutoff"), "LFO" + n + " Cutoff", NormalisableRange<float>(-3.0f, 3.0f), 0.0f);
            flt(pid::lfo(l, "trem"), "LFO" + n + " Trem", NormalisableRange<float>(0.0f, 1.0f), 0.0f);

            NormalisableRange<float> ear(0.001f, 5.0f); ear.setSkewForCentre(0.2f);
            flt(pid::lfo(l, "eA"), "LFO" + n + " Env A", ear, 0.001f);
            NormalisableRange<float> edr(0.001f, 5.0f); edr.setSkewForCentre(0.3f);
            flt(pid::lfo(l, "eD"), "LFO" + n + " Env D", edr, 0.001f);
            NormalisableRange<float> esr(0.0f, 1.0f);   esr.interval = 0.01f;
            flt(pid::lfo(l, "eS"), "LFO" + n + " Env S", esr, 1.0f);
            NormalisableRange<float> err(0.005f, 8.0f); err.setSkewForCentre(0.5f);
            flt(pid::lfo(l, "eR"), "LFO" + n + " Env R", err, 0.005f);
        }

        // ---- arpeggiator (global, 8 steps) --------------------------------------
        layout.add(std::make_unique<AudioParameterBool>(ParameterID{ pid::arp("on"), v }, "Arp On", false));
        layout.add(std::make_unique<AudioParameterBool>(ParameterID{ pid::arp("sync"), v }, "Arp Sync", false));
        choice(pid::arp("mode"), "Arp Mode", { "Up", "Down", "Up Down", "Random" }, 0);
        choice(pid::arp("rate"), "Arp Rate", { "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3);
        NormalisableRange<float> aor(1.0f, 4.0f); aor.interval = 1.0f;
        flt(pid::arp("octaves"), "Arp Octaves", aor, 1.0f);
        NormalisableRange<float> agr(0.05f, 1.0f); agr.interval = 0.01f;
        flt(pid::arp("gate"), "Arp Gate", agr, 0.5f);
        for (int i = 0; i < 8; ++i)
            layout.add(std::make_unique<AudioParameterBool>(
                ParameterID{ pid::arpStep(i), v }, "Arp Step " + String(i + 1), true));

        // ---- tubes (warmth stage, end of chain before the master sum) -----------
        layout.add(std::make_unique<AudioParameterBool>(ParameterID{ pid::tubes("bypass"), v }, "Tubes Bypass", true));
        choice(pid::tubes("type"), "Tubes Type", { "Triode", "Pentode" }, 0);
        flt(pid::tubes("drive"), "Tubes Drive", NormalisableRange<float>(0.0f, 1.0f), 0.35f);
        flt(pid::tubes("bias"), "Tubes Bias", NormalisableRange<float>(-0.5f, 0.5f), 0.0f);
        flt(pid::tubes("bass"), "Tubes Bass", NormalisableRange<float>(-6.0f, 6.0f), 1.5f);
        flt(pid::tubes("mix"), "Tubes Mix", NormalisableRange<float>(0.0f, 1.0f), 0.6f);

        // ---- fx ----------------------------------------------------------------
        for (auto* slot : { "dist", "crush", "phaser", "chorus", "eq", "delay", "reverb" })
            bypass(slot);

        choice(pid::fx("dist", "type"), "Dist Type", { "Tanh", "Fold", "Diode" }, 0);
        flt(pid::fx("dist", "drive"), "Dist Drive", NormalisableRange<float>(0.0f, 1.0f), 0.4f);
        flt(pid::fx("dist", "tone"), "Dist Tone", NormalisableRange<float>(0.0f, 1.0f), 0.7f);
        flt(pid::fx("dist", "mix"), "Dist Mix", NormalisableRange<float>(0.0f, 1.0f), 1.0f);
        choice(pid::fx("dist", "os"), "Dist Oversampling", { "Off", "2x", "4x" }, 0);

        NormalisableRange<float> bits(1.0f, 16.0f); bits.interval = 1.0f;
        flt(pid::fx("crush", "bits"), "Crush Bits", bits, 16.0f);
        NormalisableRange<float> div(1.0f, 64.0f);   div.interval = 1.0f;
        flt(pid::fx("crush", "div"), "Crush Rate Div", div, 1.0f);
        flt(pid::fx("crush", "mix"), "Crush Mix", NormalisableRange<float>(0.0f, 1.0f), 1.0f);

        NormalisableRange<float> prate(0.05f, 8.0f); prate.setSkewForCentre(1.0f);
        flt(pid::fx("phaser", "rate"), "Phaser Rate", prate, 0.6f);
        flt(pid::fx("phaser", "depth"), "Phaser Depth", NormalisableRange<float>(0.0f, 1.0f), 0.5f);
        flt(pid::fx("phaser", "fb"), "Phaser Feedback", NormalisableRange<float>(-0.9f, 0.9f), 0.4f);
        flt(pid::fx("phaser", "mix"), "Phaser Mix", NormalisableRange<float>(0.0f, 1.0f), 0.7f);

        flt(pid::fx("chorus", "rate"), "Chorus Rate", prate, 0.7f);
        flt(pid::fx("chorus", "depth"), "Chorus Depth", NormalisableRange<float>(0.0f, 1.0f), 0.3f);
        flt(pid::fx("chorus", "spread"), "Chorus Spread", NormalisableRange<float>(0.0f, 1.0f), 0.5f);
        flt(pid::fx("chorus", "mix"), "Chorus Mix", NormalisableRange<float>(0.0f, 1.0f), 0.5f);

        flt(pid::fx("eq", "low"), "EQ Low", NormalisableRange<float>(-24.0f, 24.0f), 0.0f);
        flt(pid::fx("eq", "mid"), "EQ Mid", NormalisableRange<float>(-24.0f, 24.0f), 0.0f);
        NormalisableRange<float> mf(100.0f, 8000.0f); mf.setSkewForCentre(1000.0f);
        flt(pid::fx("eq", "midFreq"), "EQ Mid Freq", mf, 1000.0f);
        flt(pid::fx("eq", "high"), "EQ High", NormalisableRange<float>(-24.0f, 24.0f), 0.0f);

        flt(pid::fx("delay", "time"), "Delay Time", NormalisableRange<float>(0.01f, 1.5f), 0.30f);
        choice(pid::fx("delay", "sync"), "Delay Sync", { "Free", "1/4", "1/8D", "1/8", "1/8T", "1/16" }, 0);
        flt(pid::fx("delay", "fb"), "Delay Feedback", NormalisableRange<float>(0.0f, 0.95f), 0.35f);
        flt(pid::fx("delay", "mix"), "Delay Mix", NormalisableRange<float>(0.0f, 1.0f), 0.25f);

        flt(pid::fx("reverb", "size"), "Reverb Size", NormalisableRange<float>(0.0f, 1.0f), 0.5f);
        flt(pid::fx("reverb", "damp"), "Reverb Damp", NormalisableRange<float>(0.0f, 1.0f), 0.5f);
        flt(pid::fx("reverb", "width"), "Reverb Width", NormalisableRange<float>(0.0f, 1.0f), 1.0f);
        flt(pid::fx("reverb", "mix"), "Reverb Mix", NormalisableRange<float>(0.0f, 1.0f), 0.25f);

        flt("master.width", "Stereo Width", NormalisableRange<float>(0.0f, 1.0f), 0.3f);
        flt("master.gain", "Master Gain", NormalisableRange<float>(-60.0f, 6.0f), -6.0f);

        return layout;
    }
}