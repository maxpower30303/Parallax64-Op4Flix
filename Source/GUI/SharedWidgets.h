#pragma once
#include <JuceHeader.h>
#include "Parallax64LookAndFeel.h"

namespace p64
{
    //==============================================================================
    // MIDI Learn broker
    struct MidiLearn
    {
        inline static std::function<void(const juce::String&)> requestLearn;
        inline static std::function<void(const juce::String&)> requestUnlearn;

        static void showMenu(const juce::String& paramId)
        {
            juce::PopupMenu m;
            m.addItem(1, "MIDI LEARN...");
            m.addItem(2, "MIDI UNLEARN");
            m.showMenuAsync(juce::PopupMenu::Options(), [paramId](int result)
                {
                    if (result == 1 && requestLearn)   requestLearn(paramId);
                    if (result == 2 && requestUnlearn) requestUnlearn(paramId);
                });
        }
    };

    struct LearnSlider : juce::Slider
    {
        juce::String paramId;

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
            {
                MidiLearn::showMenu(paramId);
                return;
            }
            juce::Slider::mouseDown(e);
        }
    };

    //==============================================================================
    // Bordered panel with a title strip; panels created with an empty title draw
    // no header text and no accent bar (used by the bottom-bar sections).
    class Panel : public juce::Component
    {
    public:
        explicit Panel(const juce::String& titleText) : title(titleText) {}

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced(1.0f);
            g.setColour(Theme::c(Theme::panel).withAlpha(0.88f));
            g.fillRoundedRectangle(b, 4.0f);
            g.setColour(Theme::c(Theme::grid));
            g.drawRoundedRectangle(b, 4.0f, 1.0f);

            if (title.isNotEmpty())
            {
                g.setColour(Theme::c(Theme::textDim));
                g.setFont(Theme::font(15.0f));
                g.drawText(title, 12, 4, getWidth() - 24, 20, juce::Justification::centredLeft);
                g.setColour(Theme::c(Theme::accent));
                g.fillRect(12, 26, 32, 2);
            }
        }

    private:
        juce::String title;
    };

    // Rotary knob bound to a parameter; optional LCD-style readout below.
    struct Rotary : juce::Component
    {
        Rotary(juce::AudioProcessorValueTreeState& s, const juce::String& paramID,
            const juce::String& labelText, bool withLcd = false)
            : attach(*s.getParameter(paramID), slider, nullptr)
        {
            slider.paramId = paramID;
            slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                juce::MathConstants<float>::pi * 2.75f, true);
            if (withLcd)
            {
                slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 17);
                slider.setColour(juce::Slider::textBoxTextColourId, Theme::c(Theme::accentHot));
            }
            else
            {
                slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            }

            label.setText(labelText, juce::dontSendNotification);
            label.setJustificationType(juce::Justification::centred);
            label.setColour(juce::Label::textColourId, Theme::c(Theme::text));
            label.setFont(Theme::font(13.0f));

            addAndMakeVisible(slider);
            addAndMakeVisible(label);
        }

        void resized() override
        {
            auto b = getLocalBounds();
            label.setBounds(b.removeFromBottom(15));
            slider.setBounds(b.reduced(1));
        }

        LearnSlider slider;
        juce::Label label;
        juce::SliderParameterAttachment attach;
    };

    // Small vertical fader with a letter label
    struct VSlider : juce::Component
    {
        VSlider(juce::AudioProcessorValueTreeState& s, const juce::String& paramID,
            const juce::String& labelText)
            : attach(*s.getParameter(paramID), slider, nullptr)
        {
            slider.paramId = paramID;
            slider.setSliderStyle(juce::Slider::LinearVertical);
            slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);

            label.setText(labelText, juce::dontSendNotification);
            label.setJustificationType(juce::Justification::centred);
            label.setColour(juce::Label::textColourId, Theme::c(Theme::text));
            label.setFont(Theme::font(13.0f));

            addAndMakeVisible(slider);
            addAndMakeVisible(label);
        }

        void resized() override
        {
            auto b = getLocalBounds();
            label.setBounds(b.removeFromBottom(15));
            slider.setBounds(b.reduced(2, 0));
        }

        LearnSlider slider;
        juce::Label label;
        juce::SliderParameterAttachment attach;
    };

    // SYNC toggle + note-value combo
    struct SyncToggle : juce::Component
    {
        SyncToggle(juce::AudioProcessorValueTreeState& s, const juce::String& paramID)
            : param(*s.getParameter(paramID)),
            attach(param, [this](float) { refresh(); }, nullptr)
        {
            addAndMakeVisible(btn);
            addAndMakeVisible(combo);

            combo.addItem("FREE", 1);
            combo.addItem("1/1", 2);
            combo.addItem("1/2", 3);
            combo.addItem("1/4", 4);
            combo.addItem("1/8", 5);
            combo.addItem("1/8T", 6);
            combo.addItem("1/16", 7);

            btn.setButtonText("SYNC");
            btn.onClick = [this]
                {
                    const int index = btn.getToggleState() ? remembered : 0;
                    param.beginChangeGesture();
                    param.setValueNotifyingHost((float)index / (float)juce::jmax(1, numChoices - 1));
                    param.endChangeGesture();
                    combo.setEnabled(btn.getToggleState());
                };
            combo.onChange = [this]
                {
                    const int idx = combo.getSelectedItemIndex();
                    if (idx > 0)
                    {
                        remembered = idx;
                        if (!btn.getToggleState())
                            btn.setToggleState(true, juce::dontSendNotification);
                    }
                };

            attach.sendInitialUpdate();
            refresh();
        }

        void resized() override
        {
            auto b = getLocalBounds();
            btn.setBounds(b.removeFromLeft(66).reduced(0, 1));
            combo.setBounds(b);
        }

        void refresh()
        {
            const int idx = juce::roundToInt(param.getValue() * (float)juce::jmax(1, numChoices - 1));
            const bool synced = idx > 0;
            if (synced)
                remembered = idx;
            btn.setToggleState(synced, juce::dontSendNotification);
            combo.setSelectedItemIndex(idx, juce::dontSendNotification);
            combo.setEnabled(synced);
        }

        juce::RangedAudioParameter& param;
        int numChoices = 7;
        int remembered = 3;
        juce::ToggleButton btn;
        juce::ComboBox combo;
        juce::ParameterAttachment attach;
    };

    // Two-state switch bound to the RATIO/FIXED choice parameter
    struct ModeSwitch : juce::Component
    {
        ModeSwitch(juce::AudioProcessorValueTreeState& s, const juce::String& paramID)
            : param(*s.getParameter(paramID)),
            attach(param, [this](float) { refresh(); }, nullptr)
        {
            btn.setButtonText("RATIO");
            btn.onClick = [this]
                {
                    param.beginChangeGesture();
                    param.setValueNotifyingHost(btn.getToggleState() ? 1.0f : 0.0f);
                    param.endChangeGesture();
                };
            addAndMakeVisible(btn);
            attach.sendInitialUpdate();
        }

        void resized() override { btn.setBounds(getLocalBounds()); }

        void refresh()
        {
            const bool fixed = param.getValue() > 0.5f;
            btn.setToggleState(fixed, juce::dontSendNotification);
            btn.setButtonText(fixed ? "FIXED" : "RATIO");
        }

        juce::RangedAudioParameter& param;
        juce::ToggleButton btn;
        juce::ParameterAttachment attach;
    };

    // LED with inverted semantics: lit = effect active, dark = bypassed
    struct BypassLed : juce::ToggleButton
    {
        BypassLed(juce::AudioProcessorValueTreeState& s, const juce::String& paramID)
            : param(*s.getParameter(paramID)),
            attach(param, [this](float) { refresh(); }, nullptr)
        {
            onClick = [this]
                {
                    param.beginChangeGesture();
                    param.setValueNotifyingHost(getToggleState() ? 0.0f : 1.0f);
                    param.endChangeGesture();
                };
            attach.sendInitialUpdate();
        }

        void refresh() { setToggleState(param.getValue() < 0.5f, juce::dontSendNotification); }

        juce::RangedAudioParameter& param;
        juce::ParameterAttachment attach;
    };

    // Segmented LED meter
    struct LedMeter : juce::Component
    {
        explicit LedMeter(std::atomic<float>* source, bool isHorizontal = false)
            : src(source), horizontal(isHorizontal) {
        }

        void refresh()
        {
            const float v = src != nullptr ? src->load(std::memory_order_relaxed) : 0.0f;
            level = juce::jmax(v, level * 0.86f);
            repaint();
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            const int n = horizontal ? 24 : 10;
            const int lit = juce::roundToInt(juce::jlimit(0.0f, 1.0f, level) * (float)n);

            for (int i = 0; i < n; ++i)
            {
                const bool on = i < lit;
                g.setColour(on ? Theme::c(i >= n - 3 ? Theme::accentHot : Theme::accent)
                    : Theme::c(Theme::grid));
                if (horizontal)
                {
                    const float segW = b.getWidth() / (float)n;
                    g.fillRoundedRectangle(b.getX() + (float)i * segW, b.getY(), segW - 1.5f, b.getHeight(), 1.5f);
                }
                else
                {
                    const float segH = b.getHeight() / (float)n;
                    g.fillRoundedRectangle(b.getX(), b.getBottom() - (float)(i + 1) * segH,
                        b.getWidth(), segH - 1.5f, 1.0f);
                }
            }
        }

        std::atomic<float>* src;
        bool horizontal;
        float level = 0.0f;
    };
}