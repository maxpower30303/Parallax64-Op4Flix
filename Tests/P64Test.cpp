// SPDX-License-Identifier: AGPL-3.0-or-later
// Parallax64 // Op4Flix, (c) 2026 Flix / Parallax64 - see LICENSE and NOTICE
// Headless regression test for Parallax64-Op4Flix.
//
// Loads every factory preset into a real processor instance, renders notes and checks
// the result (NaN/Inf, level, silence, hanging notes, clipping, waveform parameters),
// plus a few targeted stress tests (mono/glide/legato, voice stealing, waveform
// switching, CC/bend extremes, idle skip, other sample rates).
//
// Build:  cmake --build build --config Release --target P64Test
// Run:    build/P64Test_artefacts/Release/P64Test.exe
// Exit code is non-zero when a hard failure (NaN/Inf, no sound after idle) is found.

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Presets.h"

namespace
{
    using Proc = Parallax64Op4FlixAudioProcessor;

    struct Stats
    {
        float peak = 0.0f;
        double sumSq = 0.0;
        long count = 0;
        float maxJump = 0.0f;      // largest sample-to-sample step (click detector)
        bool finite = true;
        std::vector<double> blockEnergy;   // sum of squares per processed block
        int blockSamples = 0;              // samples (both channels) per block

        // loudest short-term RMS (about 200 ms) - a fairer loudness measure than the
        // whole-note RMS for short, percussive sounds
        double loudRmsDb(int window = 20) const
        {
            if (blockEnergy.empty() || blockSamples <= 0)
                return -120.0;
            double best = 0.0, sum = 0.0;
            for (size_t i = 0; i < blockEnergy.size(); ++i)
            {
                sum += blockEnergy[i];
                if (i >= (size_t)window)
                    sum -= blockEnergy[i - (size_t)window];
                const double n = (double)juce::jmin<size_t>(i + 1, (size_t)window) * blockSamples;
                best = juce::jmax(best, sum / n);
            }
            return juce::Decibels::gainToDecibels((float)std::sqrt(best), -120.0f);
        }

        void add(const juce::AudioBuffer<float>& b, float& lastL)
        {
            double e = 0.0;
            blockSamples = juce::jmax(blockSamples, b.getNumSamples() * 2);
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float l = b.getSample(0, i), r = b.getSample(1, i);
                if (!std::isfinite(l) || !std::isfinite(r))
                    finite = false;
                peak = juce::jmax(peak, std::abs(l), std::abs(r));
                sumSq += (double)l * l + (double)r * r;
                e += (double)l * l + (double)r * r;
                count += 2;
                maxJump = juce::jmax(maxJump, std::abs(l - lastL));
                lastL = l;
            }
            blockEnergy.push_back(e);
        }

        double rmsDb() const
        {
            return count > 0 ? juce::Decibels::gainToDecibels((float)std::sqrt(sumSq / (double)count), -120.0f) : -120.0;
        }
    };

    struct Rig
    {
        Proc proc;
        double sr;
        int blk;
        juce::AudioBuffer<float> buf{ 2, 512 };
        float lastL = 0.0f;

        Rig(double sampleRate = 48000.0, int block = 512) : sr(sampleRate), blk(block)
        {
            buf.setSize(2, blk);
            proc.setPlayConfigDetails(0, 2, sr, blk);
            proc.prepareToPlay(sr, blk);
        }

        // renders `seconds` with the given midi events (sample positions are relative to the start)
        Stats render(double seconds, const juce::MidiBuffer& events = {}, Stats* into = nullptr)
        {
            Stats local;
            Stats& st = into != nullptr ? *into : local;
            const int total = (int)(seconds * sr);
            for (int pos = 0; pos < total; pos += blk)
            {
                const int n = juce::jmin(blk, total - pos);
                buf.setSize(2, n, false, false, true);
                buf.clear();
                juce::MidiBuffer m;
                for (const auto md : events)
                    if (md.samplePosition >= pos && md.samplePosition < pos + n)
                        m.addEvent(md.getMessage(), md.samplePosition - pos);
                proc.processBlock(buf, m);
                st.add(buf, lastL);
            }
            return st;
        }

        void setParam(const juce::String& id, float plain)
        {
            if (auto* p = proc.apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(plain));
        }

        float raw(const juce::String& id) { return proc.apvts.getRawParameterValue(id)->load(); }
    };

    juce::MidiBuffer notes(std::initializer_list<int> pitches, int onAt, int offAt, int vel = 100)
    {
        juce::MidiBuffer m;
        for (int p : pitches)
        {
            m.addEvent(juce::MidiMessage::noteOn(1, p, (juce::uint8)vel), onAt);
            m.addEvent(juce::MidiMessage::noteOff(1, p), offAt);
        }
        return m;
    }

    int failures = 0;
    int warnings = 0;

    void fail(const juce::String& s) { ++failures; std::printf("  FAIL  %s\n", s.toRawUTF8()); }
    void warn(const juce::String& s) { ++warnings; std::printf("  warn  %s\n", s.toRawUTF8()); }
    void ok(const juce::String& s) { std::printf("  ok    %s\n", s.toRawUTF8()); }
}

