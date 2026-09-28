#include "ArpPanel.h"

namespace p64
{
    ArpStrip::ArpStrip(juce::AudioProcessorValueTreeState& s) : apvts(s)
    {
        // the ARP chip doubles as the on/off switch (glows when active)
        arpBtn.setClickingTogglesState(true);
        addAndMakeVisible(arpBtn);
        onAttach = std::make_unique<juce::ButtonParameterAttachment>(
            *apvts.getParameter(pid::arp("on")), arpBtn, nullptr);

        for (auto* m : { "UP", "DOWN", "UP DOWN", "RANDOM" })
            modeCombo.addItem(m, modeCombo.getNumItems() + 1);
        addAndMakeVisible(modeCombo);
        modeAttach = std::make_unique<juce::ComboBoxParameterAttachment>(
            *apvts.getParameter(pid::arp("mode")), modeCombo, nullptr);

        for (auto* r : { "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" })
            rateCombo.addItem(r, rateCombo.getNumItems() + 1);
        addAndMakeVisible(rateCombo);
        rateAttach = std::make_unique<juce::ComboBoxParameterAttachment>(
            *apvts.getParameter(pid::arp("rate")), rateCombo, nullptr);

        // grid sync: locks the steps to the host beat position when rolling
        syncBtn.setButtonText("SYNC");
        addAndMakeVisible(syncBtn);
        syncAttach = std::make_unique<juce::ButtonParameterAttachment>(
            *apvts.getParameter(pid::arp("sync")), syncBtn, nullptr);

        octRot = std::make_unique<Rotary>(apvts, pid::arp("octaves"), "OCT");
        gateRot = std::make_unique<Rotary>(apvts, pid::arp("gate"), "GATE");
        addAndMakeVisible(*octRot);
        addAndMakeVisible(*gateRot);

        addAndMakeVisible(randBtn);
        randBtn.onClick = [this]
            {
                juce::Random r;
                for (int i = 0; i < 8; ++i)
                    if (auto* p = apvts.getParameter(pid::arpStep(i)))
                        p->setValueNotifyingHost(r.nextBool() ? 1.0f : 0.0f);
            };

        for (int i = 0; i < 8; ++i)
        {
            stepBtn[i].setButtonText(juce::String(i + 1));
            stepBtn[i].setClickingTogglesState(true);
            addAndMakeVisible(stepBtn[i]);
            stepAttach.push_back(std::make_unique<juce::ButtonParameterAttachment>(
                *apvts.getParameter(pid::arpStep(i)), stepBtn[i], nullptr));
        }
    }

    void ArpStrip::resized()
    {
        auto b = getLocalBounds();

        // ARP on/off chip
        arpBtn.setBounds(b.removeFromLeft(58).withSizeKeepingCentre(54, 30));
        b.removeFromLeft(6);

        // MODE, RATE and SYNC stacked vertically, compact
        auto combos = b.removeFromLeft(110);
        const int rowH = (combos.getHeight() - 12) / 3;
        modeCombo.setBounds(combos.removeFromTop(rowH).reduced(2, 1));
        combos.removeFromTop(6);
        rateCombo.setBounds(combos.removeFromTop(rowH).reduced(2, 1));
        combos.removeFromTop(6);
        syncBtn.setBounds(combos.removeFromTop(rowH).withSizeKeepingCentre(74, rowH - 2));
        b.removeFromLeft(6);

        // octave + gate knobs
        octRot->setBounds(b.removeFromLeft(62));
        b.removeFromLeft(4);
        gateRot->setBounds(b.removeFromLeft(62));
        b.removeFromLeft(6);

        // dice button
        randBtn.setBounds(b.removeFromLeft(58).withSizeKeepingCentre(54, 28));
        b.removeFromLeft(8);

        // 8 step toggles fill the remaining width
        const int sw = b.getWidth() / 8;
        for (int i = 0; i < 8; ++i)
            stepBtn[i].setBounds(b.removeFromLeft(sw).reduced(3, 26));
    }
}