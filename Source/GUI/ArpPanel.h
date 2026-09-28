#pragma once
#include <JuceHeader.h>
#include "../Parameters/ParameterIDs.h"
#include "SharedWidgets.h"

namespace p64
{
    // Compact horizontal ARP strip, permanently docked in the bottom bar.
    // The "ARP" chip is the on/off switch; MODE/RATE combos and a grid-SYNC
    // toggle are stacked in one column.
    class ArpStrip : public juce::Component
    {
    public:
        explicit ArpStrip(juce::AudioProcessorValueTreeState& s);
        void resized() override;

    private:
        juce::AudioProcessorValueTreeState& apvts;

        juce::TextButton arpBtn{ "ARP" };
        std::unique_ptr<juce::ButtonParameterAttachment> onAttach;
        juce::ComboBox modeCombo, rateCombo;
        std::unique_ptr<juce::ComboBoxParameterAttachment> modeAttach, rateAttach;
        juce::ToggleButton syncBtn;
        std::unique_ptr<juce::ButtonParameterAttachment> syncAttach;
        std::unique_ptr<Rotary> octRot, gateRot;
        juce::TextButton randBtn{ "RAND" };
        juce::ToggleButton stepBtn[8];
        std::vector<std::unique_ptr<juce::ButtonParameterAttachment>> stepAttach;
    };
}