//==============================================================================
static void testPresets(std::vector<double>& levelsOut)
{
    std::printf("\n=== PRESET BANK ===\n");
    const auto& bank = p64::Presets::factory();
    std::printf("%zu factory presets\n", bank.size());

    Rig rig;
    int withWaves = 0;
    std::vector<juce::String> waveNames;

    std::printf("%-26s %8s %8s %8s %6s  %s\n", "preset", "peak dB", "loud dB", "6-8s dB", "jump", "notes");

    for (size_t idx = 0; idx < bank.size(); ++idx)
    {
        const juce::String name(bank[idx].name);
        p64::Presets::apply(rig.proc.apvts, (int)idx);
        rig.proc.prepareToPlay(rig.sr, rig.blk);   // clean state per preset
        rig.lastL = 0.0f;

        bool anyWave = false;
        for (int o = 0; o < 4; ++o)
            if (rig.raw(p64::pid::op(o, "wave")) > 0.5f)
                anyWave = true;
        if (anyWave) { ++withWaves; waveNames.push_back(name); }

        const bool arp = rig.raw(p64::pid::arp("on")) > 0.5f;
        // note-off one sample before the end of the hold segment (an event AT the end would
        // fall into the next render call and never be delivered)
        // (pads and sweeps have attacks of up to ~3 s, so the note is held long enough to reach its level)
        constexpr double holdSeconds = 3.5;
        const auto ev = arp ? notes({ 48, 52, 55 }, 0, (int)(holdSeconds * rig.sr) - 1)
                            : notes({ 48 }, 0, (int)(holdSeconds * rig.sr) - 1);

        Stats hold, releasePart, tailTest;
        rig.render(holdSeconds, ev, &hold);
        rig.render(6.0, {}, &releasePart);       // release + effect tails
        rig.render(2.0, {}, &tailTest);          // what is still ringing after 6 s?

        juce::String remark;
        if (!hold.finite || !releasePart.finite || !tailTest.finite) { remark << "NaN/Inf "; fail(name + ": NaN/Inf in output"); }
        if (hold.peak < 1.0e-3f)      { remark << "SILENT "; warn(name + ": (almost) silent"); }
        if (hold.peak >= 0.999f)      remark << "HOT ";
        if (tailTest.peak > 1.0e-3f)
            remark << "RINGING ";
        if (hold.maxJump > 0.9f)      remark << "CLICK? ";

        levelsOut.push_back(hold.loudRmsDb());
        std::printf("%-26s %8.1f %8.1f %8.1f %6.2f  %s\n", name.toRawUTF8(),
            juce::Decibels::gainToDecibels(hold.peak, -120.0f), hold.loudRmsDb(),
            juce::Decibels::gainToDecibels(tailTest.peak, -120.0f), hold.maxJump, remark.toRawUTF8());
    }

    std::printf("\nPresets that select a non-sine operator waveform: %d\n", withWaves);
    if (withWaves < 30)
        fail("far fewer wave presets than expected (" + juce::String(withWaves) + ")");
    else
        ok("waveform parameters arrive from the presets (" + juce::String(withWaves) + " presets)");
}

