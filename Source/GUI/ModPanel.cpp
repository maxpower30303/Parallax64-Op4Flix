#include "ModPanel.h"

namespace p64
{
ModPanel::ModPanel (juce::AudioProcessorValueTreeState& s,
                    std::atomic<float>* lfoUi0, std::atomic<float>* lfoUi1)
    : Panel ("MOD  -  FILTER PER VOICE  -  LFO 1/2 GLOBAL WITH SYNC + ENVELOPE"),
      apvts (s),
      filterBox ("FILTER  -  FM SUM -> FILTER -> AMP"),
      slotBox ("PERFORMANCE MOD  -  VEL / MODWHEEL / AT / KEY"),
      lfoBox1 ("LFO 1  -  ENV SCALES DEPTH  -  RETRIG ON NOTE"),
      lfoBox2 ("LFO 2  -  ENV SCALES DEPTH  -  RETRIG ON NOTE"),
      lfoLed { { lfoUi0 }, { lfoUi1 } }
{
    addAndMakeVisible (filterBox);
    addAndMakeVisible (slotBox);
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

    // ---- performance mod slots ----------------------------------------------
    for (auto* t : { "1", "2", "3", "5", "7", "12", "24" })
        bendBox.addItem (t, bendBox.getNumItems() + 1);
    slotBox.addAndMakeVisible (bendBox);
    bendAttach = std::make_unique<juce::ComboBoxParameterAttachment> (
        *apvts.getParameter (pid::amp ("bend")), bendBox, nullptr);
    bendLabel.setText ("BEND +-ST", juce::dontSendNotification);
    bendLabel.setFont (Theme::font (13.0f));
    bendLabel.setColour (juce::Label::textColourId, Theme::c (Theme::text));
    bendLabel.setJustificationType (juce::Justification::centredRight);
    slotBox.addAndMakeVisible (bendLabel);

    for (int i = 0; i < 4; ++i)
    {
        for (auto* t : { "OFF", "VELOCITY", "MODWHEEL", "AFTERTOUCH", "KEY" })
            slotSrc[i].addItem (t, slotSrc[i].getNumItems() + 1);
        for (auto* t : { "CUTOFF", "OP1 LEVEL", "OP2 LEVEL", "OP3 LEVEL", "OP4 LEVEL", "PITCH", "VOLUME" })
            slotDst[i].addItem (t, slotDst[i].getNumItems() + 1);

        slotAmt[i].setSliderStyle (juce::Slider::LinearHorizontal);
        slotAmt[i].setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 20);
        slotAmt[i].setDoubleClickReturnValue (true, 0.0);

        slotBox.addAndMakeVisible (slotSrc[i]);
        slotBox.addAndMakeVisible (slotDst[i]);
        slotBox.addAndMakeVisible (slotAmt[i]);

        slotSrcAttach[i] = std::make_unique<juce::ComboBoxParameterAttachment> (
            *apvts.getParameter (pid::modSlot (i, "src")), slotSrc[i], nullptr);
        slotDstAttach[i] = std::make_unique<juce::ComboBoxParameterAttachment> (
            *apvts.getParameter (pid::modSlot (i, "dst")), slotDst[i], nullptr);
        slotAmtAttach[i] = std::make_unique<juce::SliderParameterAttachment> (
            *apvts.getParameter (pid::modSlot (i, "amt")), slotAmt[i], nullptr);
    }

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

    auto leftCol = area.removeFromLeft (620);
    auto filterArea = leftCol.removeFromTop (330);
    leftCol.removeFromTop (12);
    filterBox.setBounds (filterArea);

    slotBox.setBounds (leftCol);
    {
        auto full = slotBox.getLocalBounds().reduced (10);
        auto head = full.removeFromTop (24);
        bendBox.setBounds (head.removeFromRight (64).reduced (0, 1));
        bendLabel.setBounds (head.removeFromRight (90));
        auto sb = full;
        const int rowH = sb.getHeight() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto row = sb.removeFromTop (rowH).withSizeKeepingCentre (sb.getWidth(), 28);
            slotSrc[i].setBounds (row.removeFromLeft (130));
            row.removeFromLeft (8);
            slotDst[i].setBounds (row.removeFromLeft (130));
            row.removeFromLeft (8);
            slotAmt[i].setBounds (row);
        }
    }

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