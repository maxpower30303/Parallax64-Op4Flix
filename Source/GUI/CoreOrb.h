#pragma once
#include <JuceHeader.h>
#include "Parallax64LookAndFeel.h"
#include "../Parameters/ParameterIDs.h"

namespace p64
{
    // SOLAR SYSTEM view: the sun (live output energy) orbited by four planets,
    // one per operator. Interaction:
    //   - drag a planet:  radius = operator level while dragging (INNER = 0,
    //                     OUTER = 1.0); inter-planet distance = matrix depth
    //                     (both directions)
    //   - click a planet: toggle on/off. ON sets the level to 100 %, OFF to 0.
    //                     All planets are the SAME SIZE - the state shows only
    //                     as bright (on) or dimmed (off).
    //   - SPIN chip + number chips 1..4 (one row, SPIN left, chips right):
    //                     orbital drift. A spinning planet keeps its EXACT
    //                     level - only its ANGLE drifts; the sound moves
    //                     because the inter-planet distances change.
    // Angles, on/off and per-planet spin flags are persisted ("Orbits3").
    class CoreOrb : public juce::Component
    {
    public:
        explicit CoreOrb(juce::AudioProcessorValueTreeState& s);

        void frame(float peak, float activity, int noteDelta);
        void refitFromParams();
        void restoreOrLoad();

        void paint(juce::Graphics&) override;
        void resized() override;

        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;

    private:
        struct Planet
        {
            double angle = 0.0;        // radians
            double rNorm = 0.5;        // 0 = inner (level 0) .. 1 = outer (level 1)
            bool   enabled = true;
        };

        void setParam(const juce::String& id, float plainValue);
        void setParam(juce::RangedAudioParameter* p, float plainValue);   // skips unchanged values
        float matrixDepth(int src, int dst) const;                        // |plain value|, cached pointer
        void rebuildBackground();

        void handlePlanetMove(int index, juce::Point<float> pos);
        void writeMatrixFromPlanets();          // matrix depths only
        void writeParamsFromPlanets();          // levels + matrix depths
        void savePositionsToState();

        // hitboxes: SPIN chip left, four number chips right, same row
        juce::Rectangle<float> spinChipBox() const;
        juce::Rectangle<float> spinPlanetBox(int i) const;

        juce::Point<float> planetCentre(int i) const;
        juce::Point<float> centreFor(double angle, double rNorm) const;
        float planetRadiusPx(int i) const;
        float sunBase() const;
        float innerR() const;
        float outerR() const;

        void buildTexture();
        void drawSun(juce::Graphics& g);

        juce::AudioProcessorValueTreeState& apvts;

        Planet planets[4];
        int dragging = -1;
        bool dragMoved = false;        // click (no move) toggles, drag repositions

        bool needsFit = false;

        // orbital drift
        bool spinOn = false;                                   // master (SPIN chip)
        std::array<bool, 4> planetSpin{ true, true, true, true };   // per planet
        int spinFrame = 0;
        static constexpr double spinRates[4] = { 0.010, 0.007, 0.005, 0.0035 };

        float smoothEnergy = 0.0f;
        float flare = 0.0f;
        float act = 0.0f;
        double time = 0.0;
        juce::Image texture;
        juce::Image background;          // stars + orbit rings, rebuilt on resize
        juce::Path rayPath;              // reused for every sun ray
        juce::RangedAudioParameter* matrixP[4][4]{};
        juce::RangedAudioParameter* levelP[4]{};
        std::array<float, 36> raySeed{};
        std::array<float, 3> promSeed{};
    };
}