//==============================================================================
static void testLevelSpread(std::vector<double> levels)
{
    std::printf("\n=== LEVEL SPREAD ===\n");
    std::vector<double> v;
    for (double l : levels) if (l > -100.0) v.push_back(l);
    std::sort(v.begin(), v.end());
    if (v.empty()) { fail("no levels"); return; }
    const double median = v[v.size() / 2];
    std::printf("median short-term RMS %.1f dBFS, min %.1f, max %.1f\n", median, v.front(), v.back());
    const auto& bank = p64::Presets::factory();
    int outliers = 0;
    for (size_t i = 0; i < levels.size(); ++i)
        if (levels[i] > -100.0 && std::abs(levels[i] - median) > 5.0)
        {
            ++outliers;
            std::printf("  outlier  %-26s %6.1f dB (%+.1f vs median)\n", bank[i].name, levels[i], levels[i] - median);
        }
    if (outliers == 0)
        ok("no preset deviates more than 5 dB from the median");
}

//==============================================================================
// Prints a PresetLevels.h table that brings every preset to the median loudness.
static void generateTrims(const std::vector<double>& levels)
{
    std::vector<double> v;
    for (double l : levels) if (l > -100.0) v.push_back(l);
    std::sort(v.begin(), v.end());
    const double target = v[v.size() / 2];
    const auto& bank = p64::Presets::factory();
    std::printf("\n=== TRIMS (target %.1f dBFS short-term RMS) ===\n", target);
    for (size_t i = 0; i < levels.size(); ++i)
    {
        if (levels[i] < -100.0) continue;
        const float current = p64::Presets::levelTrimDb(bank[i].name);
        double next = current + (target - levels[i]);
        next = std::round(juce::jlimit(-15.0, 15.0, next) * 2.0) / 2.0;       // 0.5 dB steps
        if (std::abs(next) >= 2.0)
            std::printf("            { \"%s\", %.1ff },\n", bank[i].name, next);
    }
}

//==============================================================================
static void testMonoGlideLegato()
{
    std::printf("\n=== MONO / GLIDE / LEGATO ===\n");
    Rig rig;
    p64::Presets::apply(rig.proc.apvts, 0);
    rig.setParam("amp.mono", 1.0f);
    rig.setParam("amp.glide", 0.15f);
    rig.setParam("amp.legato", 1.0f);
    rig.setParam("op1.wave", 3.0f);

    juce::MidiBuffer m;
    m.addEvent(juce::MidiMessage::noteOn(1, 40, (juce::uint8)100), 0);
    m.addEvent(juce::MidiMessage::noteOn(1, 47, (juce::uint8)100), (int)(0.5 * rig.sr));   // overlap -> glide
    m.addEvent(juce::MidiMessage::noteOff(1, 47), (int)(1.0 * rig.sr));                    // back to 40
    m.addEvent(juce::MidiMessage::noteOff(1, 40), (int)(1.5 * rig.sr));
    Stats st;
    rig.render(2.5, m, &st);
    std::printf("  max sample step %.3f, peak %.3f\n", st.maxJump, st.peak);
    if (!st.finite) fail("mono/glide: NaN/Inf"); else ok("mono/glide output is finite");
    if (st.maxJump > 1.2f) warn("mono/glide: large sample jump - possible click");
    if (st.peak < 0.01f) fail("mono/glide: silent");

    // switching POLY <-> MONO while notes are held
    Rig r2;
    p64::Presets::apply(r2.proc.apvts, 0);
    juce::MidiBuffer chord = notes({ 48, 52, 55, 59 }, 0, (int)(3.0 * r2.sr));
    Stats st2;
    r2.render(0.5, chord, &st2);
    r2.setParam("amp.mono", 1.0f);
    juce::MidiBuffer none;
    r2.render(0.5, none, &st2);
    r2.setParam("amp.mono", 0.0f);
    r2.render(0.5, none, &st2);
    r2.render(4.0, notes({}, 0, 0), &st2);
    if (!st2.finite) fail("poly/mono switching: NaN/Inf"); else ok("poly/mono switching while notes are held");
}

