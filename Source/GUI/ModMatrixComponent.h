#pragma once
#include <JuceHeader.h>
#include "../Parameters/ParameterIDs.h"
#include "SharedWidgets.h"

namespace p64
{
    // One matrix cell. Interaction:
    //   - plain click:  toggles. A cell that is off switches ON with the level
    //     jumping to the clicked side (right half = +75 %, left half = -75 %).
    //     Clicking the side the cell currently sits on switches it OFF; clicking
    //     the opposite side makes the level jump there.
    //   - drag:         continuous left/right level adjustment (shift = fine).
    //   - double click: reset to default (off).
    // Positive depth = solid bar, negative = hatched bar, self-feedback cells
    // get a dashed "FB" frame.
    class MatrixCell : public juce::Component
    {
    public:
        MatrixCell(juce::AudioProcessorValueTreeState& s, const juce::String& paramID, bool isFeedback)
            : apvts(s), id(paramID), feedback(isFeedback),
            attach(*s.getParameter(paramID), [this](float)
                {
                    value = apvts.getParameter(id)->getValue();
                    repaint();
                }, nullptr)
        {
        }

        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        void mouseDoubleClick(const juce::MouseEvent&) override
        {
            setNormalised(apvts.getParameter(id)->getDefaultValue());
        }

    private:
        void setNormalised(float v)
        {
            auto* p = apvts.getParameter(id);
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, v));
        }

        juce::AudioProcessorValueTreeState& apvts;
        juce::String id;
        bool feedback;
        juce::ParameterAttachment attach;
        float value = 0.5f;      // normalised 0..1, 0.5 == zero depth
        float dragStart = 0.5f;
        bool  dragMoved = false; // click (no move) toggles, drag adjusts
        float clickX = 0.0f;     // clicked half (left/right) for the jump logic
    };

    // The 4x4 matrix. Rows = SOURCE (S1..S4), columns = DEST (D1..D4).
    // The OUT column on the right holds the per-operator output level, which
    // makes the implicit carrier/modulator roles visible.
    class ModMatrixComponent : public Panel
    {
    public:
        explicit ModMatrixComponent(juce::AudioProcessorValueTreeState& s);
        void resized() override;

    private:
        juce::AudioProcessorValueTreeState& apvts;
        juce::Label colHeads[4], rowHeads[4], outHead;
        std::vector<std::unique_ptr<MatrixCell>> cells;   // index = src*4 + dst
        juce::Slider outSliders[4];
        std::vector<std::unique_ptr<juce::SliderParameterAttachment>> outAttach;
    };
}