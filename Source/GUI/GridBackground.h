#pragma once
#include <JuceHeader.h>
#include "Parallax64LookAndFeel.h"

namespace p64
{
    // Coordinate grid + scanline overlay in the solar theme, cached into an image.
    class GridBackground : public juce::Component
    {
    public:
        void paint(juce::Graphics& g) override
        {
            if (cache.getWidth() != getWidth() || cache.getHeight() != getHeight())
                rebuild();
            g.drawImageAt(cache, 0, 0);
        }

        void resized() override { rebuild(); }

    private:
        void rebuild()
        {
            cache = juce::Image(juce::Image::ARGB, juce::jmax(1, getWidth()), juce::jmax(1, getHeight()), true);
            juce::Graphics g(cache);

            g.fillAll(Theme::c(Theme::bg));

            const int minor = 24, major = 120;
            g.setColour(Theme::c(Theme::grid).withAlpha(0.40f));
            for (int x = 0; x <= getWidth(); x += minor) g.fillRect(x, 0, 1, getHeight());
            for (int y = 0; y <= getHeight(); y += minor) g.fillRect(0, y, getWidth(), 1);

            g.setColour(Theme::c(Theme::grid));
            for (int x = 0; x <= getWidth(); x += major) g.fillRect(x, 0, 1, getHeight());
            for (int y = 0; y <= getHeight(); y += major) g.fillRect(0, y, getWidth(), 1);

            // cross ticks at major intersections
            g.setColour(Theme::c(Theme::grid).brighter(0.25f));
            for (int x = 0; x <= getWidth(); x += major)
                for (int y = 0; y <= getHeight(); y += major)
                {
                    g.fillRect(x - 3, y, 7, 1);
                    g.fillRect(x, y - 3, 1, 7);
                }

            // faint scanlines
            g.setColour(juce::Colours::black.withAlpha(0.12f));
            for (int y = 0; y < getHeight(); y += 3)
                g.fillRect(0, y, getWidth(), 1);

            // vignette
            juce::ColourGradient vg(juce::Colours::transparentBlack,
                getLocalBounds().getCentre().toFloat(),
                Theme::c(Theme::bg).withAlpha(0.60f),
                { getWidth() * 0.5f, (float)getHeight() }, true);
            g.setGradientFill(vg);
            g.fillAll();
        }

        juce::Image cache;
    };
}