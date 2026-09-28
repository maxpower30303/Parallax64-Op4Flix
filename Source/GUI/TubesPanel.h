#pragma once
#include <JuceHeader.h>
#include "../Parameters/ParameterIDs.h"
#include "SharedWidgets.h"

namespace p64
{
    // Procedural tube lamp: glass envelope, inner plate and a glowing filament
    // zig-zag. HEAT is driven by the DRIVE knob (base) plus the audio peak
    // (flutter). The filament visibly SWAYS while glowing - amplitude and speed
    // grow with DRIVE - and hangs straight and cold when bypassed. (If you ever
    // deliver own PNG art, this component is the single swap point.)
    class TubeLamp : public juce::Component
    {
    public:
        TubeLamp(juce::AudioProcessorValueTreeState& s, std::atomic<float>* peakSrc)
            : param(*s.getParameter(pid::tubes("bypass"))),
            attach(param, [this](float) { refresh(); }, nullptr),
            peak(peakSrc),
            driveSrc(s.getRawParameterValue(pid::tubes("drive")))
        {
            attach.sendInitialUpdate();
        }

        // editor timer (~30 Hz): advances the filament animation
        void refresh()
        {
            on = param.getValue() < 0.5f;
            time += 1.0 / 30.0;
            repaint();
        }

        void paint(juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced(8.0f);
            const float w = b.getWidth();
            const float glassH = b.getHeight() * 0.72f;
            auto glass = juce::Rectangle<float>(b.getX(), b.getY(), w, glassH);
            auto baseR = juce::Rectangle<float>(b.getCentreX() - w * 0.22f,
                glass.getBottom() - 2.0f,
                w * 0.44f, b.getHeight() - glassH + 2.0f);

            const float pk = peak != nullptr
                ? juce::jlimit(0.0f, 1.0f, peak->load(std::memory_order_relaxed)) : 0.0f;
            const float drv = driveSrc != nullptr
                ? juce::jlimit(0.0f, 1.0f, driveSrc->load(std::memory_order_relaxed)) : 0.35f;

            // heat: base from DRIVE, flutter from the audio peak
            const float heat = on ? juce::jlimit(0.25f, 1.0f,
                0.30f + 0.45f * drv + 0.25f * pk) : 0.0f;
            // filament sway: amplitude and speed grow with DRIVE, flutter w/ peak
            const float wobble = on ? (1.2f + 5.5f * drv) * (0.6f + 0.4f * pk) : 0.0f;
            const float swayHz = 12.0f + 20.0f * drv;

            // ambient glow behind the glass
            if (on)
            {
                juce::ColourGradient glow(Theme::c(Theme::accent).withAlpha(0.20f + 0.25f * heat),
                    glass.getCentreX(), glass.getCentreY(),
                    juce::Colours::transparentBlack,
                    glass.getCentreX(), glass.getY(), true);
                g.setGradientFill(glow);
                g.fillEllipse(glass.expanded(20.0f));
            }

            // glass envelope
            juce::ColourGradient glassG(Theme::c(Theme::panel).brighter(0.18f),
                glass.getX(), glass.getY(),
                Theme::c(Theme::panelDeep),
                glass.getRight(), glass.getBottom(), false);
            g.setGradientFill(glassG);
            g.fillRoundedRectangle(glass, w * 0.35f);
            g.setColour(Theme::c(Theme::gold).withAlpha(on ? 0.7f : 0.35f));
            g.drawRoundedRectangle(glass, w * 0.35f, 1.2f);

            // warm tint on the glass while hot
            if (on)
            {
                g.setColour(Theme::c(Theme::accent).withAlpha(0.10f * heat));
                g.fillRoundedRectangle(glass, w * 0.35f);
            }

            // glass highlight stripe
            g.setColour(juce::Colours::white.withAlpha(0.06f));
            g.fillRoundedRectangle(glass.reduced(w * 0.28f, 8.0f)
                .withTrimmedBottom(glass.getHeight() * 0.35f), w * 0.2f);

            // inner plate
            auto plate = glass.reduced(w * 0.24f, glass.getHeight() * 0.28f).withTrimmedBottom(4.0f);
            g.setColour(Theme::c(Theme::panelDeep).brighter(0.04f));
            g.fillRoundedRectangle(plate, 3.0f);
            g.setColour(Theme::c(Theme::grid));
            g.drawRoundedRectangle(plate, 3.0f, 1.0f);

            // filament zig-zag with sine sway (amplitude/speed from DRIVE + peak)
            const float fx = plate.getCentreX();
            const float fy0 = plate.getY() + 4.0f;
            const float fy1 = plate.getBottom() - 4.0f;
            const int segs = 8;

            juce::Path fil;
            fil.startNewSubPath(fx - w * 0.09f, fy0);
            for (int i = 1; i <= segs; ++i)
            {
                const float t = (float)i / (float)segs;
                float xx = fx + ((i % 2 == 0) ? w * 0.09f : -w * 0.09f);
                xx += std::sin(time * swayHz + t * 9.0f) * wobble;
                fil.lineTo(xx, fy0 + t * (fy1 - fy0));
            }

            if (on)
            {
                g.setColour(Theme::c(Theme::accentHot).withAlpha(0.20f * heat));
                g.strokePath(fil, juce::PathStrokeType(8.0f));
                g.setColour(Theme::c(Theme::accent).withAlpha(0.55f * heat));
                g.strokePath(fil, juce::PathStrokeType(4.5f));
            }
            g.setColour(on ? Theme::c(Theme::accentHot).withAlpha(0.85f)
                : Theme::c(Theme::grid).brighter(0.1f));
            g.strokePath(fil, juce::PathStrokeType(1.8f));

            // base + pins
            g.setColour(Theme::c(Theme::panel).brighter(0.08f));
            g.fillRoundedRectangle(baseR, 2.0f);
            g.setColour(Theme::c(Theme::grid));
            g.drawRoundedRectangle(baseR, 2.0f, 1.0f);
            for (int i = 0; i < 4; ++i)
            {
                const float px = baseR.getCentreX() + (float)(i - 1.5) * w * 0.09f;
                g.setColour(Theme::c(Theme::textDim));
                g.fillRect(px - 1.0f, baseR.getBottom(), 2.0f, 7.0f);
            }
        }

