#include "PluginEditor.h"
#include <cmath>

namespace p64
{
    Parallax64Op4FlixAudioProcessorEditor::Parallax64Op4FlixAudioProcessorEditor(Parallax64Op4FlixAudioProcessor& p)
        : AudioProcessorEditor(p), processor(p), apvts(p.apvts),
        matrix(apvts),
        core(apvts),
        opPanels{ { { apvts, 0, &p.engine.shared.opOut[0] },
                     { apvts, 1, &p.engine.shared.opOut[1] },
                     { apvts, 2, &p.engine.shared.opOut[2] },
                     { apvts, 3, &p.engine.shared.opOut[3] } } },
        modPanel(apvts, &p.engine.shared.lfoUi[0], &p.engine.shared.lfoUi[1]),
        envPanel(apvts),
        rack(apvts),
        tubesPanel(apvts, &p.uiPeak),
        master(apvts, &p.uiPeak, &p.uiCpu)
    {
        setLookAndFeel(&laf);

        addAndMakeVisible(canvas);
        canvas.addAndMakeVisible(background);

#if P64_HAS_LOGO
        // brand logo image replaces the text title (kept aspect, left aligned)
        if (BinaryData::P64Op4Flix_png != nullptr && BinaryData::P64Op4Flix_pngSize > 0)
        {
            logo.setImage(juce::ImageCache::getFromMemory(
                BinaryData::P64Op4Flix_png, (int)BinaryData::P64Op4Flix_pngSize));
            logo.setImagePlacement(juce::RectanglePlacement(
                juce::RectanglePlacement::xLeft
                | juce::RectanglePlacement::yMid
                | juce::RectanglePlacement::onlyReduceInSize));
            canvas.addAndMakeVisible(logo);
        }
        else
        {
            titleLabel.setVisible(true);
        }
#endif
        // text fallback (also used when the logo file was not embedded)
        titleLabel.setText("PARALLAX64 // OP4FLIX", juce::dontSendNotification);
        titleLabel.setFont(Theme::font(26.0f));
        titleLabel.setColour(juce::Label::textColourId, Theme::c(Theme::accent));
        canvas.addAndMakeVisible(titleLabel);

        for (auto* tab : { &tabEngine, &tabMod, &tabEnv, &tabEffects, &tabTubes })
        {
            tab->setClickingTogglesState(true);
            tab->setRadioGroupId(11);
            canvas.addAndMakeVisible(tab);
        }
        tabEngine.setToggleState(true, juce::dontSendNotification);
        tabEngine.onClick = [this] { setPage(Page::Engine); };
        tabMod.onClick = [this] { setPage(Page::Mod); };
        tabEnv.onClick = [this] { setPage(Page::Env); };
        tabEffects.onClick = [this] { setPage(Page::Effects); };
        tabTubes.onClick = [this] { setPage(Page::Tubes); };

        for (auto* led : { &voicesLed, &limiterLed })
        {
            led->setInterceptsMouseClicks(false, false);
            canvas.addAndMakeVisible(led);
        }

        voicesLabel.setFont(Theme::font(14.0f));
        voicesLabel.setColour(juce::Label::textColourId, Theme::c(Theme::textDim));
        voicesLabel.setText("VOICES 0/8", juce::dontSendNotification);
        canvas.addAndMakeVisible(voicesLabel);

        limiterLabel.setFont(Theme::font(14.0f));
        limiterLabel.setColour(juce::Label::textColourId, Theme::c(Theme::textDim));
        limiterLabel.setText("LIMITER", juce::dontSendNotification);
        canvas.addAndMakeVisible(limiterLabel);

        initButton.onClick = [this]
            {
                Presets::apply(apvts, 0);
                presetBox.setSelectedId(1, juce::dontSendNotification);
                core.refitFromParams();
            };
        canvas.addAndMakeVisible(initButton);

        // previous / next preset (wraps around, includes the user presets)
        auto stepPreset = [this](int dir)
            {
                const int n = presetBox.getNumItems();
                if (n <= 0)
                    return;
                const int cur = juce::jmax(1, presetBox.getSelectedId());
                const int next = ((cur - 1 + dir + n) % n) + 1;
                presetBox.setSelectedId(next, juce::sendNotificationSync);   // loads the preset
            };
        presetPrev.onClick = [stepPreset] { stepPreset(-1); };
        presetNext.onClick = [stepPreset] { stepPreset(1); };
        canvas.addAndMakeVisible(presetPrev);
        canvas.addAndMakeVisible(presetNext);

        logoHit.onClick = []
            {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::NoIcon, "LICENSE",
                    "Brand:   Parallax64\n"
                    "Maker:   Flix\n"
                    "Product: Parallax64 // Op4Flix  v" JucePlugin_VersionString "\n\n"
                    "License: GNU AGPL v3 or later\n"
                    "(c) 2026 Flix / Parallax64\n\n"
                    "Free software: you may use, study, modify and share it\n"
                    "under the AGPL; the complete source is available below.\n"
                    "Built with JUCE (AGPLv3).\n"
                    "Font: IBM Plex Mono (SIL OFL 1.1).\n"
                    "Provided \"as is\", without warranty of any kind.\n\n"
                    "Source: github.com/maxpower30303/Parallax64-Op4Flix");
            };
        canvas.addAndMakeVisible(logoHit);   // added last so it sits on top of logo/title