//==============================================================================
static void testStealAndWaveSwitch()
{
    std::printf("\n=== VOICE STEALING / WAVEFORM SWITCH ===\n");
    Rig rig;
    p64::Presets::apply(rig.proc.apvts, 0);
    juce::MidiBuffer many;
    for (int i = 0; i < 20; ++i)
        many.addEvent(juce::MidiMessage::noteOn(1, 40 + i, (juce::uint8)100), (int)(i * 0.05 * rig.sr));
    Stats st;
    rig.render(2.0, many, &st);
    std::printf("  20 notes on 8 voices: peak %.3f, max step %.3f\n", st.peak, st.maxJump);
    if (!st.finite) fail("stealing: NaN/Inf"); else ok("stealing with 20 notes on 8 voices");

    // waveform / mod-slot / bend edits while a chord rings
    Rig r2;
    p64::Presets::apply(r2.proc.apvts, 0);
    Stats s2;
    r2.render(0.1, notes({ 48, 55, 60 }, 0, (int)(10.0 * r2.sr)), &s2);
    for (int wave = 0; wave < 6; ++wave)
    {
        for (int o = 0; o < 4; ++o) r2.setParam(p64::pid::op(o, "wave"), (float)wave);
        r2.render(0.2, {}, &s2);
    }
    r2.setParam("mod1.src", 2.0f); r2.setParam("mod1.dst", 0.0f); r2.setParam("mod1.amt", 1.0f);
    r2.setParam("filter.type", 2.0f);
    juce::MidiBuffer cc;
    cc.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 0);
    cc.addEvent(juce::MidiMessage::channelPressureChange(1, 127), 0);
    cc.addEvent(juce::MidiMessage::pitchWheel(1, 16383), 0);
    r2.setParam("amp.bend", 6.0f);   // +-24 st
    r2.render(0.5, cc, &s2);
    if (!s2.finite) fail("waveform / mod / bend edits: NaN/Inf"); else ok("live waveform, mod-slot, wheel, aftertouch and bend edits");
}

//==============================================================================
static void testExtremes()
{
    std::printf("\n=== EXTREME SETTINGS ===\n");
    Rig rig;
    p64::Presets::apply(rig.proc.apvts, 0);
    // full matrix, all ops up, feedback everywhere, every fx on
    for (int s = 0; s < 4; ++s)
        for (int d = 0; d < 4; ++d)
            rig.setParam(p64::pid::matrix(s, d), 1.0f);
    for (int o = 0; o < 4; ++o) { rig.setParam(p64::pid::op(o, "level"), 1.0f); rig.setParam(p64::pid::op(o, "wave"), 3.0f); }
    for (const char* slot : { "dist", "crush", "phaser", "chorus", "eq", "delay", "reverb" })
        rig.setParam(p64::pid::fx(slot, "bypass"), 0.0f);
    rig.setParam("tubes.bypass", 0.0f);
    rig.setParam("fx.dist.drive", 1.0f);
    rig.setParam("fx.delay.fb", 0.95f);
    Stats st;
    rig.render(3.0, notes({ 36, 48, 60, 72, 84, 96 }, 0, (int)(2.0 * rig.sr), 127), &st);
    std::printf("  chaos preset: peak %.3f, rms %.1f dB\n", st.peak, st.rmsDb());
    if (!st.finite) fail("extreme settings: NaN/Inf");
    else if (st.peak > 1.5f) warn("extreme settings: peak above 1.5 despite the limiter");
    else ok("full matrix + all FX at maximum stays finite and bounded");
}

//==============================================================================
static void testIdleSkip()
{
    std::printf("\n=== IDLE SKIP ===\n");
    Rig rig;
    p64::Presets::apply(rig.proc.apvts, 0);
    rig.setParam("fx.reverb.bypass", 0.0f);
    rig.setParam("fx.delay.bypass", 0.0f);
    Stats a;
    rig.render(1.0, notes({ 60 }, 0, (int)(0.3 * rig.sr) - 1), &a);
    Stats silent;
    rig.render(15.0, {}, &silent);       // beyond the idle limit (delay line length)
    std::printf("  after 15 s silence: peak %.6f\n", silent.peak);
    Stats b;
    rig.render(1.0, notes({ 64 }, 0, (int)(0.5 * rig.sr)), &b);
    std::printf("  new note after idle: peak %.3f\n", b.peak);
    if (b.peak < 0.01f) fail("no sound after the effect chain went idle");
    else ok("sound resumes after the idle skip");
}

