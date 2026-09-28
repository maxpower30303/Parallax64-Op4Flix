#pragma once
#include <JuceHeader.h>
#include "../Parameters/ParameterIDs.h"
#include "SharedWidgets.h"
#include "OperatorPanel.h"   // opDisplayName

namespace p64
{
    // ENV sub-tab: the four operator envelopes (amp env lives in the bottom bar).
    class EnvPanel : public Panel
    {
    public:
        explicit EnvPanel(juce::AudioProcessorValueTreeState& s);
        void resized() override;

    private:
        juce::AudioProcessorValueTreeState& apvts;
        std::array<std::unique_ptr<Panel>, 4> opBox;
        std::array<std::array<std::unique_ptr<VSlider>, 4>, 4> opF;
    };
}