#pragma once
#include <JuceHeader.h>
#include "../Parameters/ParameterIDs.h"
#include "SharedWidgets.h"

namespace p64
{
    // HEAT SHIELD: seven fixed FX slots as hexagon tiles, serpentine signal order.
    class EffectRack : public Panel
    {
    public:
        explicit EffectRack(juce::AudioProcessorValueTreeState& s);
        void resized() override;
        void paint(juce::Graphics&) override;

    private:
        struct Def
        {
            const char* id;
            const char* name;
            const char* group;
            std::vector<std::pair<const char*, const char*>> knobs;
            const char* comboId;
            bool syncToggle;
            std::vector<const char*> comboItems;
        };

        static const std::vector<Def>& defs();

        struct Tile : juce::Component
        {
            Tile(juce::AudioProcessorValueTreeState& s, const Def& d, int tileNumber)
                : name(d.name), group(d.group),
                num(juce::String(tileNumber + 1).paddedLeft('0', 2)),
                bypass(s, pid::fx(d.id, "bypass"))
            {
                bypass.setButtonText({});
                addAndMakeVisible(bypass);
            }

            void paint(juce::Graphics& g) override
            {
                const auto b = getLocalBounds().toFloat().reduced(2.0f);
                const auto c = b.getCentre();
                const float rx = b.getWidth() * 0.48f, ry = b.getHeight() * 0.50f;

                juce::Path hex;
                for (int i = 0; i <= 6; ++i)
                {
                    const float a = -juce::MathConstants<float>::halfPi
                        + (float)i / 6.0f * juce::MathConstants<float>::twoPi;
                    const auto p = juce::Point<float>(c.x + std::cos(a) * rx, c.y + std::sin(a) * ry);
                    if (i == 0) hex.startNewSubPath(p); else hex.lineTo(p);
                }

                g.setColour(selected ? Theme::c(Theme::panel).brighter(0.10f) : Theme::c(Theme::panelDeep));
                g.fillPath(hex);

                if (selected)
                {
                    g.setColour(Theme::c(Theme::accent).withAlpha(0.20f));
                    g.strokePath(hex, juce::PathStrokeType(7.0f));
                    g.setColour(Theme::c(Theme::accent));
                    g.strokePath(hex, juce::PathStrokeType(2.0f));
                }
                else
                {
                    g.setColour(Theme::c(Theme::grid));
                    g.strokePath(hex, juce::PathStrokeType(1.2f));
                }

                g.setColour(Theme::c(Theme::textDim).withAlpha(0.85f));
                g.setFont(Theme::font(12.0f));
                g.drawText(num, getLocalBounds().reduced(18, 8), juce::Justification::topLeft);

                g.setColour(bypass.getToggleState() ? Theme::c(Theme::textDim) : Theme::c(Theme::text));
                g.setFont(Theme::font(19.0f));
                g.drawText(name, getLocalBounds().withTrimmedTop(26).withTrimmedBottom(18),
                    juce::Justification::centred);
            }

            void resized() override
            {
                const auto b = getLocalBounds();
                bypass.setBounds(b.getCentreX() - 11, b.getBottom() - 30, 22, 18);
            }

            void mouseUp(const juce::MouseEvent&) override { if (onSelect) onSelect(); }

            juce::String name, group, num;
            bool selected = false;
            std::function<void()> onSelect;
            BypassLed bypass;
        };

        void setSelected(int i);
        void setGroupFilter(const char* g);

        juce::AudioProcessorValueTreeState& apvts;
        std::vector<std::unique_ptr<Tile>> tiles;
        std::array<std::vector<std::unique_ptr<Rotary>>, 7> stripKnobs;
        std::unique_ptr<SyncToggle> delaySync;
        juce::Label stripTitle;
        juce::ComboBox stripCombo;
        std::unique_ptr<juce::ComboBoxParameterAttachment> comboAttach;
        int activeComboSlot = -1;
        int selected = 0;

        juce::TextButton chipAll{ "ALL" }, chipShape{ "SHAPE" }, chipMod{ "MOD" }, chipSpace{ "SPACE" };
    };
}