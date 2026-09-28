#include "ModPanel.h"

namespace p64
{
ModPanel::ModPanel (juce::AudioProcessorValueTreeState& s,
                    std::atomic<float>* lfoUi0, std::atomic<float>* lfoUi1)
    : Panel ("MOD  -  FILTER PER VOICE  -  LFO 1/2 GLOBAL WITH SYNC + ENVELOPE"),
      apvts (s),
      filterBox ("FILTER  -  FM SUM -> FILTER -> AMP"),
      lfoBox1 ("LFO 1  -  ENV SCALES DEPTH  -  RETRIG ON NOTE"),
      lfoBox2 ("LFO 2  -  ENV SCALES DEPTH  -  RETRIG ON NOTE"),
      lfoLed { { lfoUi0 }, { lfoUi1 } }
{
    addAndMakeVisible (filterBox);
    addAndMakeVisible (lfoBox1);
    addAndMakeVisible (lfoBox2);

    // ---- filter -------------------------------------------------------------
    for (auto* t : { "OFF", "LP12", "LP24", "BP", "HP", "NOTCH" })
        fType.addItem (t, fType.getNumItems() + 1);
    filterBox.addAndMakeVisible (fType);
    fTypeAttach = std::make_unique<juce::ComboBoxParameterAttachment> (
        *apvts.getParameter (pid::filter ("type")), fType, nullptr);

    auto mk = [&] (juce::Component& parent, const char* leaf, const char* label, bool lcd)
    {
        auto r = std::make_unique<Rotary> (apvts, pid::filter (leaf), label, lcd);
        parent.addAndMakeVisible (*r);
        return r;
    };
    fCut  = mk (filterBox, "cutoff", "CUTOFF", true);
    fReso = mk (filterBox, "reso",   "RESO",   false);
    fKbt  = mk (filterBox, "kbt",    "KBT",    false);
    fEnv  = mk (filterBox, "env",    "ENV AMT", false);

    auto mkFader = [&] (juce::Component& parent, const char* leaf, const char* label)
    {
        auto f = std::make_unique<VSlider> (apvts, pid::filter (leaf), label);
        parent.addAndMakeVisible (*f);
        return f;
    };
    fA = mkFader (filterBox, "attack",  "A");
    fD = mkFader (filterBox, "decay",   "D");
    fS = mkFader (filterBox, "sustain", "S");
    fR = mkFader (filterBox, "release", "R");

    // ---- lfos ---------------------------------------------------------------
    for (int l = 0; l < 2; ++l)
    {
        auto& box = (l == 0 ? lfoBox1 : lfoBox2);

        for (auto* w : { "SIN", "TRI", "SAW", "SQR", "S&H" })
            lfoWave[l].addItem (w, lfoWave[l].getNumItems() + 1);
        box.addAndMakeVisible (lfoWave[l]);
        waveAttach[l] = std::make_unique<juce::ComboBoxParameterAttachment> (
            *apvts.getParameter (pid::lfo (l, "wave")), lfoWave[l], nullptr);

        lfoSync[l] = std::make_unique<SyncToggle> (apvts, pid::lfo (l, "sync"));
        box.addAndMakeVisible (*lfoSync[l]);

        auto mkL = [&] (const char* leaf, const char* label, bool lcd)
        {
            auto r = std::make_unique<Rotary> (apvts, pid::lfo (l, leaf), label, lcd);
            box.addAndMakeVisible (*r);
            return r;
        };
        lfoRate[l]  = mkL ("rate",  "RATE",  true);
        lfoPitch[l] = mkL ("pitch", "PITCH", false);
        lfoCut[l]   = mkL ("cutoff","CUT",   false);
        lfoTrem[l]  = mkL ("trem",  "TREM",  false);

        auto mkE = [&] (const char* leaf, const char* label)
        {
            auto f = std::make_unique<VSlider> (apvts, pid::lfo (l, leaf), label);
            box.addAndMakeVisible (*f);
            return f;
        };
        lfoEA[l] = mkE ("eA", "A");
        lfoED[l] = mkE ("eD", "D");
        lfoES[l] = mkE ("eS", "S");
        lfoER[l] = mkE ("eR", "R");

        box.addAndMakeVisible (lfoLed[l]);
    }
}

void ModPanel::resized()
{
    auto area = getLocalBounds().reduced (8).withTrimmedTop (22);

    auto filterArea = area.removeFromLeft (620);
    filterBox.setBounds (filterArea);

    auto fb = filterBox.getLocalBounds().reduced (10).withTrimmedTop (24);
    fType.setBounds (fb.removeFromTop (26).removeFromLeft (110));

    auto knobs = fb.removeFromTop (112);
    const int kw = knobs.getWidth() / 4;
    fCut->setBounds  (knobs.removeFromLeft (kw));
    fReso->setBounds (knobs.removeFromLeft (kw));
    fKbt->setBounds  (knobs.removeFromLeft (kw));
    fEnv->setBounds  (knobs);

    auto env = fb.removeFromTop (fb.getHeight() - 8);
    const int fw = env.getWidth() / 4;
    fA->setBounds (env.removeFromLeft (fw));
    fD->setBounds (env.removeFromLeft (fw));
    fS->setBounds (env.removeFromLeft (fw));
    fR->setBounds (env);

    auto lfoArea = area;
    const int boxH = (lfoArea.getHeight() - 12) / 2;
    lfoBox1.setBounds (lfoArea.removeFromTop (boxH));
    lfoArea.removeFromTop (12);
    lfoBox2.setBounds (lfoArea);

    for (int l = 0; l < 2; ++l)
    {
        auto& box = (l == 0 ? lfoBox1 : lfoBox2);
        auto b = box.getLocalBounds().reduced (10).withTrimmedTop (24);

        auto top = b.removeFromTop (26);
        lfoWave[l].setBounds (top.removeFromLeft (92).reduced (0, 1));
        lfoSync[l]->setBounds (top.removeFromLeft (168).withSizeKeepingCentre (164, 22));
        lfoLed[l].setBounds (top.removeFromRight (130).withSizeKeepingCentre (130, 12));

        auto knobs = b.removeFromTop (104);
        const int kw = knobs.getWidth() / 4;
        lfoRate[l]->setBounds  (knobs.removeFromLeft (kw));
        lfoPitch[l]->setBounds (knobs.removeFromLeft (kw));
        lfoCut[l]->setBounds   (knobs.removeFromLeft (kw));
        lfoTrem[l]->setBounds  (knobs);

        auto env = b.removeFromTop (b.getHeight() - 6);
        const int ew = env.getWidth() / 4;
        lfoEA[l]->setBounds (env.removeFromLeft (ew));
        lfoED[l]->setBounds (env.removeFromLeft (ew));
        lfoES[l]->setBounds (env.removeFromLeft (ew));
        lfoER[l]->setBounds (env);
    }
}
}