        aboutButton.onClick = [this]
            {
                auto* aw = new juce::AlertWindow("ABOUT",
                    "PARALLAX64 // OP4FLIX   v" JucePlugin_VersionString "\n\n"
                    "4-Operator FM synthesizer with a free 4x4 modulation\n"
                    "matrix, Solar System performance view, filter,\n"
                    "2 LFOs, 8-step arpeggiator, tube warmth stage\n"
                    "and MIDI learn.\n\n"
                    "(c) 2026 Flix / Parallax64. AGPLv3 (click the logo).\n\n"
                    "This software was created with AI assistance (architecture,\n"
                    "DSP and GUI). Concept, sound design and final product:\n"
                    "Flix.\n\n"
                    "FREE LICENCE: Permission is granted to use, copy, modify\n"
                    "and distribute this software for private and commercial\n"
                    "purposes, provided this notice is included. THE SOFTWARE\n"
                    "IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND,\n"
                    "EXPRESS OR IMPLIED.\n\n"
                    "Built with JUCE. Font: IBM Plex Mono (SIL OFL).",
                    juce::MessageBoxIconType::NoIcon);
                aw->setLookAndFeel(&laf);
                aw->addButton("OK", 0, juce::KeyPress(juce::KeyPress::escapeKey));
                aw->enterModalState(true,
                    juce::ModalCallbackFunction::create([aw](int)
                        {
                            aw->setLookAndFeel(nullptr);
                        }),
                    true);
            };
        canvas.addAndMakeVisible(aboutButton);

        saveButton.onClick = [this]
            {
                auto* aw = new juce::AlertWindow("SAVE PATCH",
                    "Patch name (empty = auto):",
                    juce::MessageBoxIconType::NoIcon);
                aw->addTextEditor("name", Presets::nextFreeUserName(), "name");
                aw->addButton("SAVE", 1, juce::KeyPress(juce::KeyPress::returnKey));
                aw->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
                aw->enterModalState(true,
                    juce::ModalCallbackFunction::create([this, aw](int result)
                        {
                            if (result == 1)
                            {
                                auto name = Presets::sanitizeName(aw->getTextEditor("name")->getText());
                                if (name.isEmpty())
                                    name = Presets::nextFreeUserName();
                                Presets::saveUserPreset(apvts, name);
                                refreshPresetList();

                                const int f = (int)Presets::factory().size();
                                for (int u = 0; u < (int)userPresets.size(); ++u)
                                    if (userPresets[(size_t)u].first == name)
                                        presetBox.setSelectedId(f + 1 + u, juce::dontSendNotification);
                            }
                        }),
                    true);
            };
        canvas.addAndMakeVisible(saveButton);

        for (size_t i = 0; i < Presets::factory().size(); ++i)
            presetBox.addItem(Presets::factory()[i].name, (int)i + 1);
        refreshPresetList();
        presetBox.setSelectedId(1, juce::dontSendNotification);
        presetBox.onChange = [this]
            {
                const int id = presetBox.getSelectedId();
                if (id <= 0)
                    return;
                const int f = (int)Presets::factory().size();
                if (id <= f)
                {
                    Presets::apply(apvts, id - 1);
                    core.refitFromParams();
                    return;
                }
                const int u = id - f - 1;
                if (u >= 0 && u < (int)userPresets.size())
                {
                    if (Presets::loadUserPreset(apvts, userPresets[(size_t)u].second))
                        core.restoreOrLoad();
                }
            };
        canvas.addAndMakeVisible(presetBox);

