#pragma once
#include <JuceHeader.h>
#include <functional>
#include <vector>
#include "Parameters/ParameterIDs.h"

namespace p64::Presets
{
    // Factory bank v0.2.0: 64 slots, rebalanced for the current engine
    // (tamer modulation depths, aligned releases against release clicks,
    // filter / both LFOs incl. envelopes / ARP with grid sync used musically).

    struct Preset
    {
        const char* name;
        std::function<void(juce::AudioProcessorValueTreeState&)> apply;
    };

    inline void set(juce::AudioProcessorValueTreeState& s, const juce::String& id, float v)
    {
        if (auto* p = s.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(v));
    }

    inline void setAll(juce::AudioProcessorValueTreeState& s,
        std::initializer_list<std::pair<const char*, float>> list)
    {
        for (auto& [id, v] : list)
            set(s, id, v);
    }

    inline void resetToDefaults(juce::AudioProcessorValueTreeState& s)
    {
        for (auto* param : s.processor.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                ranged->setValueNotifyingHost(ranged->getDefaultValue());
    }

    //==============================================================================
    // user preset storage (message thread only)
    //==============================================================================
    inline juce::File userPresetDir()
    {
        auto d = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
            .getChildFile("Parallax64Op4Flix")
            .getChildFile("Patches");
        d.createDirectory();
        return d;
    }

    inline juce::String sanitizeName(juce::String n)
    {
        n = n.trim();
        juce::String out;
        for (auto ch : n)
            out += (ch == '/' || ch == '\\' || ch == ':' || ch == '*' || ch == '?'
                || ch == '"' || ch == '<' || ch == '>' || ch == '|') ? '_' : ch;
        return out.isEmpty() ? juce::String() : out.substring(0, juce::jmin(48, out.length()));
    }

    inline juce::String nextFreeUserName()
    {
        int i = 1;
        while (userPresetDir().getChildFile("User" + juce::String(i) + ".p64xml").existsAsFile())
            ++i;
        return "User" + juce::String(i);
    }

    inline std::vector<std::pair<juce::String, juce::File>> listUserPresets()
    {
        std::vector<std::pair<juce::String, juce::File>> out;
        auto files = userPresetDir().findChildFiles(juce::File::findFiles, false, "*.p64xml");
        for (auto& f : files)
            out.push_back({ f.getFileNameWithoutExtension(), f });
        std::sort(out.begin(), out.end(),
            [](auto& a, auto& b) { return a.first.compareNatural(b.first) < 0; });
        return out;
    }

    inline void saveUserPreset(juce::AudioProcessorValueTreeState& s, const juce::String& name)
    {
        auto state = s.copyState();
        state.setProperty("p64Version", 1, nullptr);
        if (auto xml = state.createXml())
            xml->writeTo(userPresetDir().getChildFile(name + ".p64xml"));
    }

    inline bool loadUserPreset(juce::AudioProcessorValueTreeState& s, const juce::File& f)
    {
        if (!f.existsAsFile())
            return false;
        auto xml = juce::parseXML(f);
        if (xml == nullptr)
            return false;
        auto vt = juce::ValueTree::fromXml(*xml);
        if (!vt.hasType(s.state.getType()))
            return false;
        s.replaceState(vt);
        return true;
    }

    //==============================================================================
    // factory bank
    //==============================================================================
    inline const std::vector<Preset>& factory()
    {
        static const std::vector<Preset> P =
        {
        { "00 Init Sine", [](auto& s) { setAll(s, {
            { "op1.level", 0.8f }, { "op1.release", 0.3f },
            { "amp.release", 0.3f } }); } },

            // ---------------- E-PIANO / KEYS ----------------
            { "01 Classic Tine", [](auto& s) { setAll(s, {
                { "matrix.s2d1", 0.5f },
                { "op1.level", 0.8f }, { "op1.release", 0.35f },
                { "op2.level", 0.35f }, { "op2.ratio", 14.0f }, { "op2.attack", 0.001f },
                { "op2.decay", 0.15f }, { "op2.sustain", 0.0f }, { "op2.release", 0.25f },
                { "amp.release", 0.35f },
                { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.25f },
                { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.15f } }); } },
            { "02 Hard Tine", [](auto& s) { setAll(s, {
                { "matrix.s2d1", 0.6f },
                { "op1.level", 0.8f }, { "op1.release", 0.3f },
                { "op2.level", 0.35f }, { "op2.ratio", 7.0f }, { "op2.attack", 0.001f },
                { "op2.decay", 0.2f }, { "op2.sustain", 0.0f }, { "op2.release", 0.2f },
                { "amp.release", 0.3f },
                { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.2f } }); } },
            { "03 DX Ride", [](auto& s) { setAll(s, {
                { "matrix.s2d1", 0.45f }, { "matrix.s4d1", 0.15f },
                { "op1.level", 0.8f }, { "op1.release", 0.5f },
                { "op2.level", 0.35f }, { "op2.ratio", 2.0f }, { "op2.attack", 0.3f },
                { "op2.decay", 1.5f }, { "op2.sustain", 0.55f },
                { "op4.level", 0.25f }, { "op4.ratio", 10.0f },
                { "amp.release", 0.5f },
                { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.25f } }); } },
            { "04 Bell Tine", [](auto& s) { setAll(s, {
                { "matrix.s2d1", 0.5f },
                { "op1.level", 0.78f }, { "op1.release", 0.5f },
                { "op2.level", 0.35f }, { "op2.ratio", 8.0f }, { "op2.attack", 0.001f },
                { "op2.decay", 0.35f }, { "op2.sustain", 0.0f }, { "op2.release", 0.3f },
                { "amp.release", 0.55f },
                { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.25f } }); } },
            { "05 Dirty EP", [](auto& s) { setAll(s, {
                { "matrix.s2d1", 0.7f },
                { "op1.level", 0.8f }, { "op1.release", 0.3f },
                { "op2.level", 0.4f }, { "op2.ratio", 3.0f }, { "op2.attack", 0.001f },
                { "op2.decay", 0.25f }, { "op2.sustain", 0.1f }, { "op2.release", 0.25f },
                { "amp.release", 0.3f },
                { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 11.0f }, { "fx.crush.mix", 0.3f },
                { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.15f } }); } },
            { "06 FM Clav", [](auto& s) { setAll(s, {
                { "matrix.s2d1", 0.7f }, { "matrix.s2d2", 0.25f },
                { "op1.level", 0.75f }, { "op1.attack", 0.001f }, { "op1.decay", 0.35f },
                { "op1.sustain", 0.15f }, { "op1.release", 0.12f },
                { "op2.level", 0.4f }, { "op2.ratio", 5.0f }, { "op2.attack", 0.001f },
                { "op2.decay", 0.1f }, { "op2.sustain", 0.0f }, { "op2.release", 0.1f },
                { "amp.decay", 0.35f }, { "amp.sustain", 0.25f }, { "amp.release", 0.18f },
                { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.2f }, { "fx.dist.mix", 0.3f } }); } },
            { "07 Harpsi FM", [](auto& s) { setAll(s, {
                { "matrix.s2d1", 0.7f }, { "matrix.s3d1", 0.3f },
                { "op1.level", 0.72f }, { "op1.attack", 0.001f }, { "op1.decay", 0.5f },
                { "op1.sustain", 0.06f }, { "op1.release", 0.1f },
                { "op2.level", 0.4f }, { "op2.ratio", 2.0f }, { "op2.attack", 0.001f },
                { "op2.decay", 0.2f }, { "op2.sustain", 0.0f }, { "op2.release", 0.12f },
                { "op3.level", 0.3f }, { "op3.ratio", 6.0f },
                { "amp.sustain", 0.08f }, { "amp.decay", 0.6f }, { "amp.release", 0.12f },
                { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f } }); } },
            { "08 Celeste", [](auto& s) { setAll(s, {
                { "matrix.s2d1", 0.3f },
                { "op1.level", 0.8f }, { "op1.release", 0.6f },
                { "op2.level", 0.3f }, { "op2.ratio", 4.0f }, { "op2.attack", 0.001f },
                { "op2.decay", 0.5f }, { "op2.sustain", 0.0f }, { "op2.release", 0.4f },
                { "op1.attack", 0.002f }, { "op1.decay", 2.2f }, { "op1.sustain", 0.2f },
                { "lfo1.pitch", 0.05f }, { "lfo1.rate", 4.5f },
                { "lfo1.eA", 0.3f }, { "lfo1.eR", 1.5f },
                { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
                { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.25f } }); } },

                // ---------------- BELLS / MALLETS ----------------
                { "09 Glass Bell", [](auto& s) { setAll(s, {
                    { "matrix.s1d1", 0.15f }, { "matrix.s2d1", 0.6f }, { "matrix.s3d1", 0.25f },
                    { "op1.level", 0.75f }, { "op1.attack", 0.002f }, { "op1.decay", 2.2f },
                    { "op1.sustain", 0.0f }, { "op1.release", 1.6f },
                    { "op2.level", 0.3f }, { "op2.ratio", 3.5f }, { "op2.release", 1.4f },
                    { "op3.level", 0.18f }, { "op3.ratio", 7.0f }, { "op3.release", 1.1f },
                    { "amp.sustain", 0.0f }, { "amp.decay", 2.2f }, { "amp.release", 1.6f },
                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.35f }, { "fx.reverb.size", 0.75f } }); } },
                { "10 Tubular", [](auto& s) { setAll(s, {
                    { "matrix.s2d1", 0.55f }, { "matrix.s3d1", 0.2f },
                    { "op1.level", 0.78f }, { "op1.release", 1.2f },
                    { "op2.level", 0.35f }, { "op2.ratio", 2.76f }, { "op2.release", 1.0f },
                    { "op3.level", 0.22f }, { "op3.ratio", 5.4f }, { "op3.release", 0.8f },
                    { "amp.sustain", 0.0f }, { "amp.decay", 1.6f }, { "amp.release", 1.3f },
                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f } }); } },
                { "11 Ice Bell", [](auto& s) { setAll(s, {
                    { "matrix.s2d1", 0.55f }, { "matrix.s3d1", 0.22f },
                    { "op1.level", 0.75f }, { "op1.release", 1.5f },
                    { "op2.level", 0.35f }, { "op2.ratio", 5.1f }, { "op2.release", 1.2f },
                    { "op3.level", 0.25f }, { "op3.ratio", 10.2f }, { "op3.release", 0.9f },
                    { "amp.sustain", 0.0f }, { "amp.decay", 2.0f }, { "amp.release", 1.5f },
                    { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 11.0f }, { "fx.crush.mix", 0.2f },
                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f } }); } },
                { "12 Gong", [](auto& s) { setAll(s, {
                    { "matrix.s1d1", 0.25f }, { "matrix.s2d1", 0.5f }, { "matrix.s3d1", 0.35f },
                    { "matrix.s2d2", 0.2f },
                    { "op1.level", 0.7f }, { "op1.ratio", 0.5f }, { "op1.release", 2.5f },
                    { "op2.level", 0.4f }, { "op2.ratio", 1.41f }, { "op2.release", 2.2f },
                    { "op3.level", 0.3f }, { "op3.ratio", 2.8f }, { "op3.release", 1.8f },
                    { "amp.attack", 0.01f }, { "amp.sustain", 0.0f }, { "amp.decay", 3.5f },
                    { "amp.release", 2.2f },
                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.45f }, { "fx.reverb.size", 0.85f } }); } },
                { "13 Chime", [](auto& s) { setAll(s, {
                    { "matrix.s2d1", 0.55f },
                    { "op1.level", 0.78f }, { "op1.ratio", 6.0f }, { "op1.release", 1.1f },
                    { "op2.level", 0.3f }, { "op2.release", 0.4f },
                    { "amp.sustain", 0.0f }, { "amp.decay", 1.3f }, { "amp.release", 1.1f },
                    { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.fb", 0.35f },
                    { "fx.delay.mix", 0.25f },
                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.25f } }); } },
                { "14 Kalimba FM", [](auto& s) { setAll(s, {
                    { "matrix.s2d1", 0.5f }, { "matrix.s3d1", 0.15f },
                    { "op1.level", 0.8f }, { "op1.release", 0.4f },
                    { "op2.level", 0.32f }, { "op2.ratio", 3.5f }, { "op2.release", 0.2f },
                    { "op3.level", 0.2f }, { "op3.ratio", 1.5f }, { "op3.release", 0.3f },
                    { "amp.sustain", 0.0f }, { "amp.decay", 0.5f }, { "amp.release", 0.25f },
                    { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 5.0f }, { "fx.delay.mix", 0.2f } }); } },
                { "15 Marimba FM", [](auto& s) { setAll(s, {
                    { "matrix.s2d1", 0.45f }, { "matrix.s3d1", 0.18f },
                    { "op1.level", 0.85f }, { "op1.release", 0.35f },
                    { "op2.level", 0.38f }, { "op2.ratio", 4.0f }, { "op2.release", 0.15f },
                    { "op3.mode", 1.0f }, { "op3.fixed", 800.0f }, { "op3.level", 0.0f },
                    { "amp.sustain", 0.0f }, { "amp.decay", 0.4f }, { "amp.release", 0.2f },
                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f } }); } },
                { "16 Vibes FM", [](auto& s) { setAll(s, {
                    { "matrix.s2d1", 0.4f },
                    { "op1.level", 0.8f }, { "op1.release", 0.8f },
                    { "op2.level", 0.3f }, { "op2.ratio", 3.0f }, { "op2.release", 0.5f },
                    { "op1.attack", 0.001f }, { "op1.decay", 1.5f }, { "op1.sustain", 0.1f },
                    { "lfo1.trem", 0.35f }, { "lfo1.rate", 5.0f }, { "lfo1.eR", 1.0f },
                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f } }); } },
                { "17 Koto FM", [](auto& s) { setAll(s, {
                    { "matrix.s2d1", 0.65f }, { "matrix.s2d2", 0.3f },
                    { "op1.level", 0.78f }, { "op1.release", 0.5f },
                    { "op2.level", 0.42f }, { "op2.ratio", 3.01f }, { "op2.release", 0.2f },
                    { "op1.attack", 0.001f }, { "op1.decay", 0.6f }, { "op1.sustain", 0.05f },
                    { "amp.sustain", 0.06f }, { "amp.decay", 0.6f }, { "amp.release", 0.25f },
                    { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 4.0f }, { "fx.delay.fb", 0.3f },
                    { "fx.delay.mix", 0.25f } }); } },

                    // ---------------- BASS ----------------
                    { "18 Growl Bass", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.7f }, { "matrix.s2d2", 0.3f }, { "matrix.s3d1", 0.25f },
                        { "op1.level", 0.9f }, { "op1.release", 0.12f },
                        { "op2.level", 0.45f }, { "op2.ratio", 0.5f }, { "op2.release", 0.12f },
                        { "op3.level", 0.25f }, { "op3.ratio", 1.5f }, { "op3.release", 0.12f },
                        { "amp.release", 0.12f },
                        { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.45f }, { "fx.dist.tone", 0.55f },
                        { "master.gain", -7.0f } }); } },
                    { "19 Acid FM", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.8f }, { "matrix.s2d2", 0.4f },
                        { "op1.level", 0.85f }, { "op1.release", 0.12f },
                        { "op2.level", 0.55f }, { "op2.release", 0.12f },
                        { "amp.release", 0.12f },
                        { "filter.type", 2.0f }, { "filter.cutoff", 420.0f }, { "filter.reso", 6.0f },
                        { "filter.env", 3.0f }, { "filter.attack", 0.001f }, { "filter.decay", 0.18f },
                        { "filter.sustain", 0.0f }, { "filter.release", 0.1f },
                        { "master.gain", -7.0f } }); } },
                    { "20 Sub Growl", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.55f },
                        { "op1.level", 1.0f }, { "op1.ratio", 0.5f }, { "op1.release", 0.15f },
                        { "op2.level", 0.35f }, { "op2.ratio", 1.0f }, { "op2.attack", 0.02f },
                        { "op2.decay", 1.2f }, { "op2.sustain", 0.4f }, { "op2.release", 0.15f },
                        { "amp.release", 0.15f },
                        { "filter.type", 1.0f }, { "filter.cutoff", 750.0f },
                        { "master.gain", -6.0f } }); } },
                    { "21 Snarl", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.7f }, { "matrix.s3d1", 0.4f }, { "matrix.s3d3", 0.25f },
                        { "op1.level", 0.85f }, { "op1.release", 0.15f },
                        { "op2.level", 0.5f }, { "op2.ratio", 1.5f }, { "op2.release", 0.15f },
                        { "amp.sustain", 0.5f }, { "amp.release", 0.15f },
                        { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 1.0f }, { "fx.dist.drive", 0.35f },
                        { "master.gain", -8.0f } }); } },
                    { "22 Wobble Bass", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.6f }, { "matrix.s2d2", 0.25f },
                        { "op1.level", 0.9f }, { "op1.release", 0.15f },
                        { "op2.level", 0.45f }, { "op2.ratio", 0.75f }, { "op2.release", 0.15f },
                        { "amp.release", 0.15f },
                        { "filter.type", 1.0f }, { "filter.cutoff", 480.0f }, { "filter.reso", 4.0f },
                        { "lfo1.wave", 2.0f }, { "lfo1.sync", 4.0f }, { "lfo1.cutoff", 1.6f },
                        { "lfo1.eS", 1.0f }, { "lfo1.eR", 0.4f },
                        { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.3f },
                        { "master.gain", -7.0f } }); } },
                    { "23 Digital Bass", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.45f }, { "matrix.s3d1", 0.35f },
                        { "op1.level", 0.9f }, { "op1.release", 0.12f },
                        { "op2.level", 0.38f }, { "op2.ratio", 2.0f }, { "op2.release", 0.12f },
                        { "op3.level", 0.35f }, { "op3.ratio", 4.0f }, { "op3.release", 0.12f },
                        { "amp.release", 0.12f },
                        { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 11.0f }, { "fx.crush.mix", 0.3f },
                        { "master.gain", -7.0f } }); } },
                    { "24 Rubber Bass", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.7f },
                        { "op1.level", 0.9f }, { "op1.release", 0.15f },
                        { "op2.level", 0.42f }, { "op2.ratio", 0.5f }, { "op2.attack", 0.03f },
                        { "op2.decay", 0.7f }, { "op2.sustain", 0.35f }, { "op2.release", 0.15f },
                        { "amp.release", 0.15f },
                        { "filter.type", 1.0f }, { "filter.cutoff", 620.0f }, { "filter.env", 1.2f },
                        { "filter.reso", 3.0f }, { "filter.decay", 0.35f }, { "filter.sustain", 0.35f } }); } },
                    { "25 Circuit Bass", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.6f }, { "matrix.s4d1", 0.25f },
                        { "op1.level", 0.9f }, { "op1.release", 0.12f },
                        { "op2.level", 0.45f }, { "op2.ratio", 2.02f }, { "op2.release", 0.12f },
                        { "op4.level", 0.3f }, { "op4.ratio", 5.99f }, { "op4.release", 0.1f },
                        { "amp.release", 0.12f },
                        { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 10.0f }, { "fx.crush.mix", 0.35f },
                        { "master.gain", -8.0f } }); } },
                    { "26 Punch Bass", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.55f },
                        { "op1.level", 0.95f }, { "op1.release", 0.15f },
                        { "op2.level", 0.38f }, { "op2.decay", 0.1f }, { "op2.sustain", 0.0f },
                        { "op2.release", 0.1f },
                        { "amp.release", 0.15f },
                        { "filter.type", 1.0f }, { "filter.cutoff", 1800.0f }, { "filter.env", 1.0f },
                        { "filter.decay", 0.12f }, { "filter.sustain", 0.5f } }); } },
                    { "27 Dark Circuit", [](auto& s) { setAll(s, {
                        { "matrix.s2d1", 0.7f }, { "matrix.s3d1", 0.3f }, { "matrix.s4d4", 0.3f },
                        { "op1.level", 0.9f }, { "op1.ratio", 0.5f }, { "op1.attack", 0.01f },
                        { "op1.release", 0.15f },
                        { "amp.release", 0.15f },
                        { "lfo1.wave", 3.0f }, { "lfo1.sync", 4.0f }, { "lfo1.cutoff", 0.7f },
                        { "lfo1.eR", 0.8f },
                        { "filter.type", 1.0f }, { "filter.cutoff", 520.0f }, { "filter.reso", 3.0f },
                        { "master.gain", -7.0f } }); } },

                        // ---------------- LEADS ----------------
                        { "28 Solo FM", [](auto& s) { setAll(s, {
                            { "matrix.s2d1", 0.4f }, { "matrix.s2d2", 0.18f },
                            { "op1.level", 0.85f }, { "op1.release", 0.35f },
                            { "op2.level", 0.42f }, { "op2.ratio", 2.0f }, { "op2.release", 0.35f },
                            { "amp.release", 0.35f },
                            { "lfo1.pitch", 0.09f }, { "lfo1.rate", 5.5f },
                            { "lfo1.eA", 0.25f }, { "lfo1.eR", 1.5f },
                            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.2f } }); } },
                        { "29 Scream Lead", [](auto& s) { setAll(s, {
                            { "matrix.s2d1", 0.75f }, { "matrix.s2d2", 0.45f }, { "matrix.s3d2", 0.3f },
                            { "op1.level", 0.85f }, { "op1.release", 0.2f },
                            { "op2.level", 0.5f }, { "op2.release", 0.2f },
                            { "op3.level", 0.35f }, { "op3.release", 0.2f },
                            { "amp.release", 0.2f },
                            { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 1.0f }, { "fx.dist.drive", 0.4f },
                            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 5.0f }, { "fx.delay.mix", 0.18f },
                            { "master.gain", -8.0f } }); } },
                        { "30 Bite Lead", [](auto& s) { setAll(s, {
                            { "matrix.s2d1", 0.6f }, { "matrix.s3d1", 0.3f },
                            { "op1.level", 0.85f }, { "op1.release", 0.25f },
                            { "op2.level", 0.42f }, { "op2.ratio", 3.0f }, { "op2.release", 0.25f },
                            { "op3.level", 0.32f }, { "op3.ratio", 0.75f }, { "op3.release", 0.25f },
                            { "amp.release", 0.25f },
                            { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 2.0f }, { "fx.dist.drive", 0.3f },
                            { "master.gain", -8.0f } }); } },
                        { "31 Hollow Lead", [](auto& s) { setAll(s, {
                            { "matrix.s2d1", 0.5f },
                            { "op1.level", 0.85f }, { "op1.release", 0.3f },
                            { "op2.level", 0.4f }, { "op2.ratio", 1.41f }, { "op2.release", 0.3f },
                            { "amp.release", 0.3f },
                            { "filter.type", 4.0f }, { "filter.cutoff", 2200.0f }, { "filter.reso", 1.5f },
                            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.25f } }); } },
                        { "32 Whistle", [](auto& s) { setAll(s, {
                            { "matrix.s2d1", 0.2f },
                            { "op1.level", 0.8f }, { "op1.release", 0.4f },
                            { "op2.level", 0.22f }, { "op2.ratio", 5.04f }, { "op2.release", 0.4f },
                            { "amp.attack", 0.03f }, { "amp.release", 0.4f },
                            { "lfo1.pitch", 0.06f }, { "lfo1.rate", 5.0f },
                            { "lfo1.eA", 0.4f }, { "lfo1.eR", 1.5f },
                            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f } }); } },
                        { "33 Digital Lead", [](auto& s) { setAll(s, {
                            { "matrix.s2d1", 0.5f }, { "matrix.s4d1", 0.25f },
                            { "op1.level", 0.85f }, { "op1.release", 0.25f },
                            { "op2.level", 0.42f }, { "op2.ratio", 2.0f }, { "op2.release", 0.25f },
                            { "op4.level", 0.35f }, { "op4.ratio", 5.0f }, { "op4.release", 0.2f },
                            { "amp.release", 0.25f },
                            { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 11.0f }, { "fx.crush.mix", 0.22f } }); } },
                        { "34 Nexus Arp", [](auto& s) { setAll(s, {
                            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 2.0f },
                            { "arp.rate", 5.0f }, { "arp.octaves", 2.0f }, { "arp.gate", 0.6f },
                            { "matrix.s2d1", 0.5f }, { "matrix.s3d1", 0.22f },
                            { "op1.level", 0.8f }, { "op1.release", 0.15f },
                            { "op2.level", 0.42f }, { "op2.ratio", 2.0f }, { "op2.release", 0.15f },
                            { "op3.level", 0.35f }, { "op3.ratio", 4.0f }, { "op3.release", 0.15f },
                            { "amp.release", 0.15f },
                            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 5.0f }, { "fx.delay.fb", 0.35f },
                            { "fx.delay.mix", 0.25f },
                            { "master.gain", -7.0f } }); } },
                        { "35 Sync Growl Lead", [](auto& s) { setAll(s, {
                            { "matrix.s2d1", 0.75f }, { "matrix.s2d2", 0.4f }, { "matrix.s3d3", 0.25f },
                            { "op1.level", 0.85f }, { "op1.release", 0.25f },
                            { "op2.level", 0.5f }, { "op2.ratio", 0.5f }, { "op2.release", 0.25f },
                            { "op3.level", 0.4f }, { "op3.ratio", 2.0f }, { "op3.release", 0.25f },
                            { "amp.release", 0.25f },
                            { "lfo1.wave", 1.0f }, { "lfo1.sync", 4.0f }, { "lfo1.pitch", 0.18f },
                            { "lfo1.eR", 1.0f },
                            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.4f },
                            { "master.gain", -9.0f } }); } },

                            // ---------------- BRASS / WIND ----------------
                            { "36 FM Brass", [](auto& s) { setAll(s, {
                                { "matrix.s2d1", 0.45f }, { "matrix.s2d2", 0.2f },
                                { "op1.level", 0.85f }, { "op1.release", 0.3f },
                                { "op2.level", 0.45f }, { "op2.attack", 0.08f }, { "op2.decay", 0.4f },
                                { "op2.sustain", 0.55f }, { "op2.release", 0.3f },
                                { "amp.attack", 0.04f }, { "amp.release", 0.3f },
                                { "lfo1.cutoff", 0.5f }, { "lfo1.rate", 4.5f },
                                { "lfo1.eA", 0.5f }, { "lfo1.eR", 1.2f },
                                { "filter.type", 1.0f }, { "filter.cutoff", 2400.0f },
                                { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.2f } }); } },
                            { "37 Trumpet FM", [](auto& s) { setAll(s, {
                                { "matrix.s2d1", 0.55f },
                                { "op1.level", 0.85f }, { "op1.release", 0.3f },
                                { "op2.level", 0.45f }, { "op2.attack", 0.03f }, { "op2.decay", 0.3f },
                                { "op2.sustain", 0.6f }, { "op2.release", 0.3f },
                                { "amp.attack", 0.02f }, { "amp.release", 0.3f },
                                { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.18f }, { "fx.dist.mix", 0.3f } }); } },
                            { "38 Horn Stab", [](auto& s) { setAll(s, {
                                { "matrix.s2d1", 0.6f }, { "matrix.s3d1", 0.25f },
                                { "op1.level", 0.85f }, { "op1.release", 0.25f },
                                { "op2.level", 0.45f }, { "op2.ratio", 1.5f }, { "op2.attack", 0.01f },
                                { "op2.decay", 0.25f }, { "op2.sustain", 0.35f }, { "op2.release", 0.25f },
                                { "op3.level", 0.28f }, { "op3.ratio", 2.0f }, { "op3.release", 0.25f },
                                { "amp.attack", 0.008f }, { "amp.decay", 0.3f }, { "amp.sustain", 0.45f },
                                { "amp.release", 0.25f },
                                { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.22f } }); } },
                            { "39 Flute FM", [](auto& s) { setAll(s, {
                                { "matrix.s2d1", 0.25f },
                                { "op1.level", 0.8f }, { "op1.release", 0.4f },
                                { "op2.level", 0.25f }, { "op2.ratio", 2.0f }, { "op2.release", 0.4f },
                                { "amp.attack", 0.07f }, { "amp.release", 0.4f },
                                { "lfo1.pitch", 0.06f }, { "lfo1.rate", 4.8f },
                                { "lfo1.eA", 0.5f }, { "lfo1.eR", 1.5f },
                                { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.32f } }); } },
                            { "40 Reed FM", [](auto& s) { setAll(s, {
                                { "matrix.s2d1", 0.45f }, { "matrix.s3d1", 0.15f },
                                { "op1.level", 0.8f }, { "op1.release", 0.3f },
                                { "op2.level", 0.42f }, { "op2.ratio", 1.0f }, { "op2.release", 0.3f },
                                { "op3.level", 0.18f }, { "op3.ratio", 3.0f }, { "op3.release", 0.3f },
                                { "amp.release", 0.3f },
                                { "lfo1.pitch", 0.05f }, { "lfo1.eA", 0.3f }, { "lfo1.eR", 1.2f },
                                { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.2f } }); } },
                            { "41 Pan Flute", [](auto& s) { setAll(s, {
                                { "matrix.s2d1", 0.3f },
                                { "op1.level", 0.8f }, { "op1.release", 0.45f },
                                { "op2.level", 0.28f }, { "op2.ratio", 3.0f }, { "op2.release", 0.45f },
                                { "amp.attack", 0.05f }, { "amp.sustain", 0.6f }, { "amp.release", 0.45f },
                                { "lfo1.trem", 0.3f }, { "lfo1.rate", 5.0f }, { "lfo1.eA", 0.4f }, { "lfo1.eR", 1.2f },
                                { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 4.0f }, { "fx.delay.mix", 0.15f },
                                { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.38f } }); } },

                                // ---------------- ORGAN / PADS ----------------
                                { "42 Drawbar FM", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.2f }, { "matrix.s3d1", 0.15f }, { "matrix.s4d1", 0.1f },
                                    { "op1.level", 0.8f }, { "op1.ratio", 0.5f }, { "op1.release", 0.2f },
                                    { "op2.level", 0.45f }, { "op2.ratio", 1.0f }, { "op2.release", 0.2f },
                                    { "op3.level", 0.35f }, { "op3.ratio", 2.0f }, { "op3.release", 0.2f },
                                    { "op4.level", 0.3f }, { "op4.ratio", 3.0f }, { "op4.release", 0.2f },
                                    { "amp.release", 0.2f },
                                    { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f } }); } },
                                { "43 Church Organ", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.2f }, { "matrix.s3d1", 0.15f },
                                    { "op1.level", 0.85f }, { "op1.ratio", 1.0f }, { "op1.release", 0.3f },
                                    { "op2.level", 0.45f }, { "op2.ratio", 2.0f }, { "op2.release", 0.3f },
                                    { "op3.level", 0.35f }, { "op3.ratio", 4.0f }, { "op3.release", 0.3f },
                                    { "amp.attack", 0.05f }, { "amp.release", 0.3f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.42f }, { "fx.reverb.size", 0.85f } }); } },
                                { "44 Glass Drone", [](auto& s) { setAll(s, {
                                    { "matrix.s1d2", 0.4f }, { "matrix.s2d3", 0.4f }, { "matrix.s3d4", 0.4f },
                                    { "matrix.s4d1", 0.4f }, { "matrix.s2d1", 0.2f }, { "matrix.s4d4", 0.15f },
                                    { "op1.level", 0.42f }, { "op2.level", 0.42f }, { "op3.level", 0.42f },
                                    { "op4.level", 0.42f },
                                    { "op3.ratio", 2.02f }, { "op4.ratio", 0.5f },
                                    { "amp.attack", 1.5f }, { "amp.sustain", 0.9f }, { "amp.release", 2.2f },
                                    { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.35f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.42f }, { "fx.reverb.size", 0.7f },
                                    { "master.gain", -9.0f } }); } },
                                { "45 Solar Pad", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.35f }, { "matrix.s3d1", 0.2f },
                                    { "op1.level", 0.6f }, { "op1.release", 1.8f },
                                    { "op2.level", 0.35f }, { "op2.ratio", 1.5f }, { "op2.release", 1.8f },
                                    { "op3.level", 0.3f }, { "op3.ratio", 4.0f }, { "op3.release", 1.8f },
                                    { "amp.attack", 1.1f }, { "amp.sustain", 0.85f }, { "amp.release", 1.8f },
                                    { "lfo1.wave", 0.0f }, { "lfo1.sync", 2.0f }, { "lfo1.cutoff", 0.7f },
                                    { "lfo1.eA", 1.5f }, { "lfo1.eR", 1.5f },
                                    { "filter.type", 1.0f }, { "filter.cutoff", 1700.0f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.38f } }); } },
                                { "46 Choir FM", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.3f }, { "matrix.s3d1", 0.15f },
                                    { "op1.level", 0.65f }, { "op1.release", 1.1f },
                                    { "op2.level", 0.32f }, { "op2.ratio", 2.0f }, { "op2.release", 1.1f },
                                    { "op3.level", 0.22f }, { "op3.ratio", 3.01f }, { "op3.release", 1.1f },
                                    { "amp.attack", 0.55f }, { "amp.sustain", 0.85f }, { "amp.release", 1.1f },
                                    { "lfo1.pitch", 0.045f }, { "lfo1.rate", 4.2f },
                                    { "lfo1.eA", 1.0f }, { "lfo1.eR", 2.0f },
                                    { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.35f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.42f } }); } },
                                { "47 Ice Pad", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.45f }, { "matrix.s3d1", 0.28f },
                                    { "op1.level", 0.55f }, { "op1.release", 2.5f },
                                    { "op2.level", 0.32f }, { "op2.ratio", 3.0f }, { "op2.release", 2.5f },
                                    { "op3.level", 0.28f }, { "op3.ratio", 6.0f }, { "op3.release", 2.5f },
                                    { "amp.attack", 1.6f }, { "amp.sustain", 0.8f }, { "amp.release", 2.5f },
                                    { "lfo1.wave", 1.0f }, { "lfo1.sync", 3.0f }, { "lfo1.cutoff", 0.9f },
                                    { "lfo1.eA", 1.2f }, { "lfo1.eR", 1.5f },
                                    { "filter.type", 1.0f }, { "filter.cutoff", 2600.0f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.45f }, { "fx.reverb.size", 0.8f },
                                    { "master.gain", -7.0f } }); } },
                                { "48 Sci-Fi Sweep", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.5f }, { "matrix.s3d1", 0.3f },
                                    { "op1.level", 0.55f }, { "op1.release", 2.0f },
                                    { "op2.level", 0.38f }, { "op2.ratio", 1.41f }, { "op2.release", 2.0f },
                                    { "op3.level", 0.32f }, { "op3.ratio", 4.0f }, { "op3.release", 2.0f },
                                    { "amp.attack", 2.4f }, { "amp.sustain", 0.8f }, { "amp.release", 1.8f },
                                    { "lfo1.wave", 2.0f }, { "lfo1.sync", 2.0f }, { "lfo1.cutoff", 1.5f },
                                    { "lfo1.eA", 2.0f }, { "lfo1.eD", 1.5f }, { "lfo1.eS", 0.45f }, { "lfo1.eR", 2.0f },
                                    { "filter.type", 1.0f }, { "filter.cutoff", 1100.0f }, { "filter.reso", 3.0f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.38f } }); } },
                                { "49 Warm Drift", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.25f },
                                    { "op1.level", 0.65f }, { "op1.release", 1.6f },
                                    { "op2.level", 0.28f }, { "op2.ratio", 0.5f }, { "op2.release", 1.6f },
                                    { "amp.attack", 0.85f }, { "amp.sustain", 0.85f }, { "amp.release", 1.6f },
                                    { "lfo1.pitch", 0.035f }, { "lfo1.rate", 0.3f },
                                    { "lfo1.eA", 2.0f }, { "lfo1.eR", 2.0f },
                                    { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.4f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.32f } }); } },
                                { "50 Metallic Pad", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.4f }, { "matrix.s3d1", 0.2f }, { "matrix.s4d4", 0.2f },
                                    { "op1.level", 0.55f }, { "op1.release", 2.0f },
                                    { "op2.level", 0.38f }, { "op2.ratio", 3.53f }, { "op2.release", 2.0f },
                                    { "op3.level", 0.28f }, { "op3.ratio", 7.21f }, { "op3.release", 2.0f },
                                    { "amp.attack", 1.3f }, { "amp.sustain", 0.8f }, { "amp.release", 2.0f },
                                    { "lfo1.trem", 0.2f }, { "lfo1.sync", 3.0f }, { "lfo1.eR", 1.5f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.42f } }); } },
                                { "51 Breathe Pad", [](auto& s) { setAll(s, {
                                    { "matrix.s2d1", 0.35f },
                                    { "op1.level", 0.6f }, { "op1.release", 2.2f },
                                    { "op2.level", 0.32f }, { "op2.ratio", 1.0f }, { "op2.release", 2.2f },
                                    { "amp.attack", 1.8f }, { "amp.sustain", 0.8f }, { "amp.release", 2.2f },
                                    { "lfo1.trem", 0.5f }, { "lfo1.rate", 0.25f },
                                    { "lfo1.eA", 2.0f }, { "lfo1.eR", 2.0f },
                                    { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.45f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.38f } }); } },
                                { "52 Night Sky", [](auto& s) { setAll(s, {
                                    { "matrix.s1d2", 0.35f }, { "matrix.s2d1", 0.3f }, { "matrix.s3d1", 0.22f },
                                    { "op1.level", 0.5f }, { "op1.release", 3.0f },
                                    { "op2.level", 0.38f }, { "op2.ratio", 2.0f }, { "op2.release", 3.0f },
                                    { "op3.level", 0.28f }, { "op3.ratio", 6.0f }, { "op3.release", 3.0f },
                                    { "amp.attack", 2.2f }, { "amp.sustain", 0.85f }, { "amp.release", 3.0f },
                                    { "lfo1.wave", 4.0f }, { "lfo1.sync", 2.0f }, { "lfo1.cutoff", 0.7f },
                                    { "lfo1.eR", 1.5f },
                                    { "filter.type", 1.0f }, { "filter.cutoff", 2400.0f },
                                    { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.fb", 0.4f },
                                    { "fx.delay.mix", 0.25f },
                                    { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.45f },
                                    { "master.gain", -8.0f } }); } },

                                    // ---------------- PLUCK / FX ----------------
                                    { "53 Glass Pluck", [](auto& s) { setAll(s, {
                                        { "matrix.s2d1", 0.55f },
                                        { "op1.level", 0.8f }, { "op1.release", 0.3f },
                                        { "op2.level", 0.38f }, { "op2.ratio", 4.98f }, { "op2.attack", 0.001f },
                                        { "op2.decay", 0.18f }, { "op2.sustain", 0.0f }, { "op2.release", 0.2f },
                                        { "op1.attack", 0.001f }, { "op1.decay", 0.8f }, { "op1.sustain", 0.1f },
                                        { "amp.release", 0.3f },
                                        { "filter.type", 1.0f }, { "filter.cutoff", 2200.0f }, { "filter.env", 1.4f },
                                        { "filter.attack", 0.001f }, { "filter.decay", 0.22f }, { "filter.sustain", 0.35f },
                                        { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 5.0f }, { "fx.delay.mix", 0.2f } }); } },
                                    { "54 Rain Drop", [](auto& s) { setAll(s, {
                                        { "matrix.s2d1", 0.6f }, { "matrix.s3d1", 0.15f },
                                        { "op1.level", 0.7f }, { "op1.release", 0.25f },
                                        { "op2.level", 0.38f }, { "op2.ratio", 6.3f }, { "op2.release", 0.2f },
                                        { "op3.mode", 1.0f }, { "op3.fixed", 2200.0f }, { "op3.level", 0.0f },
                                        { "amp.sustain", 0.0f }, { "amp.decay", 0.3f }, { "amp.release", 0.25f },
                                        { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 5.0f }, { "fx.delay.fb", 0.45f },
                                        { "fx.delay.mix", 0.35f },
                                        { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.28f } }); } },
                                    { "55 Game Arp", [](auto& s) { setAll(s, {
                                        { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 3.0f },
                                        { "arp.rate", 4.0f }, { "arp.octaves", 2.0f }, { "arp.gate", 0.5f },
                                        { "matrix.s2d1", 0.6f },
                                        { "op1.level", 0.8f }, { "op1.release", 0.12f },
                                        { "op2.level", 0.45f }, { "op2.ratio", 2.0f }, { "op2.release", 0.12f },
                                        { "amp.decay", 0.2f }, { "amp.sustain", 0.3f }, { "amp.release", 0.12f },
                                        { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 7.0f }, { "fx.crush.mix", 0.4f },
                                        { "master.gain", -7.0f } }); } },
                                    { "56 Laser Zap", [](auto& s) { setAll(s, {
                                        { "matrix.s2d1", 0.8f },
                                        { "op1.level", 0.85f }, { "op1.release", 0.18f },
                                        { "op2.level", 0.5f }, { "op2.release", 0.22f },
                                        { "op1.attack", 0.001f }, { "op1.decay", 0.18f }, { "op1.sustain", 0.0f },
                                        { "op2.attack", 0.001f }, { "op2.decay", 0.22f }, { "op2.sustain", 0.0f },
                                        { "amp.sustain", 0.0f }, { "amp.decay", 0.2f }, { "amp.release", 0.18f },
                                        { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.4f },
                                        { "fx.delay.bypass", 0.0f }, { "fx.delay.time", 0.12f }, { "fx.delay.fb", 0.4f },
                                        { "fx.delay.mix", 0.3f },
                                        { "master.gain", -7.0f } }); } },
                                    { "57 Riser", [](auto& s) { setAll(s, {
                                        { "matrix.s2d1", 0.7f }, { "matrix.s3d1", 0.4f }, { "matrix.s4d4", 0.35f },
                                        { "op1.level", 0.7f }, { "op1.release", 0.4f },
                                        { "op2.level", 0.5f }, { "op2.ratio", 2.0f }, { "op2.release", 0.4f },
                                        { "op3.level", 0.4f }, { "op3.ratio", 3.5f }, { "op3.release", 0.4f },
                                        { "amp.attack", 2.8f }, { "amp.sustain", 0.9f }, { "amp.release", 0.4f },
                                        { "lfo1.wave", 2.0f }, { "lfo1.sync", 1.0f }, { "lfo1.pitch", 0.45f },
                                        { "lfo1.eA", 2.5f }, { "lfo1.eD", 0.1f }, { "lfo1.eS", 1.0f }, { "lfo1.eR", 0.6f },
                                        { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.4f },
                                        { "master.gain", -9.0f } }); } },
                                    { "58 Retro Beep", [](auto& s) { setAll(s, {
                                        { "op1.level", 0.75f }, { "op1.ratio", 1.0f }, { "op1.release", 0.08f },
                                        { "amp.attack", 0.001f }, { "amp.decay", 0.1f }, { "amp.sustain", 0.65f },
                                        { "amp.release", 0.08f },
                                        { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 6.0f }, { "fx.crush.mix", 0.5f },
                                        { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 4.0f }, { "fx.delay.mix", 0.22f } }); } },
                                    { "59 Data Arp", [](auto& s) { setAll(s, {
                                        { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 3.0f },
                                        { "arp.rate", 5.0f }, { "arp.octaves", 1.0f }, { "arp.gate", 0.4f },
                                        { "matrix.s2d1", 0.5f },
                                        { "op1.level", 0.75f }, { "op1.release", 0.1f },
                                        { "op2.level", 0.4f }, { "op2.ratio", 3.99f }, { "op2.release", 0.1f },
                                        { "amp.release", 0.1f },
                                        { "lfo1.wave", 4.0f }, { "lfo1.sync", 5.0f }, { "lfo1.trem", 0.35f },
                                        { "lfo1.eR", 1.0f },
                                        { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 8.0f }, { "fx.crush.mix", 0.4f },
                                        { "master.gain", -8.0f } }); } },
                                    { "60 Wind Chimes", [](auto& s) { setAll(s, {
                                        { "matrix.s2d1", 0.55f }, { "matrix.s3d1", 0.25f },
                                        { "op1.level", 0.75f }, { "op1.release", 1.6f },
                                        { "op2.level", 0.38f }, { "op2.ratio", 4.2f }, { "op2.release", 1.2f },
                                        { "op3.level", 0.28f }, { "op3.ratio", 9.7f }, { "op3.release", 1.0f },
                                        { "op1.attack", 0.001f }, { "op1.decay", 1.8f }, { "op1.sustain", 0.0f },
                                        { "amp.sustain", 0.0f }, { "amp.decay", 1.8f }, { "amp.release", 1.6f },
                                        { "fx.delay.bypass", 0.0f }, { "fx.delay.time", 0.4f }, { "fx.delay.fb", 0.45f },
                                        { "fx.delay.mix", 0.32f },
                                        { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.38f } }); } },

                                        // ---------------- PERCUSSION ----------------
                                        { "61 FM Kick", [](auto& s) { setAll(s, {
                                            { "matrix.s2d1", 0.8f },
                                            { "op1.level", 1.0f }, { "op1.release", 0.15f },
                                            { "op2.level", 0.55f }, { "op2.decay", 0.05f }, { "op2.sustain", 0.0f },
                                            { "op2.release", 0.1f },
                                            { "op1.attack", 0.001f }, { "op1.decay", 0.22f }, { "op1.sustain", 0.0f },
                                            { "amp.sustain", 0.0f }, { "amp.decay", 0.26f }, { "amp.release", 0.12f },
                                            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.25f }, { "fx.dist.mix", 0.3f },
                                            { "master.gain", -6.0f } }); } },
                                        { "62 FM Snare", [](auto& s) { setAll(s, {
                                            { "matrix.s2d1", 0.7f }, { "matrix.s3d1", 0.5f },
                                            { "op1.level", 0.8f }, { "op1.release", 0.14f },
                                            { "op2.level", 0.45f }, { "op2.ratio", 1.0f }, { "op2.decay", 0.07f },
                                            { "op2.sustain", 0.0f }, { "op2.release", 0.1f },
                                            { "op3.level", 0.42f }, { "op3.ratio", 4.7f }, { "op3.decay", 0.13f },
                                            { "op3.sustain", 0.0f }, { "op3.release", 0.12f },
                                            { "amp.sustain", 0.0f }, { "amp.decay", 0.16f }, { "amp.release", 0.14f },
                                            { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 10.0f }, { "fx.crush.mix", 0.3f },
                                            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.18f },
                                            { "master.gain", -7.0f } }); } },
                                        { "63 Metal Hat", [](auto& s) { setAll(s, {
                                            { "matrix.s1d1", 0.35f }, { "matrix.s2d1", 0.7f }, { "matrix.s3d1", 0.55f },
                                            { "op1.level", 0.7f }, { "op1.ratio", 3.0f }, { "op1.release", 0.06f },
                                            { "op2.level", 0.5f }, { "op2.ratio", 5.4f }, { "op2.decay", 0.05f },
                                            { "op2.sustain", 0.0f }, { "op2.release", 0.05f },
                                            { "op3.level", 0.45f }, { "op3.ratio", 8.9f }, { "op3.decay", 0.04f },
                                            { "op3.sustain", 0.0f }, { "op3.release", 0.04f },
                                            { "amp.sustain", 0.0f }, { "amp.decay", 0.07f }, { "amp.release", 0.06f },
                                            { "filter.type", 4.0f }, { "filter.cutoff", 4000.0f },
                                            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.35f }, { "fx.dist.mix", 0.4f },
                                            { "master.gain", -8.0f } }); } },

                                        // ---------------- NEW IN 0.3.91: WAVES / MOD / MONO / WIDTH ----------------
                                        { "64 Wheel Saw Brass", [](auto& s) { setAll(s, {
                                            { "op1.level", 0.75f }, { "op1.attack", 0.03f }, { "op1.release", 0.2f },
                                            { "op2.wave", 3.0f }, { "op2.level", 0.7f }, { "op2.attack", 0.05f },
                                            { "op2.sustain", 0.7f }, { "op2.release", 0.2f },
                                            { "matrix.s2d1", 0.4f },
                                            { "mod1.src", 2.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 1.0f },
                                            { "mod2.src", 1.0f }, { "mod2.dst", 6.0f }, { "mod2.amt", 0.35f },
                                            { "filter.type", 1.0f }, { "filter.cutoff", 3500.0f },
                                            { "amp.attack", 0.04f }, { "amp.release", 0.25f },
                                            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.18f } }); } },
                                        { "65 Square Glide Lead", [](auto& s) { setAll(s, {
                                            { "amp.mono", 1.0f }, { "amp.glide", 0.12f },
                                            { "op1.wave", 4.0f }, { "op1.level", 0.6f }, { "op1.release", 0.2f },
                                            { "op2.level", 0.3f }, { "op2.ratio", 2.0f }, { "op2.sustain", 0.6f },
                                            { "matrix.s2d1", 0.3f },
                                            { "filter.type", 1.0f }, { "filter.cutoff", 1500.0f },
                                            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.5f },
                                            { "amp.release", 0.2f },
                                            { "fx.delay.bypass", 0.0f }, { "fx.delay.mix", 0.2f },
                                            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.15f } }); } },
                                        { "66 Wide Tri Pad", [](auto& s) { setAll(s, {
                                            { "master.width", 0.85f },
                                            { "op1.level", 0.7f }, { "op1.attack", 0.5f }, { "op1.release", 1.0f },
                                            { "op2.wave", 5.0f }, { "op2.level", 0.35f }, { "op2.ratio", 2.0f },
                                            { "op2.attack", 0.6f }, { "op2.release", 1.0f },
                                            { "matrix.s2d1", 0.3f },
                                            { "amp.attack", 0.6f }, { "amp.release", 1.3f },
                                            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.4f },
                                            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f } }); } },
                                        { "67 Saw Glide Bass", [](auto& s) { setAll(s, {
                                            { "amp.mono", 1.0f }, { "amp.glide", 0.06f },
                                            { "op1.wave", 3.0f }, { "op1.level", 0.8f }, { "op1.release", 0.12f },
                                            { "op2.level", 0.25f }, { "op2.ratio", 1.0f }, { "op2.decay", 0.15f },
                                            { "op2.sustain", 0.2f },
                                            { "matrix.s2d1", 0.25f },
                                            { "filter.type", 2.0f }, { "filter.cutoff", 700.0f },
                                            { "filter.env", 1.5f }, { "filter.decay", 0.25f }, { "filter.sustain", 0.2f },
                                            { "mod1.src", 1.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.6f },
                                            { "amp.release", 0.12f },
                                            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.25f }, { "fx.dist.mix", 0.4f } }); } },
        };
        return P;
    }

    inline void apply(juce::AudioProcessorValueTreeState& s, int index)
    {
        const auto& f = factory();
        if (index < 0 || index >= (int)f.size())
            return;
        resetToDefaults(s);
        if (f[(size_t)index].apply)
            f[(size_t)index].apply(s);
    }
}