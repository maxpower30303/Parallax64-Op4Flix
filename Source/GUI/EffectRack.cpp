#include "EffectRack.h"
#include <cmath>

namespace p64
{
    const std::vector<EffectRack::Def>& EffectRack::defs()
    {
        static const std::vector<Def> d =
        {
            { "dist",   "DIST",   "SHAPE",      { { "drive", "DRIVE" }, { "tone", "TONE" }, { "mix", "MIX" } }, "type", false, { "TANH", "FOLD", "DIODE" } },
            { "crush",  "CRUSH",  "SHAPE",      { { "bits", "BITS" }, { "div", "HOLD" }, { "mix", "MIX" } }, nullptr, false, {} },
            { "phaser", "PHASER", "MODULATION", { { "rate", "RATE" }, { "depth", "DEPTH" }, { "fb", "FB" }, { "mix", "MIX" } }, nullptr, false, {} },
            { "chorus", "CHORUS", "MODULATION", { { "rate", "RATE" }, { "depth", "DEPTH" }, { "spread", "SPREAD" }, { "mix", "MIX" } }, nullptr, false, {} },
            { "eq",     "EQ",     "SHAPE",      { { "low", "LOW" }, { "mid", "PEAK" }, { "midFreq", "PEAK FREQ" }, { "high", "HIGH" } }, nullptr, false, {} },
            { "delay",  "DELAY",  "SPACE",      { { "time", "TIME" }, { "fb", "FB" }, { "mix", "MIX" } }, nullptr, true, {} },
            { "reverb", "REVERB", "SPACE",      { { "size", "SIZE" }, { "damp", "DAMP" }, { "width", "WIDTH" }, { "mix", "MIX" } }, nullptr, false, {} },
        };
        return d;
    }

    EffectRack::EffectRack(juce::AudioProcessorValueTreeState& s)
        : Panel("HEAT SHIELD  -  CLICK A TILE TO EDIT ITS PARAMETERS BELOW  -  LED = BYPASS"), apvts(s)
    {
        for (int i = 0; i < 7; ++i)
        {
            const auto& d = defs()[(size_t)i];
            auto t = std::make_unique<Tile>(s, d, i);
            addAndMakeVisible(*t);
            t->onSelect = [this, i] { setSelected(i); };
            tiles.push_back(std::move(t));

            for (auto& [leaf, labelText] : d.knobs)
            {
                auto k = std::make_unique<Rotary>(s, pid::fx(d.id, leaf), labelText, true);
                addAndMakeVisible(*k);
                k->setVisible(false);
                stripKnobs[(size_t)i].push_back(std::move(k));
            }
        }

        stripTitle.setColour(juce::Label::textColourId, Theme::c(Theme::text));
        stripTitle.setFont(Theme::font(14.0f));
        addAndMakeVisible(stripTitle);

        addAndMakeVisible(stripCombo);
        stripCombo.setVisible(false);

        for (auto* chip : { &chipAll, &chipShape, &chipMod, &chipSpace })
        {
            chip->setClickingTogglesState(true);
            chip->setRadioGroupId(77);
            addAndMakeVisible(chip);
        }
        chipAll.setToggleState(true, juce::dontSendNotification);
        chipAll.onClick = [this] { setGroupFilter(nullptr); };
        chipShape.onClick = [this] { setGroupFilter("SHAPE"); };
        chipMod.onClick = [this] { setGroupFilter("MODULATION"); };
        chipSpace.onClick = [this] { setGroupFilter("SPACE"); };

        setSelected(0);
    }

    void EffectRack::paint(juce::Graphics& g)
    {
        Panel::paint(g);
        if (tiles.empty() || tiles[0]->getBounds().isEmpty())
            return;

        juce::Path flow;
        juce::Point<float> prev;
        for (int i = 0; i < 7; ++i)
        {
            const auto c = tiles[(size_t)i]->getBounds().getCentre().toFloat();
            if (i == 0) flow.startNewSubPath(c);
            else
            {
                flow.lineTo(c.x, prev.y);
                flow.lineTo(c);
            }
            prev = c;
        }
        g.setColour(Theme::c(Theme::gold).withAlpha(0.22f));
        g.strokePath(flow, juce::PathStrokeType(1.0f));
    }