        coreTitle.setText("SOLAR SYSTEM  -  DRAG PLANETS: RADIUS = LEVEL, DISTANCE = MOD DEPTH",
            juce::dontSendNotification);
        coreTitle.setJustificationType(juce::Justification::centred);
        coreTitle.setFont(Theme::font(13.0f));
        coreTitle.setColour(juce::Label::textColourId, Theme::c(Theme::textDim));
        canvas.addAndMakeVisible(coreTitle);

        canvas.addAndMakeVisible(matrix);
        canvas.addAndMakeVisible(core);
        for (auto& op : opPanels)
            canvas.addAndMakeVisible(op);
        canvas.addAndMakeVisible(modPanel);
        canvas.addAndMakeVisible(envPanel);
        canvas.addAndMakeVisible(rack);
        canvas.addAndMakeVisible(tubesPanel);
        canvas.addAndMakeVisible(master);

        MidiLearn::requestLearn = [this](const juce::String& id) { processor.startLearn(id); };
        MidiLearn::requestUnlearn = [this](const juce::String& id) { processor.unlearnParam(id); };

        setResizeLimits((int)(designW * 0.75f), (int)(designH * 0.75f),
            (int)(designW * 1.5f), (int)(designH * 1.5f));
        setSize(designW, designH);
        // raw parameter pointers for the 30 Hz activity read (no string building per tick)
        for (int i = 0; i < 16; ++i)
            actParams[(size_t)i] = apvts.getRawParameterValue(pid::matrix(i / 4, i % 4));
        for (int o = 0; o < 4; ++o)
            actParams[(size_t)(16 + o)] = apvts.getRawParameterValue(pid::op(o, "level"));

