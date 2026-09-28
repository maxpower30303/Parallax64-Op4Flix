#pragma once
#include <JuceHeader.h>
#include "../Parameters/ParameterIDs.h"
#include "SharedWidgets.h"

namespace p64
{
    // Solar naming canon: OP1 SOLAR, OP2 FLARE, OP3 CORONA, OP4 PROMINENCE.
    inline const char* opDisplayName(int i)
    {
        static const char* names[4] = { "SOLAR", "FLARE", "CORONA", "PROMINENCE" };
        return names[i];
    }

    // Horizontal operator strip: meter | LEVEL | RATIO | HZ (symmetric) | MODE.
    // ADSR editing lives on the ENV page now.
    class OperatorPanel : public Panel
    {
    public:
        OperatorPanel(juce::AudioProcessorValueTreeState& s, int opIndex, std::atomic<float>* envSrc);
        void resized() override;
        void refreshMeter() { meter.refresh(); }

    private:
        int index;
        juce::AudioProcessorValueTreeState& apvts;
        ModeSwitch mode;
        juce::ComboBox waveBox;
        std::unique_ptr<juce::ComboBoxParameterAttachment> waveAttach;
        LedMeter meter;
        std::unique_ptr<juce::ParameterAttachment> modeWatch;
        std::unique_ptr<Rotary> ratio, fixedHz, level;
    };
}