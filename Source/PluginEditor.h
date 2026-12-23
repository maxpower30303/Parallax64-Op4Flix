#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "GUI/Parallax64LookAndFeel.h"
#include "GUI/GridBackground.h"
#include "GUI/SharedWidgets.h"
#include "GUI/CoreOrb.h"
#include "GUI/ModMatrixComponent.h"
#include "GUI/OperatorPanel.h"
#include "GUI/ModPanel.h"
#include "GUI/EnvPanel.h"
#include "GUI/ArpPanel.h"
#include "GUI/EffectRack.h"
#include "GUI/TubesPanel.h"
#include "Presets.h"

namespace p64
{
    enum class Page { Engine, Mod, Env, Effects, Tubes };

    // CPU bar (no text - the "CPU" label lives next to it, same style as LEVEL).
    class CpuMeter : public juce::Component
    {
    public:
        explicit CpuMeter(std::atomic<float>* src) : src(src) {}
        void refresh() { repaint(); }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            const float v = src != nullptr
                ? juce::jlimit(0.0f, 1.0f, src->load(std::memory_order_relaxed)) : 0.0f;

            const int n = 12;                          // narrower bar than LEVEL
            const int lit = juce::roundToInt(v * (float)n);
            const float segW = b.getWidth() / (float)n;
            const float segY = b.getY() + (b.getHeight() - 10.0f) * 0.5f;
            for (int i = 0; i < n; ++i)
            {
                g.setColour(i < lit ? Theme::c(i >= n - 3 ? Theme::accentHot : Theme::accent)
                    : Theme::c(Theme::grid));
                g.fillRoundedRectangle(b.getX() + (float)i * segW, segY, segW - 2.0f, 10.0f, 1.5f);
            }
        }