    void EffectRack::setGroupFilter(const char* g)
    {
        for (auto& t : tiles)
            t->setVisible(g == nullptr || t->group == g);
    }

    void EffectRack::setSelected(int i)
    {
        selected = i;
        for (int t = 0; t < 7; ++t)
        {
            tiles[(size_t)t]->selected = (t == i);
            tiles[(size_t)t]->repaint();   // HIGHLIGHT FIX: tiles must repaint or
            // the selection ring visually sticks
        }

        for (int s = 0; s < 7; ++s)
            for (auto& k : stripKnobs[(size_t)s])
                k->setVisible(s == i);

        const auto& d = defs()[(size_t)i];
        delaySync.reset();
        stripCombo.setVisible(false);
        comboAttach.reset();

        if (d.syncToggle)
        {
            delaySync = std::make_unique<SyncToggle>(apvts, pid::fx(d.id, "sync"));
            addAndMakeVisible(*delaySync);
        }
        else if (d.comboId != nullptr)
        {
            stripCombo.setVisible(true);
            activeComboSlot = i;
            stripCombo.clear(juce::dontSendNotification);
            int item = 1;
            for (auto* it : d.comboItems)
                stripCombo.addItem(it, item++);
            comboAttach = std::make_unique<juce::ComboBoxParameterAttachment>(
                *apvts.getParameter(pid::fx(d.id, d.comboId)), stripCombo, nullptr);
        }

        stripTitle.setText(juce::String(i + 1) + " - " + d.name
            + "  -  PARAMETERS", juce::dontSendNotification);

        // newly visible knobs need fresh bounds
        resized();
    }

    void EffectRack::resized()
    {
        auto area = getLocalBounds().reduced(8).withTrimmedTop(30);
        const int chipH = 26, stripH = 132;

        auto hexArea = area.removeFromTop(juce::jmax(210, area.getHeight() - chipH - stripH - 20));
        auto chipRow = area.removeFromTop(chipH);
        area.removeFromTop(10);
        auto strip = area.removeFromTop(stripH);

        chipAll.setBounds(chipRow.removeFromLeft(72).reduced(0, 1));
        chipShape.setBounds(chipRow.removeFromLeft(100).reduced(0, 1));
        chipMod.setBounds(chipRow.removeFromLeft(84).reduced(0, 1));
        chipSpace.setBounds(chipRow.removeFromLeft(100).reduced(0, 1));

        // hexagon tiles, cleanly separated (no overlap): gap between rows too
        const int tw = 286, th = 144, gapX = 18, gapY = 20;
        const int row1x = hexArea.getX() + juce::jmax(0, (hexArea.getWidth() - (4 * tw + 3 * gapX)) / 2);
        const int row2x = hexArea.getX() + juce::jmax(0, (hexArea.getWidth() - (3 * tw + 2 * gapX)) / 2) + (tw + gapX) / 2;
        const int row1y = hexArea.getY() + 6;
        const int row2y = row1y + th + gapY;

        for (int i = 0; i < 7; ++i)
        {
            const bool top = i < 4;
            tiles[(size_t)i]->setBounds(top ? row1x + i * (tw + gapX) : row2x + (i - 4) * (tw + gapX),
                top ? row1y : row2y, tw, th);
        }

        stripTitle.setBounds(strip.removeFromTop(22));
        const auto& knobs = stripKnobs[(size_t)selected];
        if (!knobs.empty())
        {
            auto knobArea = strip.reduced(0, 4);
            if (delaySync != nullptr)
                delaySync->setBounds(knobArea.removeFromRight(190).withSizeKeepingCentre(186, 26));
            else if (stripCombo.isVisible())
                stripCombo.setBounds(knobArea.removeFromRight(190).withSizeKeepingCentre(186, 24));
            const int kw = knobArea.getWidth() / (int)knobs.size();
            for (int k = 0; k < (int)knobs.size(); ++k)
                knobs[(size_t)k]->setBounds(knobArea.getX() + k * kw, knobArea.getY(), kw, knobArea.getHeight());
        }
    }
}