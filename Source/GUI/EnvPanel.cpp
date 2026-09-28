#include "EnvPanel.h"

namespace p64
{
    EnvPanel::EnvPanel(juce::AudioProcessorValueTreeState& s)
        : Panel("OPERATOR ENVELOPES  -  AMP ENVELOPE LIVES IN THE BOTTOM BAR  -  FILTER & LFO ENVS ON THE MOD PAGE"),
        apvts(s)
    {
        const char* letters[4] = { "A", "D", "S", "R" };
        const char* leaves[4] = { "attack", "decay", "sustain", "release" };

        for (int o = 0; o < 4; ++o)
        {
            opBox[o] = std::make_unique<Panel>("OP " + juce::String(o + 1) + "  -  " + opDisplayName(o));
            addAndMakeVisible(*opBox[o]);
            for (int i = 0; i < 4; ++i)
            {
                opF[(size_t)o][(size_t)i] = std::make_unique<VSlider>(apvts, pid::op(o, leaves[i]), letters[i]);
                opBox[(size_t)o]->addAndMakeVisible(*opF[(size_t)o][(size_t)i]);
            }
        }
    }

    void EnvPanel::resized()
    {
        auto area = getLocalBounds().reduced(8).withTrimmedTop(30);

        const int gap = 12;
        const int opW = (area.getWidth() - 3 * gap) / 4;
        for (int o = 0; o < 4; ++o)
        {
            opBox[(size_t)o]->setBounds(area.removeFromLeft(opW));
            area.removeFromLeft(o < 3 ? gap : 0);
            auto b = opBox[(size_t)o]->getLocalBounds().reduced(12).withTrimmedTop(30);
            const int fw = b.getWidth() / 4;
            for (int i = 0; i < 4; ++i)
                opF[(size_t)o][(size_t)i]->setBounds(b.removeFromLeft(fw));
        }
    }
}