//==============================================================================
static void testSampleRates()
{
    std::printf("\n=== OTHER SAMPLE RATES / BLOCK SIZES ===\n");
    for (double sr : { 44100.0, 96000.0 })
        for (int blk : { 64, 512, 1024 })
        {
            Rig rig(sr, blk);
            // a bright saw preset with the fx on
            const auto& bank = p64::Presets::factory();
            for (size_t i = 0; i < bank.size(); ++i)
                if (juce::String(bank[i].name) == "LD Trance Lead") { p64::Presets::apply(rig.proc.apvts, (int)i); break; }
            Stats st;
            rig.render(1.0, notes({ 72, 79, 84 }, 0, (int)(0.8 * sr)), &st);
            std::printf("  %6.0f Hz / %4d: peak %.3f %s\n", sr, blk, st.peak, st.finite ? "" : "NaN!");
            if (!st.finite || st.peak < 0.01f)
                fail("sample rate / block size " + juce::String(sr) + "/" + juce::String(blk));
        }
    ok("44.1 / 96 kHz and 64..1024 sample blocks");
}

//==============================================================================
static void testStateRoundTrip()
{
    std::printf("\n=== SAVE / LOAD STATE ===\n");
    const auto& bank = p64::Presets::factory();
    size_t idx = 0;
    for (size_t i = 0; i < bank.size(); ++i)
        if (juce::String(bank[i].name) == "LD Trance Lead") { idx = i; break; }

    Rig a, b;
    p64::Presets::apply(a.proc.apvts, (int)idx);
    a.setParam("amp.mono", 1.0f);
    a.setParam("amp.glide", 0.3f);
    a.setParam("amp.legato", 1.0f);

    juce::MemoryBlock blob;
    a.proc.getStateInformation(blob);
    b.proc.setStateInformation(blob.getData(), (int)blob.getSize());

    int diffs = 0;
    for (auto* pa : a.proc.getParameters())
        if (auto* ra = dynamic_cast<juce::RangedAudioParameter*>(pa))
            if (auto* rb = b.proc.apvts.getParameter(ra->paramID))
                if (std::abs(ra->getValue() - rb->getValue()) > 1.0e-4f)
                {
                    ++diffs;
                    std::printf("  differs: %s (%.4f vs %.4f)\n", ra->paramID.toRawUTF8(), ra->getValue(), rb->getValue());
                }
    if (diffs == 0) ok("all parameters survive a save/load round trip");
    else fail("state round trip: " + juce::String(diffs) + " parameter(s) differ");

    // an OLD project (saved before the new parameters existed) must load with defaults
    if (auto xml = juce::AudioProcessor::getXmlFromBinary(blob.getData(), (int)blob.getSize()))
    {
        for (const char* id : { "op1.wave", "op2.wave", "amp.mono", "amp.glide", "amp.legato", "amp.bend",
                                "master.width", "mod1.src", "mod1.amt", "mod4.dst" })
            for (auto* child : xml->getChildWithTagNameIterator("PARAM"))
                if (child->getStringAttribute("id") == id)
                {
                    xml->removeChildElement(child, true);
                    break;
                }
        juce::MemoryBlock old;
        juce::AudioProcessor::copyXmlToBinary(*xml, old);
        Rig c;
        c.proc.setStateInformation(old.getData(), (int)old.getSize());
        const bool defaults = c.raw("op1.wave") < 0.5f && c.raw("amp.mono") < 0.5f
            && std::abs(c.raw("master.width") - 0.3f) < 1.0e-3f;
        Stats st;
        c.render(0.5, notes({ 60 }, 0, 1000), &st);
        if (defaults && st.finite) ok("a project saved without the new parameters loads with their defaults");
        else fail("old project state does not load cleanly");
    }
}

//==============================================================================
int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    std::vector<double> levels;
    testPresets(levels);
    testLevelSpread(levels);
    if (argc > 1 && std::strcmp(argv[1], "--trims") == 0)
    {
        generateTrims(levels);
        return 0;
    }
    testMonoGlideLegato();
    testStealAndWaveSwitch();
    testExtremes();
    testIdleSkip();
    testSampleRates();
    testStateRoundTrip();

    std::printf("\n%d failure(s), %d warning(s)\n", failures, warnings);
    return failures == 0 ? 0 : 1;
}
