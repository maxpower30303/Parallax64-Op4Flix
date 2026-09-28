#pragma once
#include <utility>
#include <vector>

namespace p64::Presets
{
    // New factory presets (0.3.93). They deliberately use the whole instrument:
    // the six operator waveforms, MONO / GLIDE / LEGATO, WIDTH, the performance
    // mod slots (mod1..4: src 1 vel, 2 wheel, 3 aftertouch, 4 key; dst 0 cutoff,
    // 1..4 op level, 5 pitch, 6 volume), LFOs, the arpeggiator and the FX rack.
    //
    // Rough FM calibration used here: modulation index in radians
    //   ~ 25 x (level of the modulator) x (matrix depth).
    // Everything is applied on top of the defaults (see Presets::apply).
    using PresetParams = std::vector<std::pair<const char*, float>>;

    template <typename Add>
    inline void addExtraPresets(Add&& add)
    {
        //==============================================================================
        // KY - KEYS
        //==============================================================================
        add("KY Rhodes Mellow", {
            { "op1.level", 0.8f }, { "op1.release", 0.5f },
            { "op2.level", 0.3f }, { "op2.attack", 0.001f }, { "op2.decay", 0.6f },
            { "op2.sustain", 0.05f }, { "op2.release", 0.4f },
            { "op3.level", 0.12f }, { "op3.ratio", 14.0f }, { "op3.attack", 0.001f },
            { "op3.decay", 0.06f }, { "op3.sustain", 0.0f }, { "op3.release", 0.1f },
            { "matrix.s2d1", 0.45f }, { "matrix.s3d1", 0.5f },
            { "op2.ratio", 1.0f },
            { "amp.decay", 0.8f }, { "amp.sustain", 0.55f }, { "amp.release", 0.5f },
            { "mod1.src", 1.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.6f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.35f }, { "fx.chorus.depth", 0.4f },
            { "tubes.bypass", 0.0f }, { "tubes.drive", 0.3f }, { "tubes.mix", 0.5f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.15f },
            { "master.width", 0.45f } });

        add("KY Wurli Bite", {
            { "op1.level", 0.75f }, { "op1.release", 0.25f },
            { "op2.wave", 2.0f }, { "op2.ratio", 1.0f }, { "op2.level", 0.35f },
            { "op2.decay", 0.3f }, { "op2.sustain", 0.3f }, { "op2.release", 0.2f },
            { "op3.level", 0.15f }, { "op3.ratio", 3.0f }, { "op3.decay", 0.15f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.55f }, { "matrix.s3d1", 0.3f },
            { "amp.decay", 0.6f }, { "amp.sustain", 0.5f }, { "amp.release", 0.25f },
            { "mod1.src", 1.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.6f },
            { "lfo1.trem", 0.25f }, { "lfo1.rate", 5.5f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.25f }, { "fx.dist.mix", 0.35f },
            { "master.width", 0.4f } });

        add("KY Suitcase Tine", {
            { "op1.level", 0.8f }, { "op1.release", 0.45f },
            { "op2.wave", 1.0f }, { "op2.ratio", 7.0f }, { "op2.level", 0.3f },
            { "op2.attack", 0.001f }, { "op2.decay", 0.18f }, { "op2.sustain", 0.0f },
            { "op3.level", 0.25f }, { "op3.ratio", 1.0f }, { "op3.attack", 0.001f },
            { "op3.decay", 1.2f }, { "op3.sustain", 0.3f },
            { "matrix.s2d1", 0.5f }, { "matrix.s3d1", 0.2f },
            { "amp.release", 0.45f },
            { "mod1.src", 1.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.5f },
            { "fx.phaser.bypass", 0.0f }, { "fx.phaser.rate", 0.4f }, { "fx.phaser.depth", 0.4f },
            { "fx.phaser.mix", 0.35f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
            { "master.width", 0.5f } });

        add("KY Saw Keys", {
            { "op1.wave", 3.0f }, { "op1.level", 0.7f }, { "op1.release", 0.3f },
            { "op2.level", 0.2f }, { "op2.ratio", 2.0f }, { "op2.release", 0.3f },
            { "matrix.s2d1", 0.2f },
            { "filter.type", 1.0f }, { "filter.cutoff", 2500.0f }, { "filter.env", 1.2f },
            { "filter.decay", 0.4f }, { "filter.sustain", 0.3f },
            { "amp.release", 0.3f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "mod2.src", 1.0f }, { "mod2.dst", 6.0f }, { "mod2.amt", 0.5f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.4f },
            { "master.width", 0.5f } });

        add("KY Pop Clav", {
            { "op1.wave", 4.0f }, { "op1.level", 0.7f }, { "op1.attack", 0.001f },
            { "op1.decay", 0.3f }, { "op1.sustain", 0.1f }, { "op1.release", 0.1f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.3f }, { "op2.attack", 0.001f },
            { "op2.decay", 0.12f }, { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.5f },
            { "filter.type", 3.0f }, { "filter.cutoff", 1800.0f }, { "filter.reso", 3.0f },
            { "amp.decay", 0.3f }, { "amp.sustain", 0.2f }, { "amp.release", 0.1f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.3f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 2.0f }, { "fx.dist.drive", 0.2f },
            { "fx.dist.mix", 0.3f },
            { "master.gain", -8.0f } });

        add("KY Digital Piano", {
            { "op1.level", 0.8f }, { "op1.decay", 1.5f }, { "op1.sustain", 0.1f }, { "op1.release", 0.35f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.35f }, { "op2.attack", 0.001f },
            { "op2.decay", 0.4f }, { "op2.sustain", 0.0f },
            { "op3.level", 0.2f }, { "op3.ratio", 4.0f }, { "op3.attack", 0.001f },
            { "op3.decay", 0.1f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.5f }, { "matrix.s3d1", 0.4f },
            { "amp.decay", 1.5f }, { "amp.sustain", 0.2f }, { "amp.release", 0.35f },
            { "mod1.src", 1.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.7f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.2f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.25f }, { "fx.reverb.size", 0.6f },
            { "master.width", 0.45f } });

        add("KY FM Piano", {
            { "op1.level", 0.8f }, { "op1.decay", 2.0f }, { "op1.sustain", 0.15f }, { "op1.release", 0.4f },
            { "op2.ratio", 3.0f }, { "op2.level", 0.3f }, { "op2.attack", 0.001f },
            { "op2.decay", 0.5f }, { "op2.sustain", 0.05f },
            { "op4.ratio", 7.0f }, { "op4.level", 0.12f }, { "op4.attack", 0.001f },
            { "op4.decay", 0.03f }, { "op4.sustain", 0.0f },
            { "matrix.s2d1", 0.4f }, { "matrix.s4d1", 0.45f },
            { "amp.decay", 2.0f }, { "amp.sustain", 0.15f }, { "amp.release", 0.4f },
            { "mod1.src", 1.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.6f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.width", 0.4f } });

        //==============================================================================
        // BL - BELLS / MALLETS
        //==============================================================================
        add("BL Mallet Soft", {
            { "op1.level", 0.8f }, { "op1.release", 0.5f },
            { "op2.ratio", 4.0f }, { "op2.level", 0.3f }, { "op2.attack", 0.001f },
            { "op2.decay", 0.12f }, { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.35f },
            { "amp.decay", 0.6f }, { "amp.sustain", 0.0f }, { "amp.release", 0.5f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.width", 0.45f } });

        add("BL Steel Drum", {
            { "op1.level", 0.8f }, { "op1.release", 0.5f },
            { "op2.ratio", 1.5f }, { "op2.level", 0.4f }, { "op2.decay", 0.3f }, { "op2.sustain", 0.0f },
            { "op3.ratio", 3.02f }, { "op3.level", 0.2f }, { "op3.decay", 0.15f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.5f }, { "matrix.s3d1", 0.3f },
            { "amp.decay", 0.8f }, { "amp.sustain", 0.0f }, { "amp.release", 0.5f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 2.0f }, { "fx.delay.fb", 0.3f },
            { "fx.delay.mix", 0.2f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.width", 0.5f } });

        add("BL Crystal Bells", {
            { "op1.wave", 5.0f }, { "op1.level", 0.7f }, { "op1.release", 1.2f },
            { "op2.ratio", 3.5f }, { "op2.level", 0.35f }, { "op2.release", 1.2f },
            { "op3.ratio", 7.0f }, { "op3.level", 0.2f }, { "op3.release", 1.0f },
            { "matrix.s2d1", 0.5f }, { "matrix.s3d1", 0.3f },
            { "amp.decay", 2.0f }, { "amp.sustain", 0.0f }, { "amp.release", 1.5f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.25f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.5f }, { "fx.reverb.size", 0.8f },
            { "master.width", 0.6f } });

        add("BL Music Box", {
            { "op1.ratio", 4.0f }, { "op1.level", 0.7f }, { "op1.release", 0.6f },
            { "op2.ratio", 5.01f }, { "op2.level", 0.3f }, { "op2.decay", 0.2f }, { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.3f },
            { "amp.decay", 0.9f }, { "amp.sustain", 0.0f }, { "amp.release", 0.6f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.time", 0.25f }, { "fx.delay.fb", 0.3f },
            { "fx.delay.mix", 0.2f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.width", 0.5f } });

        add("BL Glockenspiel", {
            { "op1.ratio", 4.0f }, { "op1.level", 0.75f }, { "op1.release", 0.8f },
            { "op2.ratio", 6.7f }, { "op2.level", 0.3f }, { "op2.attack", 0.001f },
            { "op2.decay", 0.12f }, { "op2.sustain", 0.0f },
            { "op3.ratio", 11.0f }, { "op3.level", 0.2f }, { "op3.decay", 0.06f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.55f }, { "matrix.s3d1", 0.3f },
            { "amp.decay", 1.2f }, { "amp.sustain", 0.0f }, { "amp.release", 0.8f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.35f },
            { "master.width", 0.5f } });

        //==============================================================================
        // PL - PLUCKS
        //==============================================================================
        add("PL Saw Pluck", {
            { "op1.wave", 3.0f }, { "op1.level", 0.8f }, { "op1.attack", 0.001f },
            { "op1.decay", 0.3f }, { "op1.sustain", 0.0f }, { "op1.release", 0.15f },
            { "filter.type", 2.0f }, { "filter.cutoff", 700.0f }, { "filter.env", 2.5f },
            { "filter.decay", 0.25f }, { "filter.sustain", 0.0f },
            { "amp.decay", 0.35f }, { "amp.sustain", 0.0f }, { "amp.release", 0.15f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.3f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.fb", 0.3f },
            { "fx.delay.mix", 0.2f },
            { "master.gain", -8.0f }, { "master.width", 0.4f } });

        add("PL Square Pluck", {
            { "op1.wave", 4.0f }, { "op1.level", 0.7f }, { "op1.decay", 0.25f },
            { "op1.sustain", 0.0f }, { "op1.release", 0.15f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.2f }, { "op2.decay", 0.1f }, { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.3f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1500.0f }, { "filter.env", 1.5f },
            { "filter.decay", 0.2f }, { "filter.sustain", 0.0f },
            { "amp.decay", 0.3f }, { "amp.sustain", 0.0f }, { "amp.release", 0.15f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f },
            { "master.gain", -8.0f } });

        add("PL Harp FM", {
            { "op1.level", 0.8f }, { "op1.decay", 1.2f }, { "op1.sustain", 0.0f }, { "op1.release", 0.4f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.3f }, { "op2.decay", 0.3f }, { "op2.sustain", 0.0f },
            { "op3.ratio", 5.0f }, { "op3.level", 0.15f }, { "op3.decay", 0.05f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.4f }, { "matrix.s3d1", 0.4f },
            { "amp.decay", 1.4f }, { "amp.sustain", 0.0f }, { "amp.release", 0.5f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 2.0f }, { "fx.delay.fb", 0.3f },
            { "fx.delay.mix", 0.18f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.4f }, { "fx.reverb.size", 0.75f },
            { "master.width", 0.55f } });

        add("PL Pizzicato", {
            { "op1.wave", 5.0f }, { "op1.level", 0.85f }, { "op1.decay", 0.12f },
            { "op1.sustain", 0.0f }, { "op1.release", 0.08f },
            { "op2.ratio", 3.0f }, { "op2.level", 0.25f }, { "op2.decay", 0.05f }, { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.35f },
            { "amp.decay", 0.15f }, { "amp.sustain", 0.0f }, { "amp.release", 0.1f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.15f },
            { "master.width", 0.4f } });

        add("PL Pluck Echo", {
            { "op1.level", 0.8f }, { "op1.decay", 0.3f }, { "op1.sustain", 0.0f },
            { "op2.ratio", 3.0f }, { "op2.level", 0.35f }, { "op2.decay", 0.08f }, { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.5f },
            { "amp.decay", 0.35f }, { "amp.sustain", 0.0f }, { "amp.release", 0.2f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 4.0f }, { "fx.delay.fb", 0.55f },
            { "fx.delay.mix", 0.4f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.width", 0.5f } });

        add("PL Guitar FM", {
            { "op1.level", 0.8f }, { "op1.decay", 0.8f }, { "op1.sustain", 0.05f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.35f }, { "op2.decay", 0.1f }, { "op2.sustain", 0.0f },
            { "op3.ratio", 2.0f }, { "op3.level", 0.2f }, { "op3.decay", 0.4f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.55f }, { "matrix.s3d1", 0.2f },
            { "amp.decay", 0.9f }, { "amp.sustain", 0.05f }, { "amp.release", 0.25f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.3f }, { "fx.dist.tone", 0.6f },
            { "fx.dist.mix", 0.4f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.2f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f } });

        add("PL Banjo FM", {
            { "op1.wave", 1.0f }, { "op1.level", 0.75f }, { "op1.decay", 0.35f },
            { "op1.sustain", 0.0f }, { "op1.release", 0.1f },
            { "op2.ratio", 2.01f }, { "op2.level", 0.4f }, { "op2.decay", 0.05f }, { "op2.sustain", 0.0f },
            { "op3.ratio", 4.0f }, { "op3.level", 0.2f }, { "op3.decay", 0.03f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.55f }, { "matrix.s3d1", 0.3f },
            { "filter.type", 3.0f }, { "filter.cutoff", 2000.0f }, { "filter.reso", 1.5f },
            { "amp.decay", 0.4f }, { "amp.sustain", 0.0f }, { "amp.release", 0.15f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.12f } });

        add("PL Bounce Pluck", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.08f }, { "amp.legato", 1.0f },
            { "op1.wave", 3.0f }, { "op1.level", 0.75f }, { "op1.attack", 0.001f },
            { "op1.decay", 0.25f }, { "op1.sustain", 0.4f },
            { "op2.wave", 4.0f }, { "op2.ratio", 1.0f }, { "op2.level", 0.3f },
            { "filter.type", 1.0f }, { "filter.cutoff", 900.0f }, { "filter.env", 2.0f },
            { "filter.decay", 0.18f }, { "filter.sustain", 0.2f },
            { "amp.decay", 0.3f }, { "amp.sustain", 0.5f }, { "amp.release", 0.15f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.35f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.mix", 0.2f },
            { "master.gain", -9.0f } });

        //==============================================================================
        // BS - BASS
        //==============================================================================
        add("BS Sub Sine", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.03f }, { "amp.legato", 1.0f },
            { "op1.level", 1.0f }, { "op1.attack", 0.005f }, { "op1.decay", 0.3f },
            { "op1.sustain", 0.9f }, { "op1.release", 0.12f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.12f }, { "matrix.s2d1", 0.1f },
            { "amp.release", 0.1f },
            { "filter.type", 1.0f }, { "filter.cutoff", 400.0f },
            { "master.gain", -4.0f }, { "master.width", 0.0f } });

        add("BS Reese FM", {
            { "amp.mono", 1.0f },
            { "op1.wave", 3.0f }, { "op1.level", 0.7f }, { "op1.release", 0.15f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.007f }, { "op2.level", 0.7f }, { "op2.release", 0.15f },
            { "op3.ratio", 0.5f }, { "op3.level", 0.25f }, { "op3.release", 0.15f },
            { "filter.type", 2.0f }, { "filter.cutoff", 500.0f }, { "filter.reso", 2.0f },
            { "lfo1.wave", 1.0f }, { "lfo1.sync", 3.0f }, { "lfo1.cutoff", 0.6f },
            { "amp.release", 0.15f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.3f },
            { "master.gain", -12.0f }, { "master.width", 0.5f } });

        add("BS Square Bass", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.04f }, { "amp.legato", 1.0f },
            { "op1.wave", 4.0f }, { "op1.level", 0.8f }, { "op1.release", 0.12f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.25f }, { "op2.decay", 0.1f }, { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.25f },
            { "filter.type", 1.0f }, { "filter.cutoff", 900.0f }, { "filter.env", 1.5f },
            { "filter.decay", 0.2f }, { "filter.sustain", 0.3f },
            { "amp.release", 0.1f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.3f },
            { "master.gain", -8.0f }, { "master.width", 0.1f } });

        add("BS Slap FM", {
            { "op1.level", 0.9f }, { "op1.decay", 0.25f }, { "op1.sustain", 0.3f }, { "op1.release", 0.1f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.5f }, { "op2.attack", 0.001f },
            { "op2.decay", 0.06f }, { "op2.sustain", 0.0f },
            { "op3.ratio", 5.0f }, { "op3.level", 0.3f }, { "op3.attack", 0.001f },
            { "op3.decay", 0.03f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.6f }, { "matrix.s3d1", 0.5f },
            { "filter.type", 1.0f }, { "filter.cutoff", 2500.0f }, { "filter.env", 0.8f },
            { "filter.decay", 0.1f }, { "filter.sustain", 0.5f },
            { "amp.decay", 0.3f }, { "amp.sustain", 0.3f }, { "amp.release", 0.1f },
            { "mod1.src", 1.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.6f },
            { "fx.eq.bypass", 0.0f }, { "fx.eq.mid", 3.0f }, { "fx.eq.midFreq", 800.0f },
            { "master.gain", -8.0f }, { "master.width", 0.1f } });

        add("BS Fretless FM", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.09f },
            { "op1.level", 0.9f }, { "op1.release", 0.15f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.3f }, { "op2.attack", 0.05f },
            { "op2.decay", 0.5f }, { "op2.sustain", 0.4f },
            { "matrix.s2d1", 0.3f },
            { "amp.attack", 0.01f }, { "amp.release", 0.15f },
            { "lfo1.pitch", 0.03f }, { "lfo1.rate", 5.5f }, { "lfo1.eA", 0.4f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1500.0f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "master.gain", -8.0f }, { "master.width", 0.1f } });

        add("BS Acid Square", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.06f }, { "amp.legato", 1.0f },
            { "op1.wave", 4.0f }, { "op1.level", 0.8f }, { "op1.release", 0.1f },
            { "filter.type", 2.0f }, { "filter.cutoff", 380.0f }, { "filter.reso", 7.0f },
            { "filter.env", 3.2f }, { "filter.attack", 0.001f }, { "filter.decay", 0.16f },
            { "filter.sustain", 0.0f },
            { "amp.release", 0.1f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.5f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 2.0f }, { "fx.dist.drive", 0.35f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.fb", 0.3f },
            { "fx.delay.mix", 0.2f },
            { "master.gain", -9.0f }, { "master.width", 0.15f } });

        add("BS Moog Saw", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.05f }, { "amp.legato", 1.0f },
            { "op1.wave", 3.0f }, { "op1.level", 0.8f }, { "op1.release", 0.15f },
            { "op2.wave", 3.0f }, { "op2.ratio", 0.5f }, { "op2.level", 0.5f }, { "op2.release", 0.15f },
            { "filter.type", 2.0f }, { "filter.cutoff", 600.0f }, { "filter.reso", 3.0f },
            { "filter.env", 2.0f }, { "filter.decay", 0.35f }, { "filter.sustain", 0.2f },
            { "filter.kbt", 0.3f },
            { "amp.release", 0.15f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "tubes.bypass", 0.0f }, { "tubes.drive", 0.35f }, { "tubes.mix", 0.5f }, { "tubes.bass", 3.0f },
            { "master.gain", -11.0f }, { "master.width", 0.15f } });

        add("BS Wheel Growl", {
            { "amp.mono", 1.0f },
            { "op1.level", 0.9f }, { "op1.release", 0.12f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.4f }, { "op2.release", 0.12f },
            { "matrix.s2d1", 0.4f },
            { "filter.type", 1.0f }, { "filter.cutoff", 900.0f },
            { "amp.release", 0.12f },
            { "mod1.src", 2.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.8f },
            { "mod2.src", 3.0f }, { "mod2.dst", 0.0f }, { "mod2.amt", 0.3f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 1.0f }, { "fx.dist.drive", 0.35f },
            { "master.gain", -8.0f }, { "master.width", 0.1f } });

        //==============================================================================
        // LD - LEADS
        //==============================================================================
        add("LD Saw Lead", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.08f }, { "amp.legato", 1.0f },
            { "op1.wave", 3.0f }, { "op1.level", 0.75f }, { "op1.release", 0.25f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.006f }, { "op2.level", 0.6f }, { "op2.release", 0.25f },
            { "filter.type", 1.0f }, { "filter.cutoff", 3500.0f }, { "filter.kbt", 0.5f },
            { "lfo1.pitch", 0.04f }, { "lfo1.rate", 5.2f }, { "lfo1.eA", 0.6f },
            { "amp.release", 0.25f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.3f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.mix", 0.22f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f },
            { "master.gain", -11.0f }, { "master.width", 0.4f } });

        add("LD Chip Square", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.02f }, { "amp.legato", 1.0f },
            { "op1.wave", 4.0f }, { "op1.level", 0.7f }, { "op1.release", 0.08f },
            { "amp.attack", 0.001f }, { "amp.decay", 0.1f }, { "amp.sustain", 0.7f },
            { "amp.release", 0.08f },
            { "lfo1.pitch", 0.05f }, { "lfo1.rate", 6.0f }, { "lfo1.eA", 0.3f },
            { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 8.0f }, { "fx.crush.div", 2.0f },
            { "fx.crush.mix", 0.35f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 4.0f }, { "fx.delay.mix", 0.2f },
            { "master.width", 0.2f } });

        add("LD Mellow Glide", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.18f }, { "amp.legato", 1.0f },
            { "op1.wave", 5.0f }, { "op1.level", 0.8f }, { "op1.release", 0.25f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.2f }, { "op2.release", 0.25f },
            { "matrix.s2d1", 0.25f },
            { "filter.type", 1.0f }, { "filter.cutoff", 2800.0f },
            { "amp.attack", 0.01f }, { "amp.release", 0.25f },
            { "lfo1.pitch", 0.04f }, { "lfo1.eA", 0.5f },
            { "mod1.src", 3.0f }, { "mod1.dst", 5.0f }, { "mod1.amt", 0.1f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.width", 0.4f } });

        add("LD Screamer AT", {
            { "op1.level", 0.85f }, { "op1.attack", 0.005f }, { "op1.release", 0.2f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.5f }, { "op2.release", 0.2f },
            { "op3.ratio", 3.0f }, { "op3.level", 0.3f }, { "op3.release", 0.2f },
            { "matrix.s2d1", 0.3f }, { "matrix.s3d2", 0.3f },
            { "filter.type", 1.0f }, { "filter.cutoff", 2500.0f },
            { "amp.release", 0.2f },
            { "mod1.src", 3.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.7f },
            { "mod2.src", 2.0f }, { "mod2.dst", 0.0f }, { "mod2.amt", 0.4f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 1.0f }, { "fx.dist.drive", 0.45f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.mix", 0.18f },
            { "master.gain", -9.0f } });

        add("LD Vox Lead", {
            { "op1.level", 0.7f }, { "op1.release", 0.3f },
            { "op2.ratio", 3.0f }, { "op2.level", 0.28f }, { "op2.release", 0.3f },
            { "op3.ratio", 5.0f }, { "op3.level", 0.2f }, { "op3.release", 0.3f },
            { "matrix.s2d1", 0.3f }, { "matrix.s3d1", 0.2f },
            { "filter.type", 3.0f }, { "filter.cutoff", 1200.0f }, { "filter.reso", 3.0f },
            { "amp.attack", 0.06f }, { "amp.release", 0.3f },
            { "lfo1.pitch", 0.05f }, { "lfo1.eA", 0.8f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.5f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.gain", -8.0f }, { "master.width", 0.4f } });

        add("LD Sync Sweep", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.05f },
            { "op1.wave", 3.0f }, { "op1.level", 0.7f }, { "op1.release", 0.2f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.0f }, { "op2.level", 0.4f }, { "op2.release", 0.2f },
            { "matrix.s2d1", 0.55f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1400.0f },
            { "lfo1.wave", 2.0f }, { "lfo1.sync", 3.0f }, { "lfo1.cutoff", 1.5f },
            { "amp.release", 0.2f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 2.0f }, { "fx.dist.drive", 0.3f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 2.0f }, { "fx.delay.mix", 0.25f },
            { "master.gain", -10.0f } });

        add("LD Trance Lead", {
            { "op1.wave", 3.0f }, { "op1.level", 0.7f }, { "op1.release", 0.3f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.008f }, { "op2.level", 0.6f }, { "op2.release", 0.3f },
            { "op3.wave", 3.0f }, { "op3.ratio", 0.994f }, { "op3.level", 0.5f }, { "op3.release", 0.3f },
            { "filter.type", 1.0f }, { "filter.cutoff", 4500.0f }, { "filter.kbt", 0.6f },
            { "amp.attack", 0.005f }, { "amp.release", 0.3f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.35f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.5f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 2.0f }, { "fx.delay.fb", 0.4f },
            { "fx.delay.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f }, { "fx.reverb.size", 0.7f },
            { "master.gain", -12.0f }, { "master.width", 0.8f } });

        add("LD Pulse Lead", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.06f }, { "amp.legato", 1.0f },
            { "op1.wave", 4.0f }, { "op1.level", 0.7f }, { "op1.release", 0.2f },
            { "op2.wave", 4.0f }, { "op2.ratio", 1.004f }, { "op2.level", 0.55f }, { "op2.release", 0.2f },
            { "filter.type", 1.0f }, { "filter.cutoff", 2200.0f }, { "filter.env", 0.8f },
            { "filter.decay", 0.3f }, { "filter.sustain", 0.6f },
            { "lfo1.wave", 1.0f }, { "lfo1.pitch", 0.03f },
            { "amp.release", 0.2f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.3f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.35f },
            { "master.gain", -10.0f }, { "master.width", 0.5f } });

        add("LD FM Violin", {
            { "op1.level", 0.75f }, { "op1.attack", 0.08f }, { "op1.release", 0.3f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.28f }, { "op2.attack", 0.1f }, { "op2.release", 0.3f },
            { "op3.ratio", 3.0f }, { "op3.level", 0.12f }, { "op3.attack", 0.12f }, { "op3.release", 0.3f },
            { "matrix.s2d1", 0.35f }, { "matrix.s3d1", 0.3f },
            { "lfo1.pitch", 0.05f }, { "lfo1.rate", 5.6f }, { "lfo1.eA", 0.7f },
            { "amp.attack", 0.1f }, { "amp.sustain", 0.85f }, { "amp.release", 0.3f },
            { "mod1.src", 3.0f }, { "mod1.dst", 5.0f }, { "mod1.amt", 0.06f },
            { "mod2.src", 1.0f }, { "mod2.dst", 6.0f }, { "mod2.amt", 0.5f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.35f },
            { "master.width", 0.4f } });

        //==============================================================================
        // BR - BRASS / WINDS
        //==============================================================================
        add("BR Saw Brass", {
            { "op1.wave", 3.0f }, { "op1.level", 0.7f }, { "op1.attack", 0.04f }, { "op1.release", 0.25f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.004f }, { "op2.level", 0.6f },
            { "op2.attack", 0.04f }, { "op2.release", 0.25f },
            { "filter.type", 1.0f }, { "filter.cutoff", 900.0f }, { "filter.reso", 1.2f },
            { "filter.env", 2.0f }, { "filter.attack", 0.06f }, { "filter.decay", 0.3f },
            { "filter.sustain", 0.6f },
            { "amp.attack", 0.03f }, { "amp.release", 0.25f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.25f },
            { "master.gain", -11.0f }, { "master.width", 0.5f } });

        add("BR Synth Brass FM", {
            { "op1.level", 0.8f }, { "op1.attack", 0.02f }, { "op1.release", 0.25f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.5f }, { "op2.attack", 0.05f },
            { "op2.decay", 0.4f }, { "op2.sustain", 0.5f }, { "op2.release", 0.25f },
            { "op3.ratio", 2.0f }, { "op3.level", 0.2f }, { "op3.release", 0.25f },
            { "matrix.s2d1", 0.4f }, { "matrix.s3d1", 0.2f },
            { "filter.type", 1.0f }, { "filter.cutoff", 3500.0f },
            { "amp.attack", 0.02f }, { "amp.release", 0.25f },
            { "mod1.src", 2.0f }, { "mod1.dst", 2.0f }, { "mod1.amt", 0.6f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f },
            { "master.width", 0.5f } });

        add("BR Muted Horn", {
            { "op1.level", 0.8f }, { "op1.attack", 0.03f }, { "op1.release", 0.25f },
            { "op2.wave", 1.0f }, { "op2.ratio", 1.0f }, { "op2.level", 0.3f }, { "op2.release", 0.25f },
            { "matrix.s2d1", 0.3f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1200.0f }, { "filter.env", 1.0f },
            { "filter.decay", 0.5f }, { "filter.sustain", 0.4f },
            { "amp.attack", 0.03f }, { "amp.release", 0.25f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.6f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f },
            { "master.width", 0.3f } });

        add("BR Sax FM", {
            { "op1.level", 0.8f }, { "op1.attack", 0.04f }, { "op1.release", 0.25f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.45f }, { "op2.attack", 0.06f },
            { "op2.decay", 0.3f }, { "op2.sustain", 0.5f }, { "op2.release", 0.25f },
            { "op3.wave", 2.0f }, { "op3.ratio", 3.0f }, { "op3.level", 0.2f }, { "op3.release", 0.25f },
            { "matrix.s2d1", 0.35f }, { "matrix.s3d1", 0.2f },
            { "filter.type", 1.0f }, { "filter.cutoff", 3000.0f },
            { "lfo1.pitch", 0.04f }, { "lfo1.rate", 5.0f }, { "lfo1.eA", 0.6f },
            { "amp.attack", 0.03f }, { "amp.release", 0.25f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.3f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.2f }, { "fx.dist.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.25f },
            { "master.width", 0.3f } });

        //==============================================================================
        // OG - ORGANS
        //==============================================================================
        add("OG Rock Organ", {
            { "op1.ratio", 1.0f }, { "op1.level", 0.6f }, { "op1.release", 0.05f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.5f }, { "op2.release", 0.05f },
            { "op3.ratio", 4.0f }, { "op3.level", 0.3f }, { "op3.release", 0.05f },
            { "op4.ratio", 8.0f }, { "op4.level", 0.15f }, { "op4.attack", 0.001f },
            { "op4.decay", 0.02f }, { "op4.sustain", 0.0f }, { "op4.release", 0.03f },
            { "amp.attack", 0.003f }, { "amp.release", 0.05f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.4f }, { "fx.dist.mix", 0.5f },
            { "fx.phaser.bypass", 0.0f }, { "fx.phaser.rate", 5.0f }, { "fx.phaser.depth", 0.5f },
            { "fx.phaser.mix", 0.5f },
            { "tubes.bypass", 0.0f }, { "tubes.drive", 0.4f },
            { "master.gain", -9.0f }, { "master.width", 0.5f } });

        add("OG Jazz Organ", {
            { "op1.ratio", 1.0f }, { "op1.level", 0.6f }, { "op1.release", 0.06f },
            { "op2.ratio", 0.5f }, { "op2.level", 0.5f }, { "op2.release", 0.06f },
            { "op3.ratio", 2.0f }, { "op3.level", 0.35f }, { "op3.release", 0.06f },
            { "op4.ratio", 3.0f }, { "op4.level", 0.3f }, { "op4.attack", 0.001f },
            { "op4.decay", 0.3f }, { "op4.sustain", 0.0f }, { "op4.release", 0.06f },
            { "amp.release", 0.06f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.rate", 6.0f }, { "fx.chorus.depth", 0.5f },
            { "fx.chorus.spread", 1.0f }, { "fx.chorus.mix", 0.5f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f },
            { "master.gain", -9.0f }, { "master.width", 0.6f } });

        add("OG Pipe Full", {
            { "op1.ratio", 1.0f }, { "op1.level", 0.5f }, { "op1.release", 0.35f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.45f }, { "op2.release", 0.35f },
            { "op3.ratio", 4.0f }, { "op3.level", 0.35f }, { "op3.release", 0.35f },
            { "op4.ratio", 0.5f }, { "op4.level", 0.4f }, { "op4.release", 0.35f },
            { "matrix.s2d1", 0.1f },
            { "amp.attack", 0.04f }, { "amp.release", 0.35f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.5f }, { "fx.reverb.size", 0.9f },
            { "master.gain", -10.0f }, { "master.width", 0.6f } });

        add("OG Reed Organ", {
            { "op1.wave", 4.0f }, { "op1.level", 0.5f }, { "op1.release", 0.12f },
            { "op2.wave", 1.0f }, { "op2.ratio", 2.0f }, { "op2.level", 0.35f }, { "op2.release", 0.12f },
            { "op3.wave", 4.0f }, { "op3.ratio", 0.5f }, { "op3.level", 0.3f }, { "op3.release", 0.12f },
            { "filter.type", 1.0f }, { "filter.cutoff", 2200.0f },
            { "amp.attack", 0.03f }, { "amp.release", 0.12f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.3f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.gain", -10.0f }, { "master.width", 0.4f } });

        //==============================================================================
        // PD - PADS
        //==============================================================================
        add("PD String Ensemble", {
            { "op1.wave", 3.0f }, { "op1.level", 0.55f }, { "op1.release", 1.0f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.006f }, { "op2.level", 0.5f }, { "op2.release", 1.0f },
            { "op3.wave", 3.0f }, { "op3.ratio", 0.994f }, { "op3.level", 0.45f }, { "op3.release", 1.0f },
            { "filter.type", 1.0f }, { "filter.cutoff", 2200.0f },
            { "amp.attack", 0.5f }, { "amp.sustain", 0.9f }, { "amp.release", 1.0f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "mod2.src", 3.0f }, { "mod2.dst", 0.0f }, { "mod2.amt", 0.3f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.5f }, { "fx.chorus.depth", 0.5f },
            { "fx.chorus.spread", 1.0f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.35f },
            { "master.gain", -12.0f }, { "master.width", 0.85f } });

        add("PD Warm Strings", {
            { "op1.wave", 5.0f }, { "op1.level", 0.6f }, { "op1.release", 1.2f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.004f }, { "op2.level", 0.4f }, { "op2.release", 1.2f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1800.0f },
            { "lfo1.pitch", 0.03f }, { "lfo1.rate", 4.5f }, { "lfo1.eA", 1.0f },
            { "amp.attack", 0.6f }, { "amp.sustain", 0.9f }, { "amp.release", 1.2f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.5f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.4f },
            { "master.gain", -10.0f }, { "master.width", 0.8f } });

        add("PD Glass Choir", {
            { "op1.level", 0.55f }, { "op1.release", 1.6f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.35f }, { "op2.release", 1.6f },
            { "op3.ratio", 3.0f }, { "op3.level", 0.25f }, { "op3.release", 1.6f },
            { "matrix.s2d1", 0.25f }, { "matrix.s3d1", 0.2f },
            { "filter.type", 1.0f }, { "filter.cutoff", 4000.0f },
            { "amp.attack", 0.9f }, { "amp.sustain", 0.85f }, { "amp.release", 1.6f },
            { "lfo1.trem", 0.25f }, { "lfo1.rate", 0.4f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.4f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.4f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.5f }, { "fx.reverb.size", 0.85f },
            { "master.width", 0.8f } });

        add("PD Evolving", {
            { "op1.level", 0.5f }, { "op1.release", 2.5f },
            { "op2.ratio", 1.5f }, { "op2.level", 0.4f }, { "op2.release", 2.5f },
            { "op3.ratio", 2.01f }, { "op3.level", 0.3f }, { "op3.release", 2.5f },
            { "matrix.s2d1", 0.35f }, { "matrix.s3d2", 0.3f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1600.0f }, { "filter.reso", 2.0f },
            { "lfo1.wave", 1.0f }, { "lfo1.rate", 0.12f }, { "lfo1.cutoff", 1.2f },
            { "lfo2.rate", 0.07f }, { "lfo2.pitch", 0.02f },
            { "amp.attack", 2.0f }, { "amp.sustain", 0.85f }, { "amp.release", 2.5f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 2.0f }, { "fx.delay.fb", 0.5f },
            { "fx.delay.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.5f },
            { "master.gain", -10.0f }, { "master.width", 0.9f } });

        add("PD Dark Pad", {
            { "op1.wave", 3.0f }, { "op1.ratio", 0.5f }, { "op1.level", 0.5f }, { "op1.release", 2.0f },
            { "op2.wave", 5.0f }, { "op2.ratio", 1.0f }, { "op2.level", 0.4f }, { "op2.release", 2.0f },
            { "filter.type", 2.0f }, { "filter.cutoff", 700.0f }, { "filter.reso", 1.5f },
            { "amp.attack", 1.2f }, { "amp.sustain", 0.9f }, { "amp.release", 2.0f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.8f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.4f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.45f }, { "fx.reverb.damp", 0.7f },
            { "master.gain", -10.0f }, { "master.width", 0.7f } });

        add("PD Vintage Pad", {
            { "op1.wave", 3.0f }, { "op1.level", 0.5f }, { "op1.release", 1.4f },
            { "op2.wave", 4.0f }, { "op2.ratio", 1.003f }, { "op2.level", 0.45f }, { "op2.release", 1.4f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1800.0f }, { "filter.env", 0.5f },
            { "filter.attack", 1.0f }, { "filter.decay", 2.0f }, { "filter.sustain", 0.7f },
            { "amp.attack", 0.7f }, { "amp.sustain", 0.9f }, { "amp.release", 1.4f },
            { "mod1.src", 3.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.3f },
            { "fx.phaser.bypass", 0.0f }, { "fx.phaser.rate", 0.3f }, { "fx.phaser.depth", 0.5f },
            { "fx.phaser.mix", 0.35f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.35f },
            { "master.gain", -11.0f }, { "master.width", 0.75f } });

        //==============================================================================
        // AR - ARPS (arp: mode 0 up 1 down 2 up/down 3 random; rate 3 = 1/8, 4 = 1/8T, 5 = 1/16)
        //==============================================================================
        add("AR Trance Arp", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 0.0f },
            { "arp.rate", 5.0f }, { "arp.octaves", 2.0f }, { "arp.gate", 0.5f },
            { "op1.wave", 3.0f }, { "op1.level", 0.7f }, { "op1.release", 0.1f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.006f }, { "op2.level", 0.5f }, { "op2.release", 0.1f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1600.0f }, { "filter.env", 1.5f },
            { "filter.decay", 0.15f }, { "filter.sustain", 0.1f },
            { "amp.decay", 0.18f }, { "amp.sustain", 0.3f }, { "amp.release", 0.1f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 2.0f }, { "fx.delay.fb", 0.45f },
            { "fx.delay.mix", 0.35f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.25f },
            { "master.gain", -11.0f }, { "master.width", 0.6f } });

        add("AR Pluck Climb", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 0.0f },
            { "arp.rate", 5.0f }, { "arp.octaves", 3.0f }, { "arp.gate", 0.4f },
            { "op1.level", 0.8f }, { "op1.decay", 0.2f }, { "op1.sustain", 0.0f }, { "op1.release", 0.1f },
            { "op2.ratio", 3.0f }, { "op2.level", 0.3f }, { "op2.decay", 0.06f }, { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.5f },
            { "amp.decay", 0.22f }, { "amp.sustain", 0.0f }, { "amp.release", 0.12f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.mix", 0.25f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f },
            { "master.gain", -8.0f }, { "master.width", 0.5f } });

        add("AR Bell Cascade", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 1.0f },
            { "arp.rate", 4.0f }, { "arp.octaves", 3.0f }, { "arp.gate", 0.8f },
            { "op1.ratio", 4.0f }, { "op1.level", 0.7f }, { "op1.release", 1.0f },
            { "op2.ratio", 6.7f }, { "op2.level", 0.3f }, { "op2.release", 0.8f },
            { "matrix.s2d1", 0.4f },
            { "amp.decay", 1.0f }, { "amp.sustain", 0.0f }, { "amp.release", 1.2f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 4.0f }, { "fx.delay.fb", 0.4f },
            { "fx.delay.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.5f }, { "fx.reverb.size", 0.8f },
            { "master.gain", -9.0f }, { "master.width", 0.8f } });

        add("AR Chip Random", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 3.0f },
            { "arp.rate", 5.0f }, { "arp.octaves", 2.0f }, { "arp.gate", 0.3f },
            { "op1.wave", 4.0f }, { "op1.level", 0.7f }, { "op1.release", 0.08f },
            { "amp.decay", 0.1f }, { "amp.sustain", 0.5f }, { "amp.release", 0.08f },
            { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 7.0f }, { "fx.crush.div", 2.0f },
            { "fx.crush.mix", 0.4f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 5.0f }, { "fx.delay.mix", 0.15f },
            { "master.gain", -9.0f }, { "master.width", 0.3f } });

        add("AR Bass Sequence", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 0.0f },
            { "arp.rate", 5.0f }, { "arp.octaves", 1.0f }, { "arp.gate", 0.5f },
            { "amp.mono", 1.0f }, { "amp.glide", 0.04f },
            { "op1.wave", 3.0f }, { "op1.level", 0.8f }, { "op1.release", 0.1f },
            { "filter.type", 2.0f }, { "filter.cutoff", 500.0f }, { "filter.reso", 4.0f },
            { "filter.env", 2.5f }, { "filter.decay", 0.15f }, { "filter.sustain", 0.0f },
            { "amp.release", 0.1f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.type", 2.0f }, { "fx.dist.drive", 0.3f },
            { "master.gain", -9.0f }, { "master.width", 0.1f } });

        add("AR Ethereal Arp", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 2.0f },
            { "arp.rate", 4.0f }, { "arp.octaves", 2.0f }, { "arp.gate", 0.9f },
            { "op1.wave", 5.0f }, { "op1.level", 0.7f }, { "op1.release", 1.2f },
            { "op2.ratio", 2.0f }, { "op2.level", 0.25f }, { "op2.release", 1.0f },
            { "matrix.s2d1", 0.3f },
            { "amp.attack", 0.01f }, { "amp.decay", 0.6f }, { "amp.sustain", 0.3f }, { "amp.release", 1.2f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.4f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 2.0f }, { "fx.delay.fb", 0.55f },
            { "fx.delay.mix", 0.4f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.55f },
            { "master.gain", -9.0f }, { "master.width", 0.9f } });

        add("AR Octave Pulse", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 0.0f },
            { "arp.rate", 3.0f }, { "arp.octaves", 2.0f }, { "arp.gate", 0.5f },
            { "op1.wave", 4.0f }, { "op1.level", 0.7f }, { "op1.release", 0.1f },
            { "filter.type", 1.0f }, { "filter.cutoff", 1800.0f }, { "filter.env", 1.0f },
            { "filter.decay", 0.12f }, { "filter.sustain", 0.4f },
            { "amp.decay", 0.15f }, { "amp.sustain", 0.4f }, { "amp.release", 0.1f },
            { "fx.phaser.bypass", 0.0f }, { "fx.phaser.mix", 0.4f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 3.0f }, { "fx.delay.mix", 0.2f },
            { "master.gain", -9.0f }, { "master.width", 0.5f } });

        add("AR Glass Random", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 3.0f },
            { "arp.rate", 5.0f }, { "arp.octaves", 3.0f }, { "arp.gate", 0.5f },
            { "op1.level", 0.75f }, { "op1.release", 0.6f },
            { "op2.ratio", 3.5f }, { "op2.level", 0.3f }, { "op2.release", 0.5f },
            { "matrix.s2d1", 0.45f },
            { "amp.decay", 0.5f }, { "amp.sustain", 0.0f }, { "amp.release", 0.6f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 4.0f }, { "fx.delay.fb", 0.5f },
            { "fx.delay.mix", 0.35f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.45f },
            { "master.gain", -8.0f }, { "master.width", 0.8f } });

        add("AR Wheel Arp", {
            { "arp.on", 1.0f }, { "arp.sync", 1.0f }, { "arp.mode", 0.0f },
            { "arp.rate", 5.0f }, { "arp.octaves", 2.0f }, { "arp.gate", 0.5f },
            { "op1.wave", 3.0f }, { "op1.level", 0.7f }, { "op1.release", 0.1f },
            { "filter.type", 1.0f }, { "filter.cutoff", 700.0f },
            { "amp.decay", 0.2f }, { "amp.sustain", 0.3f }, { "amp.release", 0.1f },
            { "mod1.src", 2.0f }, { "mod1.dst", 0.0f }, { "mod1.amt", 0.6f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 2.0f }, { "fx.delay.mix", 0.25f },
            { "master.gain", -9.0f }, { "master.width", 0.4f } });

        //==============================================================================
        // FX - SWEEPS / EFFECTS
        //==============================================================================
        add("FX Sweep Up", {
            { "op1.wave", 3.0f }, { "op1.level", 0.6f }, { "op1.release", 1.0f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.01f }, { "op2.level", 0.5f }, { "op2.release", 1.0f },
            { "filter.type", 1.0f }, { "filter.cutoff", 300.0f }, { "filter.reso", 3.0f },
            { "filter.env", 3.0f }, { "filter.attack", 3.5f }, { "filter.sustain", 1.0f },
            { "filter.release", 0.8f },
            { "amp.attack", 0.6f }, { "amp.sustain", 0.9f }, { "amp.release", 1.0f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.4f },
            { "master.gain", -12.0f }, { "master.width", 0.8f } });

        add("FX Sweep Down", {
            { "op1.wave", 3.0f }, { "op1.level", 0.6f }, { "op1.release", 1.0f },
            { "op2.wave", 3.0f }, { "op2.ratio", 1.01f }, { "op2.level", 0.5f }, { "op2.release", 1.0f },
            { "filter.type", 1.0f }, { "filter.cutoff", 200.0f }, { "filter.reso", 3.0f },
            { "filter.env", 4.0f }, { "filter.attack", 0.001f }, { "filter.decay", 3.0f },
            { "filter.sustain", 0.0f }, { "filter.release", 0.8f },
            { "amp.decay", 3.0f }, { "amp.sustain", 0.0f }, { "amp.release", 1.0f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.4f },
            { "master.gain", -12.0f }, { "master.width", 0.8f } });

        add("FX Impact", {
            { "op1.ratio", 0.5f }, { "op1.level", 1.0f }, { "op1.decay", 1.5f }, { "op1.sustain", 0.0f },
            { "op1.release", 0.5f },
            { "op2.ratio", 1.41f }, { "op2.level", 0.5f }, { "op2.decay", 0.3f }, { "op2.sustain", 0.0f },
            { "op3.ratio", 3.7f }, { "op3.level", 0.4f }, { "op3.decay", 0.1f }, { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.8f }, { "matrix.s3d1", 0.6f },
            { "amp.decay", 2.0f }, { "amp.sustain", 0.0f }, { "amp.release", 2.0f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.5f }, { "fx.dist.mix", 0.5f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.5f }, { "fx.reverb.size", 0.9f },
            { "master.gain", -8.0f }, { "master.width", 0.7f } });

        add("FX Alien", {
            { "op1.level", 0.6f }, { "op1.release", 1.0f },
            { "op2.ratio", 2.47f }, { "op2.level", 0.5f }, { "op2.release", 1.0f },
            { "op3.ratio", 5.3f }, { "op3.level", 0.4f }, { "op3.release", 1.0f },
            { "matrix.s2d1", 0.7f }, { "matrix.s3d2", 0.5f },
            { "lfo1.wave", 4.0f }, { "lfo1.sync", 5.0f }, { "lfo1.pitch", 0.2f },
            { "amp.attack", 0.3f }, { "amp.release", 1.0f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.time", 0.35f }, { "fx.delay.fb", 0.6f },
            { "fx.delay.mix", 0.4f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.4f },
            { "master.gain", -10.0f }, { "master.width", 1.0f } });

        add("FX Wind", {
            { "op1.ratio", 7.13f }, { "op1.level", 0.5f }, { "op1.release", 2.0f },
            { "op2.ratio", 3.71f }, { "op2.level", 0.5f }, { "op2.release", 2.0f },
            { "matrix.s1d1", 0.9f }, { "matrix.s2d2", 0.9f }, { "matrix.s1d2", 0.5f }, { "matrix.s2d1", 0.5f },
            { "filter.type", 3.0f }, { "filter.cutoff", 900.0f }, { "filter.reso", 2.0f },
            { "lfo1.wave", 1.0f }, { "lfo1.rate", 0.2f }, { "lfo1.cutoff", 1.5f },
            { "amp.attack", 1.5f }, { "amp.sustain", 0.9f }, { "amp.release", 2.0f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.6f },
            { "master.gain", -14.0f }, { "master.width", 0.9f } });

        add("FX Robot Voice", {
            { "amp.mono", 1.0f }, { "amp.glide", 0.03f },
            { "op1.wave", 4.0f }, { "op1.level", 0.6f }, { "op1.release", 0.15f },
            { "op2.wave", 4.0f }, { "op2.ratio", 2.01f }, { "op2.level", 0.5f }, { "op2.release", 0.15f },
            { "matrix.s2d1", 0.3f },
            { "filter.type", 3.0f }, { "filter.cutoff", 1400.0f }, { "filter.reso", 5.0f },
            { "lfo1.wave", 3.0f }, { "lfo1.sync", 5.0f }, { "lfo1.trem", 0.5f },
            { "amp.release", 0.15f },
            { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 8.0f }, { "fx.crush.mix", 0.4f },
            { "master.gain", -10.0f } });

        add("FX Alarm", {
            { "op1.wave", 4.0f }, { "op1.level", 0.7f }, { "op1.release", 0.1f },
            { "lfo1.wave", 3.0f }, { "lfo1.rate", 2.5f }, { "lfo1.pitch", 0.3f },
            { "amp.sustain", 1.0f }, { "amp.release", 0.1f },
            { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 10.0f }, { "fx.crush.mix", 0.2f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.time", 0.2f }, { "fx.delay.fb", 0.3f },
            { "fx.delay.mix", 0.2f },
            { "master.gain", -10.0f } });

        add("FX Underwater", {
            { "op1.level", 0.7f }, { "op1.release", 2.0f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.3f }, { "op2.release", 2.0f },
            { "matrix.s2d1", 0.3f },
            { "filter.type", 2.0f }, { "filter.cutoff", 500.0f }, { "filter.reso", 3.0f },
            { "lfo1.rate", 0.4f }, { "lfo1.cutoff", 0.8f }, { "lfo1.pitch", 0.04f },
            { "lfo2.wave", 1.0f }, { "lfo2.rate", 0.13f }, { "lfo2.pitch", 0.03f },
            { "amp.attack", 0.8f }, { "amp.sustain", 0.9f }, { "amp.release", 2.0f },
            { "fx.chorus.bypass", 0.0f }, { "fx.chorus.mix", 0.6f },
            { "fx.phaser.bypass", 0.0f }, { "fx.phaser.depth", 0.7f }, { "fx.phaser.fb", 0.5f },
            { "fx.phaser.mix", 0.5f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.5f },
            { "master.gain", -10.0f }, { "master.width", 0.9f } });

        //==============================================================================
        // PC - PERCUSSION
        //==============================================================================
        add("PC Kick Deep", {
            { "op1.ratio", 0.25f }, { "op1.level", 1.0f }, { "op1.decay", 0.25f }, { "op1.sustain", 0.0f },
            { "op1.release", 0.1f },
            { "op2.ratio", 0.5f }, { "op2.level", 0.5f }, { "op2.attack", 0.001f }, { "op2.decay", 0.04f },
            { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.6f },
            { "amp.decay", 0.3f }, { "amp.sustain", 0.0f }, { "amp.release", 0.1f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.35f }, { "fx.dist.mix", 0.4f },
            { "tubes.bypass", 0.0f }, { "tubes.drive", 0.4f }, { "tubes.mix", 0.5f }, { "tubes.bass", 4.0f },
            { "master.gain", -5.0f }, { "master.width", 0.0f } });

        add("PC Kick 808", {
            { "op1.ratio", 0.5f }, { "op1.level", 1.0f }, { "op1.attack", 0.001f }, { "op1.decay", 1.0f },
            { "op1.sustain", 0.0f }, { "op1.release", 0.3f },
            { "op2.ratio", 1.0f }, { "op2.level", 0.3f }, { "op2.attack", 0.001f }, { "op2.decay", 0.03f },
            { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.5f },
            { "amp.decay", 1.2f }, { "amp.sustain", 0.0f }, { "amp.release", 0.3f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.3f }, { "fx.dist.mix", 0.3f },
            { "master.gain", -6.0f }, { "master.width", 0.0f } });

        add("PC Tom Low", {
            { "op1.ratio", 0.5f }, { "op1.level", 0.9f }, { "op1.decay", 0.35f }, { "op1.sustain", 0.0f },
            { "op1.release", 0.15f },
            { "op2.ratio", 1.4f }, { "op2.level", 0.4f }, { "op2.attack", 0.001f }, { "op2.decay", 0.06f },
            { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.5f },
            { "amp.decay", 0.4f }, { "amp.sustain", 0.0f }, { "amp.release", 0.2f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f }, { "fx.reverb.size", 0.4f },
            { "master.gain", -6.0f }, { "master.width", 0.3f } });

        add("PC Tom Mid", {
            { "op1.ratio", 1.0f }, { "op1.level", 0.9f }, { "op1.decay", 0.3f }, { "op1.sustain", 0.0f },
            { "op1.release", 0.12f },
            { "op2.ratio", 1.4f }, { "op2.level", 0.4f }, { "op2.attack", 0.001f }, { "op2.decay", 0.05f },
            { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.5f },
            { "amp.decay", 0.32f }, { "amp.sustain", 0.0f }, { "amp.release", 0.15f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f }, { "fx.reverb.size", 0.4f },
            { "master.gain", -6.0f }, { "master.width", 0.3f } });

        add("PC Tom High", {
            { "op1.ratio", 2.0f }, { "op1.level", 0.9f }, { "op1.decay", 0.25f }, { "op1.sustain", 0.0f },
            { "op1.release", 0.1f },
            { "op2.ratio", 1.4f }, { "op2.level", 0.4f }, { "op2.attack", 0.001f }, { "op2.decay", 0.04f },
            { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.5f },
            { "amp.decay", 0.28f }, { "amp.sustain", 0.0f }, { "amp.release", 0.12f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.2f }, { "fx.reverb.size", 0.4f },
            { "master.gain", -6.0f }, { "master.width", 0.3f } });

        add("PC Clap", {
            { "op1.ratio", 3.1f }, { "op1.level", 0.6f }, { "op1.attack", 0.001f }, { "op1.decay", 0.12f },
            { "op1.sustain", 0.0f }, { "op1.release", 0.1f },
            { "op2.ratio", 5.37f }, { "op2.level", 0.5f }, { "op2.attack", 0.001f }, { "op2.decay", 0.1f },
            { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.8f }, { "matrix.s2d2", 0.5f },
            { "filter.type", 3.0f }, { "filter.cutoff", 1500.0f }, { "filter.reso", 2.0f },
            { "amp.decay", 0.15f }, { "amp.sustain", 0.0f }, { "amp.release", 0.1f },
            { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 9.0f }, { "fx.crush.mix", 0.25f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.time", 0.03f }, { "fx.delay.fb", 0.5f },
            { "fx.delay.mix", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.3f },
            { "master.gain", -8.0f }, { "master.width", 0.4f } });

        add("PC Rimshot", {
            { "op1.ratio", 3.2f }, { "op1.level", 0.8f }, { "op1.attack", 0.001f }, { "op1.decay", 0.04f },
            { "op1.sustain", 0.0f }, { "op1.release", 0.03f },
            { "op2.ratio", 7.0f }, { "op2.level", 0.5f }, { "op2.attack", 0.001f }, { "op2.decay", 0.02f },
            { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.7f },
            { "filter.type", 4.0f }, { "filter.cutoff", 600.0f },
            { "amp.decay", 0.05f }, { "amp.sustain", 0.0f }, { "amp.release", 0.04f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.3f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.15f },
            { "master.gain", -8.0f }, { "master.width", 0.3f } });

        add("PC Cowbell", {
            { "op1.wave", 4.0f }, { "op1.ratio", 1.0f }, { "op1.level", 0.7f }, { "op1.decay", 0.5f },
            { "op1.sustain", 0.0f }, { "op1.release", 0.1f },
            { "op2.wave", 4.0f }, { "op2.ratio", 1.48f }, { "op2.level", 0.7f }, { "op2.decay", 0.5f },
            { "op2.sustain", 0.0f }, { "op2.release", 0.1f },
            { "filter.type", 3.0f }, { "filter.cutoff", 1200.0f }, { "filter.reso", 2.0f },
            { "amp.decay", 0.5f }, { "amp.sustain", 0.0f }, { "amp.release", 0.1f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.15f },
            { "master.gain", -10.0f }, { "master.width", 0.3f } });

        add("PC Conga", {
            { "op1.ratio", 1.0f }, { "op1.level", 0.85f }, { "op1.decay", 0.2f }, { "op1.sustain", 0.0f },
            { "op1.release", 0.1f },
            { "op2.ratio", 2.2f }, { "op2.level", 0.4f }, { "op2.attack", 0.001f }, { "op2.decay", 0.04f },
            { "op2.sustain", 0.0f },
            { "matrix.s2d1", 0.5f },
            { "filter.type", 1.0f }, { "filter.cutoff", 2500.0f },
            { "amp.decay", 0.22f }, { "amp.sustain", 0.0f }, { "amp.release", 0.12f },
            { "fx.reverb.bypass", 0.0f }, { "fx.reverb.mix", 0.15f },
            { "master.gain", -7.0f }, { "master.width", 0.3f } });

        add("PC Perc Hit", {
            { "op1.ratio", 2.0f }, { "op1.level", 0.8f }, { "op1.decay", 0.1f }, { "op1.sustain", 0.0f },
            { "op1.release", 0.06f },
            { "op2.ratio", 3.3f }, { "op2.level", 0.5f }, { "op2.attack", 0.001f }, { "op2.decay", 0.03f },
            { "op2.sustain", 0.0f },
            { "op3.ratio", 5.7f }, { "op3.level", 0.3f }, { "op3.attack", 0.001f }, { "op3.decay", 0.05f },
            { "op3.sustain", 0.0f },
            { "matrix.s2d1", 0.8f }, { "matrix.s3d2", 0.5f },
            { "amp.decay", 0.12f }, { "amp.sustain", 0.0f }, { "amp.release", 0.08f },
            { "fx.crush.bypass", 0.0f }, { "fx.crush.bits", 10.0f }, { "fx.crush.mix", 0.2f },
            { "fx.delay.bypass", 0.0f }, { "fx.delay.sync", 5.0f }, { "fx.delay.mix", 0.25f },
            { "master.gain", -8.0f }, { "master.width", 0.5f } });

        add("PC Hat Open", {
            { "op1.ratio", 3.0f }, { "op1.level", 0.7f }, { "op1.decay", 0.35f }, { "op1.sustain", 0.0f },
            { "op1.release", 0.2f },
            { "op2.ratio", 5.4f }, { "op2.level", 0.5f }, { "op2.decay", 0.3f }, { "op2.sustain", 0.0f },
            { "op3.ratio", 8.9f }, { "op3.level", 0.45f }, { "op3.decay", 0.25f }, { "op3.sustain", 0.0f },
            { "matrix.s1d1", 0.35f }, { "matrix.s2d1", 0.7f }, { "matrix.s3d1", 0.55f },
            { "filter.type", 4.0f }, { "filter.cutoff", 5000.0f },
            { "amp.decay", 0.35f }, { "amp.sustain", 0.0f }, { "amp.release", 0.2f },
            { "fx.dist.bypass", 0.0f }, { "fx.dist.drive", 0.35f }, { "fx.dist.mix", 0.4f },
            { "master.gain", -10.0f }, { "master.width", 0.5f } });
    }
}