        startTimerHz(30);
        setPage(Page::Engine);
    }

    Parallax64Op4FlixAudioProcessorEditor::~Parallax64Op4FlixAudioProcessorEditor()
    {
        stopTimer();
        processor.cancelLearn();
        MidiLearn::requestLearn = nullptr;
        MidiLearn::requestUnlearn = nullptr;
        setLookAndFeel(nullptr);
    }

    void Parallax64Op4FlixAudioProcessorEditor::paint(juce::Graphics& g)
    {
        g.fillAll(Theme::c(Theme::bg));
    }

    void Parallax64Op4FlixAudioProcessorEditor::refreshPresetList()
    {
        presetBox.clear(juce::dontSendNotification);
        for (size_t i = 0; i < Presets::factory().size(); ++i)
            presetBox.addItem(Presets::factory()[i].name, (int)i + 1);

        userPresets = Presets::listUserPresets();
        if (!userPresets.empty())
        {
            presetBox.addSeparator();
            const int f = (int)Presets::factory().size();
            for (int u = 0; u < (int)userPresets.size(); ++u)
                presetBox.addItem("USER: " + userPresets[(size_t)u].first, f + 1 + u);
        }
    }

    void Parallax64Op4FlixAudioProcessorEditor::setPage(Page p)
    {
        page = p;
        tabEngine.setToggleState(p == Page::Engine, juce::dontSendNotification);
        tabMod.setToggleState(p == Page::Mod, juce::dontSendNotification);
        tabEnv.setToggleState(p == Page::Env, juce::dontSendNotification);
        tabEffects.setToggleState(p == Page::Effects, juce::dontSendNotification);
        tabTubes.setToggleState(p == Page::Tubes, juce::dontSendNotification);

        const bool engine = p == Page::Engine;
        matrix.setVisible(engine);
        core.setVisible(engine);
        coreTitle.setVisible(engine);
        for (auto& op : opPanels)
            op.setVisible(engine);
        modPanel.setVisible(p == Page::Mod);
        envPanel.setVisible(p == Page::Env);
        rack.setVisible(p == Page::Effects);
        tubesPanel.setVisible(p == Page::Tubes);
        resized();
    }

    void Parallax64Op4FlixAudioProcessorEditor::resized()
    {
        const float s = juce::jmin((float)getWidth() / (float)designW,
            (float)getHeight() / (float)designH);
        const float cw = (float)designW * s;
        const float ch = (float)designH * s;

        canvas.setBounds((int)((float)getWidth() * 0.5f - cw * 0.5f),
            (int)((float)getHeight() * 0.5f - ch * 0.5f),
            (int)cw, (int)ch);
        canvas.setTransform(juce::AffineTransform::scale(s));

        background.setBounds(0, 0, designW, designH);

#if P64_HAS_LOGO
        logo.setBounds(14, 6, 400, 38);
        titleLabel.setVisible(logo.getImage().isNull());
#endif
        titleLabel.setBounds(14, 10, 300, 30);
        logoHit.setBounds(14, 6, 400, 38);
        logoHit.toFront(false);

        tabEngine.setBounds(424, 14, 92, 24);
        tabMod.setBounds(522, 14, 68, 24);
        tabEnv.setBounds(596, 14, 68, 24);
        tabEffects.setBounds(670, 14, 100, 24);
        tabTubes.setBounds(776, 14, 74, 24);
        voicesLed.setBounds(864, 19, 13, 13);
        voicesLabel.setBounds(880, 14, 90, 22);
        limiterLed.setBounds(974, 19, 13, 13);
        limiterLabel.setBounds(990, 14, 66, 22);
        aboutButton.setBounds(1062, 14, 50, 24);
        initButton.setBounds(1116, 14, 42, 24);
        saveButton.setBounds(1162, 14, 42, 24);
        presetPrev.setBounds(1208, 14, 22, 24);
        presetBox.setBounds(1234, 14, 128, 24);
        presetNext.setBounds(1366, 14, 22, 24);

        if (page == Page::Engine)
        {
            matrix.setBounds(12, 44, 430, 560);
            coreTitle.setBounds(454, 46, 372, 16);
            core.setBounds(454, 64, 372, 540);
            for (int i = 0; i < 4; ++i)
                opPanels[(size_t)i].setBounds(838, 44 + i * 141, 550, 133);
        }
        else if (page == Page::Mod)
        {
            modPanel.setBounds(12, 44, 1376, 560);
        }
        else if (page == Page::Env)
        {
            envPanel.setBounds(12, 44, 1376, 560);
        }
        else if (page == Page::Effects)
        {
            rack.setBounds(12, 44, 1376, 560);
        }
        else
        {
            tubesPanel.setBounds(12, 44, 1376, 560);
        }

        master.setBounds(12, 612, 1376, 176);
    }

    void Parallax64Op4FlixAudioProcessorEditor::timerCallback()
    {
        // MIDI LEARN: the audio thread only captures the CC number (learnCC) and never
        // touches the parameter map itself - completing the mapping happens here, on the
        // message thread, once a CC has come in since startLearn() was called.
        processor.completeLearnIfPending();

        const float peak = processor.uiPeak.load(std::memory_order_relaxed);
        const int nf = processor.engine.shared.noteFlash.load(std::memory_order_relaxed);
        const int delta = nf - lastNoteFlash;
        lastNoteFlash = nf;

        float act = 0.0f;
        for (int i = 0; i < 16; ++i)
            act += std::abs(actParams[(size_t)i]->load(std::memory_order_relaxed));
        for (int o = 0; o < 4; ++o)
            act += actParams[(size_t)(16 + o)]->load(std::memory_order_relaxed);
        act = juce::jlimit(0.0f, 1.0f, act * 0.06f);

        core.frame(peak, act, delta);

        const int voices = processor.engine.shared.activeVoices.load(std::memory_order_relaxed);
        voicesLabel.setText("VOICES " + juce::String(voices) + "/8", juce::dontSendNotification);
        voicesLed.setToggleState(voices > 0, juce::dontSendNotification);

        // LED = the master limiter is actually reducing gain (with a short hold)
        limiterHold = juce::jmax(processor.uiLimiter.load(std::memory_order_relaxed) > 0.1f ? 1.0f : 0.0f,
            limiterHold * 0.9f);
        limiterLed.setToggleState(limiterHold > 0.05f, juce::dontSendNotification);

        if (page == Page::Engine)
            for (auto& op : opPanels)
                op.refreshMeter();
        if (page == Page::Mod)
            modPanel.refresh();
        if (page == Page::Tubes)
            tubesPanel.refresh();
        master.peakMeter.refresh();
        master.cpu.refresh();
    }
}