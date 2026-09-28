#include "Parallax64LookAndFeel.h"
#include "BinaryData.h"
#include <cmath>

namespace p64
{
    Parallax64LookAndFeel::Parallax64LookAndFeel()
    {
        if (BinaryData::IBMPlexMonoRegular_ttf != nullptr && BinaryData::IBMPlexMonoRegular_ttfSize > 0)
            monoFace = juce::Typeface::createSystemTypefaceFor(
                BinaryData::IBMPlexMonoRegular_ttf, (size_t)BinaryData::IBMPlexMonoRegular_ttfSize);

#if P64_HAS_BOLD_FONT
        if (BinaryData::IBMPlexMonoBold_ttf != nullptr && BinaryData::IBMPlexMonoBold_ttfSize > 0)
            monoBoldFace = juce::Typeface::createSystemTypefaceFor(
                BinaryData::IBMPlexMonoBold_ttf, (size_t)BinaryData::IBMPlexMonoBold_ttfSize);
#endif

        setColour(juce::ResizableWindow::backgroundColourId, Theme::c(Theme::bg));
        setColour(juce::PopupMenu::backgroundColourId, Theme::c(Theme::panelDeep));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Theme::c(Theme::grid).brighter(0.1f));
        setColour(juce::PopupMenu::textColourId, Theme::c(Theme::text));
        setColour(juce::PopupMenu::highlightedTextColourId, Theme::c(Theme::accent));
        setColour(juce::Slider::textBoxBackgroundColourId, Theme::c(Theme::panelDeep));
        setColour(juce::Slider::textBoxOutlineColourId, Theme::c(Theme::grid));
        setColour(juce::Slider::textBoxTextColourId, Theme::c(Theme::accentHot));
        setColour(juce::Slider::textBoxHighlightColourId, Theme::c(Theme::accent));
        setColour(juce::Label::textWhenEditingColourId, Theme::c(Theme::accentHot));
        setColour(juce::Label::outlineColourId, Theme::c(Theme::grid));
        setColour(juce::CaretComponent::caretColourId, Theme::c(Theme::accent));
    }

    juce::Typeface::Ptr Parallax64LookAndFeel::getTypefaceForFont(const juce::Font& font)
    {
        // JUCE 9: Font has no getStyleName(); isBold() is the reliable signal.
        // Our Theme::font (bold=true) and every widget label set the bold flag,
        // so the brand Bold face is used wherever bold was requested.
        if (font.isBold() && monoBoldFace != nullptr)
            return monoBoldFace;
        if (monoFace != nullptr)
            return monoFace;
        return LookAndFeel_V4::getTypefaceForFont(juce::Font(juce::FontOptions(12.0f)));
    }

    void Parallax64LookAndFeel::drawLed(juce::Graphics& g, juce::Rectangle<float> r, bool on, bool hot)
    {
        if (on)
        {
            g.setColour(Theme::c(hot ? Theme::accentHot : Theme::accent).withAlpha(0.25f));
            g.fillEllipse(r.expanded(4.0f));
            g.setColour(Theme::c(hot ? Theme::accentHot : Theme::accent));
            g.fillEllipse(r);
        }
        else
        {
            g.setColour(Theme::c(Theme::panelDeep));
            g.fillEllipse(r);
            g.setColour(Theme::c(Theme::grid).brighter(0.2f));
            g.drawEllipse(r, 1.0f);
        }
    }

    void Parallax64LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
        float pos, float a0, float a1, juce::Slider&)
    {
        const auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h);
        const float side = juce::jmin(bounds.getWidth(), bounds.getHeight()) - 2.0f;
        if (side <= 4.0f)
            return;
        const auto circ = bounds.withSizeKeepingCentre(side, side);
        const float cx = circ.getCentreX(), cy = circ.getCentreY();
        const float radius = side * 0.5f;

        juce::ColourGradient body(Theme::c(Theme::panel).brighter(0.14f), cx, cy - radius,
            Theme::c(Theme::panelDeep), cx, cy + radius, false);
        g.setGradientFill(body);
        g.fillEllipse(circ);

        g.setColour(Theme::c(Theme::accent).withAlpha(0.16f));
        g.drawEllipse(circ.expanded(3.0f), 4.0f);
        g.setColour(Theme::c(Theme::gold).withAlpha(0.9f));
        g.drawEllipse(circ.reduced(0.5f), 1.4f);

        const float valAngle = a0 + (a1 - a0) * juce::jlimit(0.0f, 1.0f, pos);

        juce::Path track, value;
        track.addCentredArc(cx, cy, radius - 4.0f, radius - 4.0f, 0.0f, a0, a1, true);
        g.setColour(Theme::c(Theme::grid).brighter(0.35f));
        g.strokePath(track, juce::PathStrokeType(2.0f));

        value.addCentredArc(cx, cy, radius - 4.0f, radius - 4.0f, 0.0f, a0, valAngle, true);
        g.setColour(Theme::c(Theme::accent).withAlpha(0.28f));
        g.strokePath(value, juce::PathStrokeType(6.0f));
        g.setColour(Theme::c(Theme::accent));
        g.strokePath(value, juce::PathStrokeType(2.5f));

        const float ca = std::cos(valAngle - juce::MathConstants<float>::halfPi);
        const float sa = std::sin(valAngle - juce::MathConstants<float>::halfPi);
        g.setColour(Theme::c(Theme::accentHot));
        g.drawLine({ cx + ca * radius * 0.12f, cy + sa * radius * 0.12f,
                      cx + ca * radius * 0.66f, cy + sa * radius * 0.66f }, 2.5f);

        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.fillEllipse(circ.reduced(2.0f).withTrimmedBottom(circ.getHeight() * 0.45f));
    }

    void Parallax64LookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h,
        float pos, float, float, juce::Slider::SliderStyle style, juce::Slider&)
    {
        if (style == juce::Slider::LinearVertical)
        {
            const float cx = (float)x + (float)w * 0.5f;
            const float py = juce::jlimit((float)y, (float)y + (float)h, pos);

            g.setColour(Theme::c(Theme::panelDeep));
            g.fillRect(cx - 2.0f, (float)y, 4.0f, (float)h);
            g.setColour(Theme::c(Theme::accent).withAlpha(0.85f));
            g.fillRect(cx - 2.0f, py, 4.0f, (float)y + (float)h - py);

            auto cap = juce::Rectangle<float>(cx - 9.0f, py - 5.0f, 18.0f, 10.0f);
            juce::ColourGradient capG(Theme::c(Theme::panel).brighter(0.25f), cx, cap.getY(),
                Theme::c(Theme::panelDeep), cx, cap.getBottom(), false);
            g.setGradientFill(capG);
            g.fillRoundedRectangle(cap, 2.0f);
            g.setColour(Theme::c(Theme::gold).withAlpha(0.8f));
            g.drawRoundedRectangle(cap, 2.0f, 1.0f);
        }
        else
        {
            const float cy = (float)y + (float)h * 0.5f;
            g.setColour(Theme::c(Theme::panelDeep));
            g.fillRect((float)x, cy - 2.0f, (float)w, 4.0f);
            g.setColour(Theme::c(Theme::accent));
            g.fillRect((float)x, cy - 2.0f, juce::jlimit(0.0f, (float)w, pos - (float)x), 4.0f);
        }
    }

    void Parallax64LookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool)
    {
        const auto area = b.getLocalBounds().toFloat();
        const bool isLed = b.getWidth() < 26;   // tiny LED-only toggles (header indicators)

        if (isLed)
        {
            const float d = juce::jmin(13.0f, area.getHeight());
            const auto led = juce::Rectangle<float>(d, d).withCentre(area.getCentre());
            drawLed(g, led, b.getToggleState());
            return;
        }

        const float d = juce::jmin(16.0f, area.getHeight());
        const auto led = juce::Rectangle<float>(d, d).withY(area.getCentreY() - d * 0.5f)
            .withX(area.getX() + 2.0f);
        drawLed(g, led, b.getToggleState());

        if (b.getButtonText().isNotEmpty())
        {
            g.setColour(b.getToggleState() ? Theme::c(Theme::accentHot) : Theme::c(Theme::textDim));
            g.setFont(Theme::font(15.0f));
            g.drawText(b.getButtonText(),
                led.translated(led.getWidth() + 7.0f, 0.0f).withRight(area.getRight()),
                juce::Justification::centredLeft);
        }
    }

    void Parallax64LookAndFeel::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
    {
        const auto b = juce::Rectangle<float>(1.0f, 1.0f, (float)w - 2.0f, (float)h - 2.0f);
        g.setColour(Theme::c(Theme::panelDeep));
        g.fillRoundedRectangle(b, 2.0f);
        g.setColour(Theme::c(Theme::grid));
        g.drawRoundedRectangle(b, 2.0f, 1.0f);

        g.setColour(Theme::c(Theme::accent));
        juce::Path arrow;
        arrow.addTriangle((float)w - 20.0f, (float)h * 0.40f,
            (float)w - 6.0f, (float)h * 0.40f,
            (float)w - 13.0f, (float)h * 0.64f);
        g.fillPath(arrow);
    }

    void Parallax64LookAndFeel::positionComboBoxText(juce::ComboBox& combo, juce::Label& label)
    {
        label.setBounds(8, 1, combo.getWidth() - 26, combo.getHeight() - 2);
        label.setFont(Theme::font(14.0f));
        label.setColour(juce::Label::textColourId, Theme::c(Theme::text));
        label.setJustificationType(juce::Justification::centredLeft);
    }

    void Parallax64LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&,
        bool highlighted, bool down)
    {
        const auto r = b.getLocalBounds().toFloat().reduced(1.0f);
        const bool on = b.getToggleState();
        g.setColour(on ? Theme::c(Theme::grid).brighter(0.15f)
            : (down ? Theme::c(Theme::panelDeep) : Theme::c(Theme::panel)));
        g.fillRoundedRectangle(r, 3.0f);
        g.setColour(on ? Theme::c(Theme::accent)
            : (highlighted ? Theme::c(Theme::gold).withAlpha(0.8f) : Theme::c(Theme::grid)));
        g.drawRoundedRectangle(r, 3.0f, on ? 1.6f : 1.0f);
    }

    void Parallax64LookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool)
    {
        g.setColour(b.getToggleState() ? Theme::c(Theme::accentHot) : Theme::c(Theme::textDim));
        g.setFont(Theme::font(15.0f));
        g.drawText(b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }
}