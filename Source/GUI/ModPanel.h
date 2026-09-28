#pragma once
#include <JuceHeader.h>
#include "../Parameters/ParameterIDs.h"
#include "SharedWidgets.h"

namespace p64
{
    // Simple rectified LED strip showing the live (enveloped) LFO output.
    class LfoLed : public juce::Component
    {
    public:
        LfoLed(std::atomic<float>* source) : src(source) {}
        void refresh() { repaint(); }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            const float v = src != nullptr ? std::abs(src->load(std::memory_order_relaxed)) : 0.0f;
            const int n = 20;
            const int lit = juce::roundToInt(juce::jlimit(0.0f, 1.0f, v) * (float)n);

            for (int i = 0; i < n; ++i)
            {
                const float segW = b.getWidth() / (float)n;
                g.setColour(i < lit ? Theme::c(i >= n - 4 ? Theme::accentHot : Theme::accent)
                    : Theme::c(Theme::grid));
                g.fillRoundedRectangle(b.getX() + (float)i * segW, b.getY(), segW - 1.0f, b.getHeight(), 1.0f);
            }
        }

    private:
        std::atomic<float>* src;
    };

    // MOD sub-tab: filter section (left) + two LFOs (right, stacked) with
    // SYNC toggle and LFO envelope faders.
    class ModPanel : public Panel
    {
    public:
        ModPanel(juce::AudioProcessorValueTreeState& s,
            std::atomic<float>* lfoUi0, std::atomic<float>* lfoUi1);
        void resized() override;
        void refresh() { lfoLed[0].refresh(); lfoLed[1].refresh(); }

    private:
        juce::AudioProcessorValueTreeState& apvts;

        Panel filterBox;
        juce::ComboBox fType;
        std::unique_ptr<juce::ComboBoxParameterAttachment> fTypeAttach;
        std::unique_ptr<Rotary> fCut, fReso, fKbt, fEnv;
        std::unique_ptr<VSlider> fA, fD, fS, fR;

        // performance modulation: 4 slots of SOURCE -> DEST @ AMOUNT
        Panel slotBox;
        juce::ComboBox bendBox;
        juce::Label bendLabel;
        std::unique_ptr<juce::ComboBoxParameterAttachment> bendAttach;
        juce::ComboBox slotSrc[4], slotDst[4];
        juce::Slider slotAmt[4];
        std::unique_ptr<juce::ComboBoxParameterAttachment> slotSrcAttach[4], slotDstAttach[4];
        std::unique_ptr<juce::SliderParameterAttachment> slotAmtAttach[4];

        Panel lfoBox1, lfoBox2;
        juce::ComboBox lfoWave[2];
        std::unique_ptr<juce::ComboBoxParameterAttachment> waveAttach[2];
        std::unique_ptr<SyncToggle> lfoSync[2];
        std::unique_ptr<Rotary> lfoRate[2], lfoPitch[2], lfoCut[2], lfoTrem[2];
        std::unique_ptr<VSlider> lfoEA[2], lfoED[2], lfoES[2], lfoER[2];
        LfoLed lfoLed[2];
    };
}