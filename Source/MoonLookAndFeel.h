// Mutaverbs - MoonLookAndFeel.h
// Night-sky / moonlit-ruins styling. Everything is drawn procedurally.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mutaverbs::ui
{

namespace palette
{
    // sky
    inline const juce::Colour skyTop      { 0xff090b30 };
    inline const juce::Colour skyMid      { 0xff1b1f6b };
    inline const juce::Colour skyLow      { 0xff3a2d8c };
    inline const juce::Colour nebulaPink  { 0xffd2467f };
    inline const juce::Colour nebulaViolet{ 0xff7b3fb9 };
    // moonlit stone
    inline const juce::Colour stoneLight  { 0xffc4f2ef };
    inline const juce::Colour stone       { 0xff88d4d8 };
    inline const juce::Colour stoneMid    { 0xff4ea2b8 };
    inline const juce::Colour stoneDark   { 0xff275a83 };
    inline const juce::Colour stoneDeep   { 0xff17305e };
    // moons
    inline const juce::Colour moonLight   { 0xffdcd6fa };
    inline const juce::Colour moonMid     { 0xffa99fe8 };
    inline const juce::Colour moonShadow  { 0xff4b4596 };
    // accents
    inline const juce::Colour accentPink  { 0xffff7fb8 };
    inline const juce::Colour panel       { 0xff0c0f3d };
    inline const juce::Colour text        { 0xffd9f4f4 };
    inline const juce::Colour textDim     { 0xff8fb7cc };
    // engines
    inline const juce::Colour beads       { 0xfff27ab2 };
    inline const juce::Colour clouds      { 0xff8fe6ec };
    inline const juce::Colour elements    { 0xffa68dff };
}

inline juce::Font uiFont (float size, bool bold = false)
{
    auto opts = juce::FontOptions (size);
    if (bold)
        opts = opts.withStyle ("Bold");
    return juce::Font (opts);
}

// Draws a moon disc whose lit side faces `litAngle` (radians, 0 = up, clockwise).
inline void drawMoon (juce::Graphics& g, juce::Point<float> c, float r, float litAngle,
                      float litAmount = 0.55f, bool craters = true)
{
    using namespace juce;
    const auto disc = Rectangle<float> (r * 2, r * 2).withCentre (c);

    Path moonPath;
    moonPath.addEllipse (disc);

    // soft halo
    DropShadow (palette::moonMid.withAlpha (0.35f), (int) (r * 0.6f), {}).drawForPath (g, moonPath);

    Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (moonPath);

    // shadow side
    g.setGradientFill (ColourGradient (palette::moonShadow.brighter (0.15f), c.x, c.y - r,
                                       palette::moonShadow.darker (0.35f), c.x, c.y + r, false));
    g.fillEllipse (disc);

    // lit side: an offset circle clipped to the disc -> gibbous / crescent terminator
    const float dx = std::sin (litAngle) * r * litAmount;
    const float dy = -std::cos (litAngle) * r * litAmount;
    const auto litCentre = c.translated (dx, dy);
    const auto litDisc = Rectangle<float> (r * 2.05f, r * 2.05f).withCentre (litCentre);
    g.setGradientFill (ColourGradient (palette::moonLight, litCentre.x + dx * 0.6f, litCentre.y + dy * 0.6f,
                                       palette::moonMid, c.x - dx, c.y - dy, true));
    g.fillEllipse (litDisc);

    if (craters)
    {
        // a few fixed craters (relative to the disc, they don't rotate)
        const float cr[][3] = { { -0.35f, -0.25f, 0.16f }, { 0.28f, 0.10f, 0.11f },
                                { -0.05f, 0.38f, 0.09f },  { 0.38f, -0.38f, 0.07f } };
        for (auto& k : cr)
        {
            auto e = Rectangle<float> (r * k[2] * 2, r * k[2] * 2).withCentre (c.translated (k[0] * r, k[1] * r));
            g.setColour (palette::moonShadow.withAlpha (0.22f));
            g.fillEllipse (e);
            g.setColour (palette::moonLight.withAlpha (0.25f));
            g.drawEllipse (e.translated (r * 0.02f, r * 0.02f), jmax (0.6f, r * 0.02f));
        }
    }

    // rim light
    g.setColour (palette::moonLight.withAlpha (0.35f));
    g.drawEllipse (disc.reduced (0.5f), 1.0f);
}

// Fluted stone ring (like the cross-section of a column).
inline void drawStoneRing (juce::Graphics& g, juce::Point<float> c, float outerR, float innerR, int flutes)
{
    using namespace juce;
    Path ring;
    ring.addEllipse (Rectangle<float> (outerR * 2, outerR * 2).withCentre (c));
    ring.addEllipse (Rectangle<float> (innerR * 2, innerR * 2).withCentre (c));
    ring.setUsingNonZeroWinding (false);

    DropShadow (Colours::black.withAlpha (0.55f), (int) (outerR * 0.25f), { 0, (int) (outerR * 0.08f) }).drawForPath (g, ring);

    g.setGradientFill (ColourGradient (palette::stoneLight, c.x - outerR * 0.6f, c.y - outerR * 0.8f,
                                       palette::stoneDark, c.x + outerR * 0.5f, c.y + outerR, false));
    g.fillPath (ring);

    // flutes
    const float midR = (outerR + innerR) * 0.5f;
    const float fluteLen = (outerR - innerR) * 0.55f;
    for (int i = 0; i < flutes; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / (float) flutes;
        const float s = std::sin (a), co = -std::cos (a);
        const auto p1 = c.translated (s * (midR - fluteLen * 0.5f), co * (midR - fluteLen * 0.5f));
        const auto p2 = c.translated (s * (midR + fluteLen * 0.5f), co * (midR + fluteLen * 0.5f));
        g.setColour (palette::stoneDeep.withAlpha (0.45f));
        g.drawLine ({ p1, p2 }, jmax (1.0f, outerR * 0.035f));
        g.setColour (palette::stoneLight.withAlpha (0.35f));
        g.drawLine ({ p1.translated (0.8f, 0.8f), p2.translated (0.8f, 0.8f) }, 0.7f);
    }

    g.setColour (palette::stoneDeep.withAlpha (0.8f));
    g.drawEllipse (Rectangle<float> (innerR * 2, innerR * 2).withCentre (c), 1.2f);
    g.setColour (palette::stoneLight.withAlpha (0.6f));
    g.drawEllipse (Rectangle<float> (outerR * 2, outerR * 2).withCentre (c).reduced (0.6f), 1.0f);
}

class MoonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MoonLookAndFeel()
    {
        using namespace juce;
        setColour (PopupMenu::backgroundColourId,            palette::panel.brighter (0.08f));
        setColour (PopupMenu::textColourId,                  palette::text);
        setColour (PopupMenu::headerTextColourId,            palette::accentPink);
        setColour (PopupMenu::highlightedBackgroundColourId, palette::stoneDark);
        setColour (PopupMenu::highlightedTextColourId,       palette::stoneLight);
        setColour (TooltipWindow::backgroundColourId,        palette::panel);
        setColour (TooltipWindow::textColourId,              palette::text);
        setColour (TooltipWindow::outlineColourId,           palette::stoneMid);
        setColour (BubbleComponent::backgroundColourId,      palette::panel);
        setColour (BubbleComponent::outlineColourId,         palette::stoneMid);
        setColour (Slider::textBoxTextColourId,              palette::text);
    }

    juce::Font getPopupMenuFont() override { return uiFont (14.0f); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float pos, float startAngle, float endAngle, juce::Slider&) override
    {
        using namespace juce;
        const auto bounds = Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
        const float r = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);

        // value arc track (outermost)
        const float arcR = r * 0.95f;
        Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0, startAngle, endAngle, true);
        g.setColour (palette::stoneDeep.withAlpha (0.85f));
        g.strokePath (track, PathStrokeType (r * 0.07f, PathStrokeType::curved, PathStrokeType::rounded));

        if (pos > 0.001f)
        {
            Path val;
            val.addCentredArc (c.x, c.y, arcR, arcR, 0, startAngle, angle, true);
            DropShadow (palette::accentPink.withAlpha (0.6f), (int) (r * 0.18f), {}).drawForPath (g, val);
            g.setGradientFill (ColourGradient (palette::nebulaViolet.brighter (0.4f), c.x - r, c.y + r,
                                               palette::accentPink, c.x + r, c.y - r, false));
            g.strokePath (val, PathStrokeType (r * 0.07f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        // stone ring + moon
        drawStoneRing (g, c, r * 0.84f, r * 0.62f, 20);
        drawMoon (g, c, r * 0.58f, angle, 0.5f);

        // pointer jewel on the ring
        const float pr = r * 0.73f;
        const auto p = c.translated (std::sin (angle) * pr, -std::cos (angle) * pr);
        Path dot;
        dot.addEllipse (Rectangle<float> (r * 0.13f, r * 0.13f).withCentre (p));
        DropShadow (palette::stoneLight, (int) (r * 0.2f), {}).drawForPath (g, dot);
        g.setColour (Colours::white);
        g.fillPath (dot);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool down) override
    {
        using namespace juce;
        auto area = b.getLocalBounds().toFloat().reduced (2.0f);
        const bool on = b.getToggleState();
        const float corner = area.getHeight() * 0.5f;

        Path pill;
        pill.addRoundedRectangle (area, corner);
        if (on)
            DropShadow (palette::accentPink.withAlpha (0.55f), 12, {}).drawForPath (g, pill);

        g.setGradientFill (ColourGradient (on ? palette::nebulaViolet.withAlpha (0.9f) : palette::panel.withAlpha (0.85f),
                                           area.getX(), area.getY(),
                                           on ? palette::nebulaPink.withAlpha (0.85f) : palette::stoneDeep.withAlpha (0.85f),
                                           area.getRight(), area.getBottom(), false));
        g.fillPath (pill);

        g.setColour ((on ? palette::accentPink : palette::stoneMid).withAlpha (highlighted || down ? 1.0f : 0.75f));
        g.strokePath (pill, PathStrokeType (1.3f));

        // little moon glyph: full when on, crescent when off
        const float mr = area.getHeight() * 0.28f;
        const auto mc = Point<float> (area.getX() + corner, area.getCentreY());
        drawMoon (g, mc, mr, on ? 0.0f : MathConstants<float>::halfPi, on ? 0.02f : 0.75f, false);

        g.setColour (on ? Colours::white : palette::text.withAlpha (0.85f));
        g.setFont (uiFont (jmin (14.0f, area.getHeight() * 0.42f), true));
        g.drawText (b.getButtonText().toUpperCase(),
                    area.withTrimmedLeft (corner * 1.7f).withTrimmedRight (corner * 0.5f),
                    Justification::centred);
    }
};

} // namespace mutaverbs::ui
