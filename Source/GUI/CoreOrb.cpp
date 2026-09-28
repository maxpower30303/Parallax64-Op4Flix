#include "CoreOrb.h"
#include <cmath>

namespace p64
{
    CoreOrb::CoreOrb(juce::AudioProcessorValueTreeState& s) : apvts(s)
    {
        juce::Random rng(42610);
        for (auto& r : raySeed)  r = rng.nextFloat();
        for (auto& p : promSeed) p = rng.nextFloat();
        for (int i = 0; i < 4; ++i)
        {
            levelP[i] = apvts.getParameter(pid::op(i, "level"));
            for (int j = 0; j < 4; ++j)
                matrixP[i][j] = apvts.getParameter(pid::matrix(i, j));
        }
        buildTexture();
        restoreOrLoad();
        setOpaque(false);
    }

    //==============================================================================
    // parameter write helper (gesture-bracketed so every bound widget follows)
    //==============================================================================
    void CoreOrb::setParam(const juce::String& id, float plainValue)
    {
        if (auto* p = apvts.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(plainValue));
            p->endChangeGesture();
        }
    }

    void CoreOrb::setParam(juce::RangedAudioParameter* p, float plainValue)
    {
        if (p == nullptr)
            return;
        const float norm = p->convertTo0to1(plainValue);
        if (std::abs(norm - p->getValue()) < 1.0e-5f)
            return;   // nothing to say to the host / other widgets
        p->beginChangeGesture();
        p->setValueNotifyingHost(norm);
        p->endChangeGesture();
    }

    float CoreOrb::matrixDepth(int src, int dst) const
    {
        auto* a = matrixP[src][dst];
        return a != nullptr ? std::abs(a->convertFrom0to1(a->getValue())) : 0.0f;
    }

    //==============================================================================
    // geometry
    // The orbit band (outerR - innerR) is guaranteed to be a real, positive
    // range of at least 70 px (the old formulas could degenerate it, which
    // forced dragged planets to rNorm 0 - the "drag switches it off" bug).
    //==============================================================================
    float CoreOrb::sunBase() const
    {
        return juce::jmin((float)getWidth(), (float)getHeight()) * 0.18f;
    }

    float CoreOrb::innerR() const
    {
        return juce::jmin((float)getWidth(), (float)getHeight()) * 0.26f;
    }

    float CoreOrb::outerR() const
    {
        return juce::jmax(innerR() + 70.0f,
            juce::jmin((float)getWidth(), (float)getHeight()) * 0.5f - 20.0f);
    }

    juce::Point<float> CoreOrb::centreFor(double angle, double rNorm) const
    {
        const auto c = getLocalBounds().getCentre().toFloat();
        const float r = innerR() + (float)rNorm * (outerR() - innerR());
        return { c.x + (float)std::cos(angle) * r, c.y + (float)std::sin(angle) * r };
    }

    juce::Point<float> CoreOrb::planetCentre(int i) const
    {
        return centreFor(planets[(size_t)i].angle, planets[(size_t)i].rNorm);
    }

    // ALL planets are the same size. ON/OFF shows only as bright/dimmed.
    float CoreOrb::planetRadiusPx(int) const
    {
        return 17.0f;
    }

    //==============================================================================
    // hitboxes: one row - SPIN chip left-aligned, four number chips right-aligned
    //==============================================================================
    juce::Rectangle<float> CoreOrb::spinChipBox() const
    {
        return { (float)getWidth() - 186.0f, 6.0f, 80.0f, 24.0f };
    }

    juce::Rectangle<float> CoreOrb::spinPlanetBox(int i) const
    {
        // four 18x24 chips, right-aligned (last chip ends 8 px from the edge)
        return { (float)getWidth() - 86.0f + (float)i * 20.0f, 6.0f, 18.0f, 24.0f };
    }

    //==============================================================================
    // state <-> planets: angles, on/off and per-planet spin are persisted
    //==============================================================================
    void CoreOrb::restoreOrLoad()
    {
        auto orb = apvts.state.getChildWithName("Orbits3");
        if (orb.isValid())
        {
            for (int i = 0; i < 4; ++i)
            {
                planets[(size_t)i].angle = (double)orb.getProperty("p" + juce::String(i) + "a",
                    planets[(size_t)i].angle);
                planets[(size_t)i].enabled = (int)orb.getProperty("p" + juce::String(i) + "e", 1) != 0;
                planetSpin[(size_t)i] = (int)orb.getProperty("p" + juce::String(i) + "s", 1) != 0;
            }
        }
        else
        {
            for (int i = 0; i < 4; ++i)
            {
                planets[(size_t)i].enabled = true;
                planets[(size_t)i].angle = ((double)i * 0.25 + 0.125) * juce::MathConstants<double>::twoPi;
                planetSpin[(size_t)i] = true;
            }
            needsFit = true;
        }
    }

    void CoreOrb::savePositionsToState()
    {
        auto orb = apvts.state.getOrCreateChildWithName("Orbits3", nullptr);
        for (int i = 0; i < 4; ++i)
        {
            orb.setProperty("p" + juce::String(i) + "a", planets[(size_t)i].angle, nullptr);
            orb.setProperty("p" + juce::String(i) + "e", planets[(size_t)i].enabled ? 1 : 0, nullptr);
            orb.setProperty("p" + juce::String(i) + "s", planetSpin[(size_t)i] ? 1 : 0, nullptr);
        }
    }

    void CoreOrb::writeMatrixFromPlanets()
    {
        // matrix depths follow the live inter-planet distances
        const float oR = outerR();
        for (int i = 0; i < 4; ++i)
            for (int j = i + 1; j < 4; ++j)
            {
                float depth = 0.0f;
                if (planets[(size_t)i].enabled && planets[(size_t)j].enabled)
                {
                    const float d = planetCentre(i).getDistanceFrom(planetCentre(j));
                    depth = juce::jlimit(0.0f, 1.0f, 1.6f - d / juce::jmax(40.0f, oR));
                }
                setParam(matrixP[i][j], depth);
                setParam(matrixP[j][i], depth);
            }
    }

    void CoreOrb::writeParamsFromPlanets()
    {
        for (int i = 0; i < 4; ++i)
        {
            const float level = planets[(size_t)i].enabled
                ? juce::jlimit(0.0f, 1.0f, (float)planets[(size_t)i].rNorm)
                : 0.0f;
            setParam(levelP[i], level);
        }

        writeMatrixFromPlanets();
    }

    void CoreOrb::refitFromParams()
    {
        for (int i = 0; i < 4; ++i)
        {
            planets[(size_t)i].enabled = true;
            if (auto* p = apvts.getParameter(pid::op(i, "level")))
                planets[(size_t)i].rNorm = juce::jlimit(0.0, 1.0, (double)p->getValue());
        }

        if (getWidth() < 120)
        {
            needsFit = true;
            return;
        }
        needsFit = false;

        bool haveAngles = false;
        for (auto& pl : planets)
            if (std::abs(pl.angle) > 1e-6) { haveAngles = true; break; }
        if (!haveAngles)
            for (int i = 0; i < 4; ++i)
                planets[(size_t)i].angle = ((double)i * 0.25 + 0.125) * juce::MathConstants<double>::twoPi;

        float target[4][4]{};
        for (int i = 0; i < 4; ++i)
            for (int j = i + 1; j < 4; ++j)
            {
                float depth = 0.0f;
                depth = std::max(matrixDepth(i, j), matrixDepth(j, i));
                target[i][j] = (1.6f - juce::jlimit(0.0f, 1.0f, depth)) * outerR();
            }

        for (int iter = 0; iter < 80; ++iter)
        {
            for (int i = 0; i < 4; ++i)
                for (int j = i + 1; j < 4; ++j)
                {
                    const auto A = planetCentre(i);
                    const auto B = planetCentre(j);
                    const float err = (A.getDistanceFrom(B) - target[i][j]) / juce::jmax(40.0f, outerR());
                    const double da = juce::jlimit(-0.05, 0.05, (double)err * 0.06);

                    auto moved = [&](int idx, double delta)
                        {
                            return centreFor(planets[(size_t)idx].angle + delta,
                                planets[(size_t)idx].rNorm);
                        };

                    const auto a1 = moved(i, da);
                    const auto a2 = moved(i, -da);
                    const bool shrink = err > 0.0f;
                    planets[(size_t)i].angle += ((a1.getDistanceFrom(B) < a2.getDistanceFrom(B)) == shrink) ? da : -da;

                    const auto b1 = moved(j, da);
                    const auto b2 = moved(j, -da);
                    planets[(size_t)j].angle += ((b1.getDistanceFrom(A) < b2.getDistanceFrom(A)) == shrink) ? da : -da;
                }
        }

        savePositionsToState();
        repaint();
    }

    //==============================================================================
    // interaction: drag repositions (and switches the planet ON), plain click
    // toggles on/off; SPIN + number chips control the orbital drift
    //==============================================================================
    void CoreOrb::handlePlanetMove(int index, juce::Point<float> pos)
    {
        const auto c = getLocalBounds().getCentre().toFloat();
        auto rel = pos - c;
        planets[(size_t)index].angle = std::atan2((double)rel.y, (double)rel.x);

        // bullet-proof normalisation: works even if the band degenerates
        const float dist = rel.getDistanceFrom({ 0.0f, 0.0f });
        const float band = juce::jmax(40.0f, outerR() - innerR());
        planets[(size_t)index].rNorm = (double)juce::jlimit(0.0f, 1.0f,
            (dist - innerR()) / band);

        writeParamsFromPlanets();
        savePositionsToState();
    }

    void CoreOrb::mouseDown(const juce::MouseEvent& e)
    {
        const auto p = e.position;

        // SPIN master chip
        if (spinChipBox().contains(p))
        {
            spinOn = !spinOn;
            repaint();
            return;
        }

        // per-planet spin chips
        for (int i = 0; i < 4; ++i)
        {
            if (spinPlanetBox(i).contains(p))
            {
                planetSpin[(size_t)i] = !planetSpin[(size_t)i];
                savePositionsToState();
                repaint();
                return;
            }
        }

        dragging = -1;
        dragMoved = false;
        float best = 1e9f;
        for (int i = 0; i < 4; ++i)
        {
            const float d = p.getDistanceFrom(planetCentre(i));
            if (d < planetRadiusPx(i) + 14.0f && d < best)
            {
                best = d;
                dragging = i;
            }
        }
    }

    void CoreOrb::mouseDrag(const juce::MouseEvent& e)
    {
        if (dragging < 0)
            return;

        // 7 px threshold: micro-jitter during a click must NOT become a drag
        if (!dragMoved && e.getDistanceFromDragStart() < 7)
            return;

        // dragging an OFF planet switches it ON automatically - the level then
        // follows the new radius. Dragging never reads as "off click".
        if (!planets[(size_t)dragging].enabled)
            planets[(size_t)dragging].enabled = true;

        dragMoved = true;
        handlePlanetMove(dragging, e.position);
    }

    void CoreOrb::mouseUp(const juce::MouseEvent&)
    {
        if (dragging >= 0 && !dragMoved)
        {
            // plain click: toggle. ON -> level 100 %, OFF -> level 0.
            auto& pl = planets[(size_t)dragging];
            pl.enabled = !pl.enabled;
            pl.rNorm = pl.enabled ? 1.0 : 0.0;

            writeParamsFromPlanets();
            savePositionsToState();
        }
        dragging = -1;
    }

    //==============================================================================
    // animation feed
    //==============================================================================
    void CoreOrb::frame(float peak, float activity, int noteDelta)
    {
        time += 1.0 / 30.0;
        smoothEnergy = juce::jmax(juce::jlimit(0.0f, 1.2f, peak), smoothEnergy * 0.88f);
        act = act + (juce::jlimit(0.0f, 1.0f, activity) - act) * 0.15f;
        if (noteDelta > 0)
            flare = juce::jmin(1.0f, flare + 0.7f * (float)noteDelta);
        flare *= 0.86f;

        // orbital drift: ONLY the angle changes - rNorm (the operator level)
        // stays exactly where the user set it, so planets circle on their
        // fixed level. The sound moves because the inter-planet distances
        // (matrix depths) change while they travel.
        if (spinOn)
        {
            bool any = false;
            for (int i = 0; i < 4; ++i)
            {
                if (planetSpin[(size_t)i] && planets[(size_t)i].enabled)
                {
                    planets[(size_t)i].angle += spinRates[i];
                    any = true;
                }
            }
            if (any && ++spinFrame % 3 == 0)
            {
                writeMatrixFromPlanets();   // depths only - levels untouched
                savePositionsToState();
            }
        }

        repaint();
    }

    //==============================================================================
    // painting
    //==============================================================================
    void CoreOrb::buildTexture()
    {
        const int s = 256;
        texture = juce::Image(juce::Image::ARGB, s, s, true);
        juce::Graphics g(texture);
        const auto circ = juce::Rectangle<float>(0, 0, (float)s, (float)s).reduced(6.0f);
        const auto c = circ.getCentre();

        juce::ColourGradient disc(Theme::c(Theme::accentHot), c.x, c.y - circ.getHeight() * 0.2f,
            juce::Colour(0xff8a2c08), c.x, c.y + circ.getHeight() * 0.55f, false);
        disc.addColour(0.45, Theme::c(Theme::accent));
        g.setGradientFill(disc);
        g.fillEllipse(circ);

        juce::Random rng(777);
        for (int i = 0; i < 160; ++i)
        {
            const float r = 3.0f + rng.nextFloat() * 9.0f;
            auto blot = juce::Rectangle<float>(rng.nextFloat() * (float)s, rng.nextFloat() * (float)s, r, r);
            blot = blot.getIntersection(circ);
            g.setColour((rng.nextBool() ? juce::Colours::black : Theme::c(Theme::accentHot))
                .withAlpha(0.05f + rng.nextFloat() * 0.08f));
            g.fillEllipse(blot);
        }

        juce::ColourGradient limb(juce::Colours::transparentBlack, c.x, c.y,
            juce::Colour(0x663a0f02), c.x, c.y + circ.getHeight() * 0.5f, true);
        g.setGradientFill(limb);
        g.fillEllipse(circ);
    }

    void CoreOrb::drawSun(juce::Graphics& g)
    {
        const auto centre = getLocalBounds().getCentre().toFloat();
        const float base = sunBase();
        const float pulse = 0.5f + 0.5f * (float)std::sin(time * 4.0);
        const float e = juce::jlimit(0.0f, 1.0f, smoothEnergy);

        const float glowR = base * (2.0f + 0.5f * e + 0.08f * pulse);
        juce::ColourGradient glow(Theme::c(Theme::accent).withAlpha(0.28f + 0.25f * e),
            centre.x, centre.y,
            juce::Colours::transparentBlack, centre.x, centre.y - glowR, true);
        g.setGradientFill(glow);
        g.fillEllipse(centre.x - glowR, centre.y - glowR, glowR * 2.0f, glowR * 2.0f);

        for (int i = 0; i < (int)raySeed.size(); ++i)
        {
            const float ang = (float)i / (float)raySeed.size() * juce::MathConstants<float>::twoPi
                + (float)time * 0.05f;
            const float wob = 0.5f + 0.5f * (float)std::sin(time * 1.7 + raySeed[(size_t)i] * 17.0f);
            const float len = base * (1.1f + 0.5f * raySeed[(size_t)i])
                * (0.35f + 0.65f * wob) * (0.7f + 0.6f * e);
            auto& ray = rayPath;
            ray.clear();
            ray.startNewSubPath(centre);
            ray.lineTo(centre.x + std::cos(ang - 0.02f) * len, centre.y + std::sin(ang - 0.02f) * len);
            ray.lineTo(centre.x + std::cos(ang + 0.02f) * len, centre.y + std::sin(ang + 0.02f) * len);
            ray.closeSubPath();
            g.setColour(Theme::c(Theme::accent).withAlpha(0.05f + 0.10f * wob * (0.4f + e)));
            g.fillPath(ray);
        }

        const float sunR = base * (1.0f + 0.025f * pulse + 0.05f * e);
        juce::ColourGradient halo(Theme::c(Theme::accentHot).withAlpha(0.5f + 0.3f * e),
            centre.x, centre.y,
            juce::Colours::transparentBlack, centre.x, centre.y - sunR * 1.3f, true);
        g.setGradientFill(halo);
        g.fillEllipse(centre.x - sunR * 1.3f, centre.y - sunR * 1.3f, sunR * 2.6f, sunR * 2.6f);

        const float texScale = (sunR * 2.0f) / 244.0f;
        const float off = 128.0f * texScale;
        g.drawImageTransformed(texture,
            juce::AffineTransform::rotation((float)time * 0.04f, 128.0f, 128.0f)
            .scaled(texScale)
            .translated(centre.x - off, centre.y - off));

        if (e > 0.75f)
        {
            g.setColour(Theme::c(Theme::accentHot).withAlpha((e - 0.75f) * 1.2f));
            g.fillEllipse(centre.x - sunR, centre.y - sunR, sunR * 2.0f, sunR * 2.0f);
        }

        if (flare > 0.01f)
        {
            const float fr = sunR * (1.1f + (1.0f - flare) * 0.9f);
            g.setColour(Theme::c(Theme::accentHot).withAlpha(0.4f * flare));
            g.drawEllipse(centre.x - fr, centre.y - fr, fr * 2.0f, fr * 2.0f, 2.0f + 3.0f * flare);
        }
    }

    void CoreOrb::rebuildBackground()
    {
        background = juce::Image(juce::Image::ARGB, juce::jmax(1, getWidth()), juce::jmax(1, getHeight()), true);
        juce::Graphics g(background);
        const auto centre = getLocalBounds().getCentre().toFloat();

        juce::Random rng(2024);
        g.setColour(Theme::c(Theme::textDim).withAlpha(0.35f));
        for (int i = 0; i < 60; ++i)
        {
            const float x = rng.nextFloat() * (float)getWidth();
            const float y = rng.nextFloat() * (float)getHeight();
            g.fillRect(x, y, rng.nextFloat() < 0.15f ? 2.0f : 1.0f, 1.0f);
        }

        for (int k = 1; k <= 3; ++k)
        {
            const float rr = innerR() + (outerR() - innerR()) * ((float)k / 3.0f);
            g.setColour(Theme::c(Theme::grid).withAlpha(0.35f));
            g.drawEllipse(centre.x - rr, centre.y - rr, rr * 2.0f, rr * 2.0f, 1.0f);
        }
    }

    void CoreOrb::paint(juce::Graphics& g)
    {
        if (getWidth() < 60 || getHeight() < 60)
            return;

        // static backdrop (stars + orbit rings) comes from a cached image
        if (!background.isValid() || background.getWidth() != getWidth() || background.getHeight() != getHeight())
            rebuildBackground();
        g.drawImageAt(background, 0, 0);

        juce::Point<float> pos[4];
        for (int i = 0; i < 4; ++i)
            pos[i] = planetCentre(i);

        for (int i = 0; i < 4; ++i)
            for (int j = i + 1; j < 4; ++j)
            {
                if (!planets[(size_t)i].enabled || !planets[(size_t)j].enabled)
                    continue;
                const float depth = matrixDepth(i, j);
                if (depth < 0.02f)
                    continue;
                g.setColour(Theme::c(Theme::accent).withAlpha(0.10f + 0.30f * depth));
                g.drawLine(pos[i].x, pos[i].y, pos[j].x, pos[j].y, 1.0f + 3.0f * depth);
            }

        drawSun(g);

        // planets: identical size, gold; OFF = dimmed, ON = bright; label OP1..4
        for (int i = 0; i < 4; ++i)
        {
            const auto pc = planetCentre(i);
            const float pr = planetRadiusPx(i);
            const bool  on = planets[(size_t)i].enabled;

            if (on)
            {
                g.setColour(Theme::c(Theme::accent).withAlpha(0.30f));
                g.fillEllipse(pc.x - pr - 6.0f, pc.y - pr - 6.0f, (pr + 6.0f) * 2.0f, (pr + 6.0f) * 2.0f);

                juce::ColourGradient body(Theme::c(Theme::accentHot), pc.x, pc.y - pr,
                    juce::Colour(0xffa8722a), pc.x, pc.y + pr, false);
                g.setGradientFill(body);
                g.fillEllipse(pc.x - pr, pc.y - pr, pr * 2.0f, pr * 2.0f);
            }
            else
            {
                juce::ColourGradient body(juce::Colour(0xff9a7434), pc.x, pc.y - pr,
                    juce::Colour(0xff6b4f1e), pc.x, pc.y + pr, false);
                g.setGradientFill(body);
                g.fillEllipse(pc.x - pr, pc.y - pr, pr * 2.0f, pr * 2.0f);
            }

            g.setColour(Theme::c(Theme::gold).withAlpha(on ? 0.95f : 0.55f));
            g.drawEllipse(pc.x - pr, pc.y - pr, pr * 2.0f, pr * 2.0f, dragging == i ? 2.0f : 1.2f);

            g.setColour(Theme::c(Theme::panelDeep));
            g.setFont(Theme::font(12.0f));
            g.drawText("OP" + juce::String(i + 1),
                juce::Rectangle<float>(pc.x - pr, pc.y - pr, pr * 2.0f, pr * 2.0f),
                juce::Justification::centred);
        }

        // SPIN master chip (left in the top-right control row)
        const auto chip = spinChipBox();
        g.setColour(spinOn ? Theme::c(Theme::grid).brighter(0.15f) : Theme::c(Theme::panel));
        g.fillRoundedRectangle(chip, 3.0f);
        g.setColour(spinOn ? Theme::c(Theme::accent) : Theme::c(Theme::grid));
        g.drawRoundedRectangle(chip, 3.0f, 1.4f);
        g.setColour(spinOn ? Theme::c(Theme::accentHot) : Theme::c(Theme::textDim));
        g.setFont(Theme::font(13.0f));
        g.drawText("SPIN", chip, juce::Justification::centred);

        // per-planet spin chips 1..4 (right-aligned, same row as SPIN)
        for (int i = 0; i < 4; ++i)
        {
            const auto b = spinPlanetBox(i);
            const bool active = spinOn && planetSpin[(size_t)i];

            g.setColour(active ? Theme::c(Theme::grid).brighter(0.15f) : Theme::c(Theme::panel));
            g.fillRoundedRectangle(b, 3.0f);
            g.setColour(active ? Theme::c(Theme::accent) : Theme::c(Theme::grid));
            g.drawRoundedRectangle(b, 3.0f, active ? 1.4f : 1.0f);
            g.setColour(active ? Theme::c(Theme::accentHot) : Theme::c(Theme::textDim));
            g.setFont(Theme::font(12.0f));
            g.drawText(juce::String(i + 1), b, juce::Justification::centred);
        }
    }

    void CoreOrb::resized()
    {
        background = {};   // rebuilt lazily on the next paint
        if (needsFit)
        {
            needsFit = false;
            refitFromParams();
        }
    }
}