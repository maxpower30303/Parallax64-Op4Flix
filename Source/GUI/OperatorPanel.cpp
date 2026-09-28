#include "OperatorPanel.h"

namespace p64
{
    OperatorPanel::OperatorPanel(juce::AudioProcessorValueTreeState& s, int opIndex, std::atomic<float>* envSrc)
        : Panel(juce::String("OP ") + juce::String(opIndex + 1) + "  -  " + opDisplayName(opIndex)),
        index(opIndex), apvts(s),
        mode(s, pid::op(index, "mode")),
        meter(envSrc)
    {
        addAndMakeVisible(mode);
        addAndMakeVisible(meter);

        for (auto* w : { "SINE", "HALF", "ABS", "SAW", "SQUARE", "TRI" })
            waveBox.addItem(w, waveBox.getNumItems() + 1);
        addAndMakeVisible(waveBox);
        waveAttach = std::make_unique<juce::ComboBoxParameterAttachment>(
            *apvts.getParameter(pid::op(index, "wave")), waveBox, nullptr);

        auto makeRotary = [&](const char* leaf, const char* text)
            {
                auto r = std::make_unique<Rotary>(apvts, pid::op(index, leaf), text, true);
                addAndMakeVisible(*r);
                return r;
            };
        level = makeRotary("level", "LEVEL");
        ratio = makeRotary("ratio", "RATIO");
        fixedHz = makeRotary("fixed", "HZ");

        // dim the frequency control that is currently not in use
        auto updateEnable = [this](float)
            {
                const bool isRatio = apvts.getParameter(pid::op(index, "mode"))->getValue() < 0.5f;
                ratio->slider.setEnabled(isRatio);
                fixedHz->slider.setEnabled(!isRatio);
            };
        modeWatch = std::make_unique<juce::ParameterAttachment>(
            *apvts.getParameter(pid::op(index, "mode")), updateEnable, nullptr);
        modeWatch->sendInitialUpdate();
    }

    void OperatorPanel::resized()
    {
        auto area = getLocalBounds().reduced(10).withTrimmedTop(30);

        // live meter strip on the left edge
        meter.setBounds(area.removeFromLeft(12).withSizeKeepingCentre(10, area.getHeight() - 12));
        area.removeFromLeft(8);

        // mode switch: large block on the right edge so "RATIO"/"FIXED" is
        // fully visible (LED + complete word)
        auto right = area.removeFromRight(96);
        mode.setBounds(right.removeFromTop(38).reduced(2, 0));
        right.removeFromTop(6);
        waveBox.setBounds(right.removeFromTop(28).reduced(2, 0));
        area.removeFromRight(8);

        // LEVEL, RATIO and HZ share the remaining width equally (symmetric)
        const int kw = area.getWidth() / 3;
        level->setBounds(area.removeFromLeft(kw).reduced(3));
        ratio->setBounds(area.removeFromLeft(kw).reduced(3));
        fixedHz->setBounds(area.reduced(3));
    }
}