    private:
        juce::RangedAudioParameter& param;
        juce::ParameterAttachment attach;
        std::atomic<float>* peak;
        std::atomic<float>* driveSrc;
        bool on = false;
        double time = 0.0;
    };

    // TUBES sub-tab: lamp + power switch + type + knobs.
    class TubesPanel : public Panel
    {
    public:
        TubesPanel(juce::AudioProcessorValueTreeState& s, std::atomic<float>* peakSrc);
        void resized() override;
        void refresh() { lamp.refresh(); }

    private:
        juce::AudioProcessorValueTreeState& apvts;
        TubeLamp lamp;

        // power switch: lit = tube on (bypass param inverted)
        struct TubePower : juce::Component
        {
            TubePower(juce::AudioProcessorValueTreeState& s)
                : param(*s.getParameter(pid::tubes("bypass"))),
                attach(param, [this](float) { refresh(); }, nullptr)
            {
                btn.setButtonText("TUBE ON");
                btn.setClickingTogglesState(true);
                btn.onClick = [this]
                    {
                        param.beginChangeGesture();
                        param.setValueNotifyingHost(btn.getToggleState() ? 0.0f : 1.0f);
                        param.endChangeGesture();
                    };
                addAndMakeVisible(btn);
                attach.sendInitialUpdate();
            }

            void resized() override { btn.setBounds(getLocalBounds()); }

            void refresh()
            {
                btn.setToggleState(param.getValue() < 0.5f, juce::dontSendNotification);
            }

            juce::RangedAudioParameter& param;
            juce::ParameterAttachment attach;
            juce::TextButton btn;
        };

        TubePower power;
        juce::ComboBox typeCombo;
        std::unique_ptr<juce::ComboBoxParameterAttachment> typeAttach;
        std::unique_ptr<Rotary> drive, bias, bass, mix;
        juce::Label hint;
    };
}