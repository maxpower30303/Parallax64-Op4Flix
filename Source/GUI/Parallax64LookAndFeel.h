#pragma once
#include <JuceHeader.h>

namespace p64::Theme
{
    inline constexpr juce::uint32 bg = 0xff08090c;
    inline constexpr juce::uint32 panel = 0xff101114;
    inline constexpr juce::uint32 panelDeep = 0xff0b0d10;
    inline constexpr juce::uint32 grid = 0xff262014;
    inline constexpr juce::uint32 accent = 0xffffa43b;
    inline constexpr juce::uint32 accentHot = 0xffffd98a;
    inline constexpr juce::uint32 gold = 0xffe8b85a;
    inline constexpr juce::uint32 text = 0xffe8d5b0;
    inline constexpr juce::uint32 textDim = 0xff9c8a6a;

    inline juce::Colour c(juce::uint32 v) { return juce::Colour(v); }

    // Brand font shortcut: big by default, bold by default.
    inline juce::Font font(float height, bool bold = true)
    {
        return juce::Font(juce::FontOptions(height).withStyle(bold ? "Bold" : "Regular"));
    }
}

namespace p64
{
    class Parallax64LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        Parallax64LookAndFeel();

        juce::Typeface::Ptr getTypefaceForFont(const juce::Font&) override;

        void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float sliderPos,
            float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
        void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float sliderPos,
            float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;
        void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
        void drawComboBox(juce::Graphics&, int w, int h, bool, int, int, int, int, juce::ComboBox&) override;
        void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
        void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
            bool highlighted, bool down) override;
        void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;

        static void drawLed(juce::Graphics&, juce::Rectangle<float>, bool on, bool hot = false);

    private:
        juce::Typeface::Ptr monoFace;
        juce::Typeface::Ptr monoBoldFace;
    };
}