#include "ModMatrixComponent.h"

namespace p64
{
    ModMatrixComponent::ModMatrixComponent(juce::AudioProcessorValueTreeState& s)
        : Panel("MOD MATRIX  -  ROW=SRC  COL=DST  -  CLICK=ON/OFF+SIDEJUMP  -  DRAG=LEVEL  -  SHIFT=FINE"),
        apvts(s)
    {
        for (int i = 0; i < 4; ++i)
        {
            colHeads[i].setText("D" + juce::String(i + 1), juce::dontSendNotification);
            rowHeads[i].setText("S" + juce::String(i + 1), juce::dontSendNotification);
            for (auto* l : { &colHeads[i], &rowHeads[i] })
            {
                l->setFont(Theme::font(15.0f));
                l->setColour(juce::Label::textColourId, Theme::c(Theme::text));
                l->setJustificationType(juce::Justification::centred);
                addAndMakeVisible(l);
            }

            outSliders[i].setSliderStyle(juce::Slider::LinearVertical);
            outSliders[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            addAndMakeVisible(outSliders[i]);
            outAttach.push_back(std::make_unique<juce::SliderParameterAttachment>(
                *apvts.getParameter(pid::op(i, "level")), outSliders[i], nullptr));
        }

        outHead.setText("OUT", juce::dontSendNotification);
        outHead.setFont(Theme::font(13.0f));
        outHead.setColour(juce::Label::textColourId, Theme::c(Theme::text));
        outHead.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(outHead);

        for (int src = 0; src < 4; ++src)
            for (int dst = 0; dst < 4; ++dst)
            {
                cells.push_back(std::make_unique<MatrixCell>(apvts, pid::matrix(src, dst), src == dst));
                addAndMakeVisible(*cells.back());
            }
    }

    void ModMatrixComponent::resized()
    {
        auto area = getLocalBounds().reduced(8).withTrimmedTop(30);
        const int headH = 20, headW = 24, outW = 34, gap = 4;

        auto gridArea = area.withTrimmedLeft(headW + gap)
            .withTrimmedTop(headH + gap)
            .withTrimmedRight(outW + gap);
        const float cw = (float)gridArea.getWidth() / 4.0f;
        const float ch = (float)gridArea.getHeight() / 4.0f;

        for (int i = 0; i < 4; ++i)
        {
            colHeads[i].setBounds(gridArea.getX() + (int)(cw * (float)i), area.getY(), (int)cw, headH);
            rowHeads[i].setBounds(area.getX(), gridArea.getY() + (int)(ch * (float)i), headW, (int)ch);
            outSliders[i].setBounds(area.getRight() - outW,
                gridArea.getY() + (int)(ch * (float)i) + 4,
                outW, (int)ch - 8);
        }
        outHead.setBounds(area.getRight() - outW, area.getY(), outW, headH);

        for (int src = 0; src < 4; ++src)
            for (int dst = 0; dst < 4; ++dst)
                cells[(size_t)(src * 4 + dst)]->setBounds(
                    gridArea.getX() + (int)(cw * (float)dst),
                    gridArea.getY() + (int)(ch * (float)src),
                    (int)cw - gap, (int)ch - gap);
    }

    //==============================================================================
    // MatrixCell painting
    //==============================================================================
    void MatrixCell::paint(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        const float midX = b.getCentreX();
        const float v = (value - 0.5f) * 2.0f;   // -1..1

        g.setColour(feedback ? juce::Colour(0xff0e0c08) : juce::Colour(0xff0b0a08));
        g.fillRoundedRectangle(b, 3.0f);

        // zero axis: fills grow horizontally from the centre
        g.setColour(Theme::c(Theme::grid));
        g.fillRect(midX - 0.5f, b.getY(), 1.0f, b.getHeight());

        if (std::abs(v) > 0.005f)
        {
            const float fillW = std::abs(v) * b.getWidth() * 0.5f;
            const auto fill = juce::Rectangle<float>(v > 0.0f ? midX : midX - fillW,
                b.getY() + 2.0f, fillW, b.getHeight() - 4.0f);
            if (v > 0.0f)
            {
                g.setColour(Theme::c(Theme::accent).withAlpha(0.8f));
                g.fillRoundedRectangle(fill, 2.0f);
            }
            else
            {
                g.setColour(Theme::c(Theme::accent).withAlpha(0.6f));
                for (float xx = fill.getX(); xx < fill.getRight(); xx += 4.0f)
                    g.fillRect(xx, fill.getY(), 1.6f, fill.getHeight());
            }
            g.setColour(Theme::c(Theme::accent).withAlpha(0.35f));
            g.drawRoundedRectangle(b, 3.0f, 1.0f);
        }

        if (feedback)
        {
            // hand-rolled dashed border for self-feedback cells
            g.setColour(Theme::c(Theme::gold).withAlpha(0.5f));
            const float dash = 4.0f;
            for (float x = b.getX(); x < b.getRight(); x += dash * 2.0f)
            {
                g.fillRect(x, b.getY(), dash, 1.0f);
                g.fillRect(x, b.getBottom() - 1.0f, dash, 1.0f);
            }
            for (float y = b.getY(); y < b.getBottom(); y += dash * 2.0f)
            {
                g.fillRect(b.getX(), y, 1.0f, dash);
                g.fillRect(b.getRight() - 1.0f, y, 1.0f, dash);
            }
            g.setColour(Theme::c(Theme::textDim));
            g.setFont(Theme::font(11.0f));
            g.drawText("FB", b.removeFromTop(12.0f).removeFromRight(24.0f), juce::Justification::centred);
        }

        g.setColour(Theme::c(Theme::text));
        g.setFont(Theme::font(13.0f));
        g.drawText(juce::String(juce::roundToInt(v * 100.0f)),
            b.removeFromBottom(15.0f).removeFromRight(40.0f),
            juce::Justification::centredRight);
    }

    //==============================================================================
    // MatrixCell interaction
    //==============================================================================
    void MatrixCell::mouseDown(const juce::MouseEvent& e)
    {
        dragStart = value;
        dragMoved = false;
        clickX = e.position.getX();
    }

    void MatrixCell::mouseDrag(const juce::MouseEvent& e)
    {
        // 5 px threshold: a plain click must not bleed into a drag
        if (!dragMoved && e.getDistanceFromDragStart() < 5)
            return;
        dragMoved = true;

        const float range = e.mods.isShiftDown() ? 0.25f : 1.2f;
        const float dx = (float)(e.position.getX() - e.mouseDownPosition.getX());
        setNormalised(dragStart + dx / (float)getWidth() * range);
    }

    void MatrixCell::mouseUp(const juce::MouseEvent&)
    {
        if (!dragMoved)
        {
            // plain click logic:
            //   off              -> ON, level jumps to the clicked side (+/- 75 %)
            //   on, same side    -> OFF (back to centre)
            //   on, other side   -> level jumps to the clicked side
            const bool  rightHalf = clickX >= (float)getWidth() * 0.5f;
            const float v = (value - 0.5f) * 2.0f;          // -1..1
            const float target = rightHalf ? 0.75f : -0.75f;

            if (std::abs(v) < 0.02f)
                setNormalised(0.5f + target * 0.5f);
            else if ((v > 0.0f) == rightHalf)
                setNormalised(0.5f);
            else
                setNormalised(0.5f + target * 0.5f);
        }
        dragMoved = false;
    }
}