    private:
        std::atomic<float>* src;
    };

    // Bottom bar as three labelled blocks, no outer header, full height.
    class MasterPanel : public Panel
    {
    public:
        MasterPanel(juce::AudioProcessorValueTreeState& s,
            std::atomic<float>* peakSrc, std::atomic<float>* cpuSrc)
            : Panel({}),
            envBox("AMP ENVELOPE"),
            arpBox("ARPEGGIATOR  -  HOLD NOTES, STEPS FIRE AT RATE"),
            meterBox("OUTPUT"),
            gain(s, "master.gain", "GAIN", true),
            width(s, "master.width", "WIDTH", true),
            glide(s, pid::amp("glide"), "GLIDE"),
            a(s, "amp.attack", "A"), d(s, "amp.decay", "D"),
            su(s, "amp.sustain", "S"), r(s, "amp.release", "R"),
            arp(s),
            peakMeter(peakSrc, true),
            cpu(cpuSrc)
        {
            // POLY / MONO voice mode switch (left of the amp envelope)
            for (auto* b : { &polyBtn, &monoBtn })
                addAndMakeVisible(*b);
            addAndMakeVisible(legBtn);
            legBtn.setClickingTogglesState(true);
            legAttach = std::make_unique<juce::ButtonParameterAttachment>(
                *s.getParameter(pid::amp("legato")), legBtn, nullptr);
            addAndMakeVisible(glide);
            glide.slider.setTextValueSuffix(" s");
            glide.slider.setPopupDisplayEnabled(true, true, nullptr);
            monoAttach = std::make_unique<juce::ParameterAttachment>(
                *s.getParameter(pid::amp("mono")),
                [this](float v)
                {
                    const bool mono = v > 0.5f;
                    monoBtn.setToggleState(mono, juce::dontSendNotification);
                    polyBtn.setToggleState(!mono, juce::dontSendNotification);
                });
            monoAttach->sendInitialUpdate();
            polyBtn.onClick = [this] { monoAttach->setValueAsCompleteGesture(0.0f); };
            monoBtn.onClick = [this] { monoAttach->setValueAsCompleteGesture(1.0f); };

            addAndMakeVisible(envBox);
            addAndMakeVisible(arpBox);
            addAndMakeVisible(meterBox);

            envBox.addAndMakeVisible(gain);
            envBox.addAndMakeVisible(a);
            envBox.addAndMakeVisible(d);
            envBox.addAndMakeVisible(su);
            envBox.addAndMakeVisible(r);

            arpBox.addAndMakeVisible(arp);

            levelLabel.setText("LEVEL", juce::dontSendNotification);
            levelLabel.setFont(Theme::font(13.0f));
            levelLabel.setColour(juce::Label::textColourId, Theme::c(Theme::text));
            levelLabel.setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
            levelLabel.setJustificationType(juce::Justification::centredLeft);

            cpuLabel.setText("CPU", juce::dontSendNotification);
            cpuLabel.setFont(Theme::font(13.0f));
            cpuLabel.setColour(juce::Label::textColourId, Theme::c(Theme::text));
            cpuLabel.setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
            cpuLabel.setJustificationType(juce::Justification::centredLeft);

            meterBox.addAndMakeVisible(width);
            meterBox.addAndMakeVisible(levelLabel);
            meterBox.addAndMakeVisible(peakMeter);
            meterBox.addAndMakeVisible(cpuLabel);
            meterBox.addAndMakeVisible(cpu);

        }

        void resized() override
        {
            auto area = getLocalBounds().reduced(10);

            const int envW = 360, arpW = 580, meterW = 320, gap = 20, modeW = 54, modeGap = 8;
            const int totalW = modeW + modeGap + envW + arpW + meterW + gap * 2;
            const int xStart = area.getX() + juce::jmax(0, (area.getWidth() - totalW) / 2);
            const int x0 = xStart + modeW + modeGap;

            {
                auto col = juce::Rectangle<int>(xStart, area.getY(), modeW, area.getHeight());
                const int bh = 22;
                col.removeFromTop(4);
                polyBtn.setBounds(col.removeFromTop(bh));
                col.removeFromTop(4);
                monoBtn.setBounds(col.removeFromTop(bh));
                col.removeFromTop(4);
                legBtn.setBounds(col.removeFromTop(bh));
                col.removeFromTop(2);
                glide.setBounds(col);
            }
            const int h = area.getHeight();

            envBox.setBounds(x0, area.getY(), envW, h);
            arpBox.setBounds(x0 + envW + gap, area.getY(), arpW, h);
            meterBox.setBounds(x0 + envW + gap + arpW + gap, area.getY(), meterW, h);

            auto eb = envBox.getLocalBounds();
            eb.removeFromTop(22);
            eb.reduce(4, 0);
            eb.removeFromBottom(2);

            gain.setBounds(eb.removeFromLeft(74).withSizeKeepingCentre(74, eb.getHeight() - 10));
            const int fw = eb.getWidth() / 4;
            a.setBounds(eb.removeFromLeft(fw).reduced(3, 0));
            d.setBounds(eb.removeFromLeft(fw).reduced(3, 0));
            su.setBounds(eb.removeFromLeft(fw).reduced(3, 0));
            r.setBounds(eb.reduced(3, 0));

            arp.setBounds(arpBox.getLocalBounds().reduced(10).withTrimmedTop(28));

            auto mb = meterBox.getLocalBounds().reduced(10).withTrimmedTop(28);
            width.setBounds(mb.removeFromLeft(74).withSizeKeepingCentre(74, mb.getHeight() - 10));
            mb.removeFromLeft(6);
            const int rowH = (mb.getHeight() - 12) / 2;
            const int rowW = juce::jmin(mb.getWidth() - 8, 280);

            auto row1 = mb.removeFromTop(rowH).withSizeKeepingCentre(rowW, 26);
            levelLabel.setBounds(row1.removeFromLeft(66));
            peakMeter.setBounds(row1);

            auto row2 = mb.removeFromBottom(rowH).withSizeKeepingCentre(rowW, 26);
            cpuLabel.setBounds(row2.removeFromLeft(66));
            cpu.setBounds(row2);
        }

        Panel envBox, arpBox, meterBox;

        juce::TextButton polyBtn{ "POLY" }, monoBtn{ "MONO" }, legBtn{ "LEG" };
        std::unique_ptr<juce::ButtonParameterAttachment> legAttach;
        std::unique_ptr<juce::ParameterAttachment> monoAttach;

        Rotary gain, width;
        Rotary glide;
        VSlider a, d, su, r;

        ArpStrip arp;

        juce::Label levelLabel;
        LedMeter peakMeter;
        juce::Label cpuLabel;
        CpuMeter cpu;
    };

    class Parallax64Op4FlixAudioProcessorEditor : public juce::AudioProcessorEditor,
        private juce::Timer
    {
    public:
        explicit Parallax64Op4FlixAudioProcessorEditor(Parallax64Op4FlixAudioProcessor& p);
        ~Parallax64Op4FlixAudioProcessorEditor() override;

        void paint(juce::Graphics&) override;
        void resized() override;

    private:
        void timerCallback() override;
        void setPage(Page p);
        void refreshPresetList();

        static constexpr int designW = 1400;
        static constexpr int designH = 800;

        Parallax64Op4FlixAudioProcessor& processor;
        juce::AudioProcessorValueTreeState& apvts;
        Parallax64LookAndFeel laf;
        Page page = Page::Engine;

        juce::Component canvas;

        GridBackground background;

        // header: logo image (embedded PNG) with the text title as fallback
        juce::ImageComponent logo;

        // transparent click area over the logo / title: opens the licence box
        struct ClickArea : juce::Component
        {
            ClickArea() { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
            void mouseUp(const juce::MouseEvent& e) override
            {
                if (onClick && e.mouseWasClicked() && contains(e.getPosition()))
                    onClick();
            }
            std::function<void()> onClick;
        } logoHit;
        juce::Label titleLabel, voicesLabel, limiterLabel;
        juce::TextButton presetPrev{ "<" }, presetNext{ ">" };
        juce::TextButton tabEngine{ "ENGINE" }, tabMod{ "MOD" }, tabEnv{ "ENV" },
            tabEffects{ "EFFECTS" }, tabTubes{ "TUBES" },
            initButton{ "INIT" }, saveButton{ "SAVE" },
            aboutButton{ "ABOUT" };
        juce::ToggleButton voicesLed, limiterLed;
        juce::ComboBox presetBox;
        std::vector<std::pair<juce::String, juce::File>> userPresets;
        std::array<std::atomic<float>*, 20> actParams{};   // 16 matrix depths + 4 op levels
        float limiterHold = 0.0f;
        int lastNoteFlash = 0;

        // engine page
        ModMatrixComponent matrix;
        CoreOrb core;
        juce::Label coreTitle;
        std::array<OperatorPanel, 4> opPanels;

        // mod / env pages
        ModPanel modPanel;
        EnvPanel envPanel;

        // effects / tubes pages
        EffectRack rack;
        TubesPanel tubesPanel;

        // shared bottom
        MasterPanel master;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Parallax64Op4FlixAudioProcessorEditor)
    };
}