#include "TubesPanel.h"

namespace p64
{
    TubesPanel::TubesPanel(juce::AudioProcessorValueTreeState& s, std::atomic<float>* peakSrc)
        : Panel("TUBES  -  WARMTH STAGE  -  SIGNAL: FX CHAIN -> TUBES -> MASTER SUM"),
        apvts(s),
        lamp(s, peakSrc),
        power(s)
    {
        addAndMakeVisible(lamp);
        addAndMakeVisible(power);

        typeCombo.addItem("TRIODE (WARM)", 1);
        typeCombo.addItem("PENTODE (PUNCH)", 2);
        addAndMakeVisible(typeCombo);
        typeAttach = std::make_unique<juce::ComboBoxParameterAttachment>(
            *apvts.getParameter(pid::tubes("type")), typeCombo, nullptr);

        auto mk = [&](const char* leaf, const char* label)
            {
                auto r = std::make_unique<Rotary>(apvts, pid::tubes(leaf), label, true);
                addAndMakeVisible(*r);
                return r;
            };
        drive = mk("drive", "DRIVE");
        bias = mk("bias", "BIAS");
        bass = mk("bass", "BASS");
        mix = mk("mix", "MIX");

        hint.setText("TRIODE = WARM / EVEN HARMONICS (SOFTENS FM HARSH)   -   "
            "PENTODE = PUNCHY / ODD HARMONICS   -   BASS = LOW SHELF 120 HZ   -   "
            "MIX = DRY/WET",
            juce::dontSendNotification);
        hint.setFont(Theme::font(12.0f));
        hint.setColour(juce::Label::textColourId, Theme::c(Theme::textDim));
        hint.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(hint);
    }

    void TubesPanel::resized()
    {
        auto area = getLocalBounds().reduced(10).withTrimmedTop(30);

        lamp.setBounds(area.removeFromLeft(240).reduced(4));

        auto right = area.reduced(10, 4);

        auto top = right.removeFromTop(44);
        power.setBounds(top.removeFromLeft(170).withSizeKeepingCentre(164, 30));
        top.removeFromLeft(20);
        typeCombo.setBounds(top.withSizeKeepingCentre(180, 26));

        right.removeFromTop(14);
        auto knobs = right.removeFromTop(210);
        const int kw = knobs.getWidth() / 4;
        drive->setBounds(knobs.removeFromLeft(kw));
        bias->setBounds(knobs.removeFromLeft(kw));
        bass->setBounds(knobs.removeFromLeft(kw));
        mix->setBounds(knobs);

        right.removeFromTop(14);
        hint.setBounds(right.removeFromTop(36));
    }
}