#include "PluginEditor.h"

using namespace juce;
using namespace mutaverbs;
using namespace mutaverbs::ui;

namespace
{
    constexpr int editorW = 840;
    constexpr int editorH = 520;

    const char* engineNames[3] = { "BEADS", "CLOUDS", "ELEMENTS" };

    Colour engineColour (int i)
    {
        switch (i % 3)
        {
            case 0:  return palette::beads;
            case 1:  return palette::clouds;
            default: return palette::elements;
        }
    }

    // Colour at a circular morph position, blending neighbouring engines.
    Colour morphColour (float m)
    {
        m -= std::floor (m);
        const float pos = m * 3.0f;
        const int a = (int) pos % 3;
        return engineColour (a).interpolatedWith (engineColour (a + 1), pos - std::floor (pos));
    }

    String ccLabel (const MidiLearn::Mapping& m)
    {
        if (! m.mapped) return {};
        String s = "CC" + String (m.cc);
        if (m.channel != 1) s << " ch" << m.channel;
        if (m.mode != MidiLearn::Mode::Absolute) s << " rel";
        return s;
    }
}

//==============================================================================
void mutaverbs::ui::paintLearnHalo (Graphics& g, LearnHost& host, int index, Rectangle<float> area, bool round)
{
    auto& ml = host.getMidiLearn();
    const bool armed = ml.getLearningParam() == index;

    if (! armed && ! host.learnModeActive())
        return;

    Path p;
    if (round) p.addEllipse (area);
    else       p.addRoundedRectangle (area, area.getHeight() * 0.5f);

    if (armed)
    {
        const float a = 0.45f + 0.55f * host.getPulse();
        DropShadow (palette::accentPink.withAlpha (a), 16, {}).drawForPath (g, p);
        g.setColour (palette::accentPink.withAlpha (a));
        g.strokePath (p, PathStrokeType (2.2f));
    }
    else
    {
        g.setColour (palette::stoneLight.withAlpha (0.35f));
        g.strokePath (p, PathStrokeType (1.2f, PathStrokeType::curved, PathStrokeType::rounded));
    }
}

//==============================================================================
KnobUnit::KnobUnit (LearnHost& h, AudioProcessorValueTreeState& state,
                    const String& paramId, const String& label)
    : host (h), index (h.getMidiLearn().indexOf (paramId)), name (label), slider (h, index)
{
    slider.setSliderStyle (Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (220);
    slider.setVelocityBasedMode (false);
    slider.setPopupMenuEnabled (false);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    slider.setDoubleClickReturnValue (true, (double) state.getParameterRange (paramId)
                                                   .convertFrom0to1 (state.getParameter (paramId)->getDefaultValue()));
}

void KnobUnit::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (20);
    r.removeFromBottom (34);
    const int d = jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (d, d));
}

void KnobUnit::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (palette::text);
    g.setFont (uiFont (13.5f, true));
    g.drawText (name.toUpperCase(), r.removeFromTop (20), Justification::centred);

    auto bottom = r.removeFromBottom (34);
    g.setColour (palette::stoneLight);
    g.setFont (uiFont (13.0f));
    g.drawText (slider.getTextFromValue (slider.getValue()), bottom.removeFromTop (17), Justification::centred);

    const auto m = host.getMidiLearn().getMapping (index);
    if (host.getMidiLearn().getLearningParam() == index)
    {
        g.setColour (palette::accentPink);
        g.setFont (uiFont (11.5f, true));
        g.drawText ("LEARNING...", bottom, Justification::centred);
    }
    else if (m.mapped)
    {
        auto badge = bottom.withSizeKeepingCentre (jmin (bottom.getWidth(), 84.0f), 14.0f);
        g.setColour (palette::nebulaViolet.withAlpha (0.55f));
        g.fillRoundedRectangle (badge, 7.0f);
        g.setColour (palette::stoneLight);
        g.setFont (uiFont (10.5f, true));
        g.drawText (ccLabel (m), badge, Justification::centred);
    }
}

void KnobUnit::paintOverChildren (Graphics& g)
{
    paintLearnHalo (g, host, index, slider.getBounds().toFloat().reduced (1.0f), true);
}

//==============================================================================
void LearnableToggle::paintOverChildren (Graphics& g)
{
    paintLearnHalo (g, host, index, getLocalBounds().toFloat().reduced (2.0f), false);

    const auto m = host.getMidiLearn().getMapping (index);
    if (m.mapped && host.getMidiLearn().getLearningParam() != index)
    {
        g.setColour (palette::stoneLight.withAlpha (0.8f));
        g.setFont (uiFont (9.5f, true));
        g.drawText (ccLabel (m), getLocalBounds().toFloat().reduced (getHeight() * 0.5f, 0).withTrimmedTop (getHeight() * 0.62f),
                    Justification::centredRight);
    }
}

//==============================================================================
MorphKnob::MorphKnob (LearnHost& h, AudioProcessorValueTreeState& state)
    : host (h),
      index (h.getMidiLearn().indexOf (params::morph)),
      attachment (*state.getParameter (params::morph),
                  [this] (float v) { value = v; repaint(); },
                  nullptr)
{
    attachment.sendInitialUpdate();
    setRepaintsOnMouseActivity (true);
}

String MorphKnob::describe (float m)
{
    const char* names[] = { "Beads", "Clouds", "Elements" };
    m -= std::floor (m);
    const float pos = m * 3.0f;
    const int a = (int) pos % 3, b = (a + 1) % 3;
    const float f = pos - std::floor (pos);
    if (f < 0.02f) return String (names[a]).toUpperCase();
    if (f > 0.98f) return String (names[b]).toUpperCase();
    return String (names[a]).toUpperCase() + " " + String (roundToInt ((1.0f - f) * 100))
         + "  |  " + String (names[b]).toUpperCase() + " " + String (roundToInt (f * 100));
}

Rectangle<float> MorphKnob::dialArea() const
{
    auto r = getLocalBounds().toFloat();
    r.removeFromBottom (34);
    const float d = jmin (r.getWidth() - 100.0f, r.getHeight() - 60.0f);  // room for engine labels
    return r.withSizeKeepingCentre (d, d);
}

void MorphKnob::paint (Graphics& g)
{
    const auto area = dialArea();
    const auto c = area.getCentre();
    const float r = area.getWidth() * 0.5f;
    const float angle = value * MathConstants<float>::twoPi;

    // --- outer engine ring: a continuous colour wheel between the three engines
    const float ringR = r * 0.95f, ringW = r * 0.09f;
    constexpr int steps = 180;
    for (int i = 0; i < steps; ++i)
    {
        const float m0 = (float) i / steps, m1 = (float) (i + 1) / steps;
        Path seg;
        seg.addCentredArc (c.x, c.y, ringR, ringR, 0, m0 * MathConstants<float>::twoPi,
                           m1 * MathConstants<float>::twoPi + 0.01f, true);
        g.setColour (morphColour (m0 + 0.5f / steps).withAlpha (0.85f));
        g.strokePath (seg, PathStrokeType (ringW, PathStrokeType::curved, PathStrokeType::butt));
    }

    // glow on the currently-heard portion of the ring
    {
        Path lit;
        lit.addCentredArc (c.x, c.y, ringR, ringR, 0, angle - 0.35f, angle + 0.35f, true);
        DropShadow (morphColour (value), (int) (r * 0.18f), {}).drawForPath (g, lit);
        g.setColour (Colours::white.withAlpha (0.55f));
        g.strokePath (lit, PathStrokeType (ringW * 0.35f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // engine markers + labels
    for (int i = 0; i < 3; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / 3.0f;
        const float s = std::sin (a), co = -std::cos (a);

        Path tick;
        const auto t = c.translated (s * ringR, co * ringR);
        tick.addEllipse (Rectangle<float> (ringW * 1.15f, ringW * 1.15f).withCentre (t));
        g.setColour (palette::skyTop);
        g.fillPath (tick);
        g.setColour (engineColour (i));
        g.strokePath (tick, PathStrokeType (2.0f));

        // top label sits above its marker, the two lower ones sit just under theirs
        const float lr = ringR + ringW * 0.5f + (i == 0 ? 14.0f : 30.0f);
        auto lc = c.translated (s * lr, co * lr);
        auto box = Rectangle<float> (80.0f, 18.0f).withCentre (lc);

        // proximity: label brightens when that engine is audible
        float d = std::abs (value - (float) i / 3.0f);
        d = jmin (d, 1.0f - d);
        const float vis = jlimit (0.0f, 1.0f, 1.0f - d * 3.0f);

        g.setColour (engineColour (i).withAlpha (0.45f + 0.55f * vis));
        g.setFont (uiFont (12.5f, true));
        g.drawText (engineNames[i], box, Justification::centred);
    }

    // --- stone ring and big moon whose light follows the encoder
    drawStoneRing (g, c, r * 0.84f, r * 0.60f, 36);
    drawMoon (g, c, r * 0.56f, angle, 0.45f);

    // pointer
    const float pr = r * 0.72f;
    const auto p = c.translated (std::sin (angle) * pr, -std::cos (angle) * pr);
    Path dot;
    dot.addEllipse (Rectangle<float> (r * 0.075f, r * 0.075f).withCentre (p));
    DropShadow (morphColour (value), (int) (r * 0.12f), {}).drawForPath (g, dot);
    g.setColour (Colours::white);
    g.fillPath (dot);

    paintLearnHalo (g, host, index, area.expanded (6.0f), true);

    // readout
    auto bottom = getLocalBounds().toFloat().removeFromBottom (34);
    g.setColour (palette::text);
    g.setFont (uiFont (14.0f, true));
    g.drawText (describe (value), bottom.removeFromTop (18), Justification::centred);

    const auto m = host.getMidiLearn().getMapping (index);
    g.setFont (uiFont (11.0f, true));
    if (host.getMidiLearn().getLearningParam() == index)
    {
        g.setColour (palette::accentPink);
        g.drawText ("LEARNING...", bottom, Justification::centred);
    }
    else if (m.mapped)
    {
        g.setColour (palette::stoneLight.withAlpha (0.85f));
        g.drawText ("MORPH  " + ccLabel (m), bottom, Justification::centred);
    }
    else
    {
        g.setColour (palette::textDim);
        g.drawText ("MORPH  -  endless", bottom, Justification::centred);
    }
}

void MorphKnob::nudge (float delta, bool asGesture)
{
    float v = value + delta;
    v -= std::floor (v);
    if (asGesture) attachment.setValueAsPartOfGesture (v);
    else           attachment.setValueAsCompleteGesture (v);
}

void MorphKnob::mouseDown (const MouseEvent& e)
{
    swallowing = handleLearnMouseDown (host, index, *this, e);
    if (swallowing) return;
    dragging = true;
    lastDrag = e.position;
    attachment.beginGesture();
}

void MorphKnob::mouseDrag (const MouseEvent& e)
{
    if (swallowing || ! dragging) return;
    const auto d = e.position - lastDrag;
    lastDrag = e.position;
    // one full revolution per ~420 px of drag (up / right = clockwise)
    float delta = (d.x - d.y) / 420.0f;
    if (e.mods.isShiftDown()) delta *= 0.2f;
    nudge (delta, true);
}

void MorphKnob::mouseUp (const MouseEvent&)
{
    if (dragging) attachment.endGesture();
    dragging = false;
    swallowing = false;
}

void MorphKnob::mouseDoubleClick (const MouseEvent& e)
{
    if (host.learnModeActive() || e.mods.isPopupMenu()) return;
    // jump to the next engine's centre
    const float next = (std::floor (value * 3.0f + 1.0e-3f) + 1.0f) / 3.0f;
    attachment.setValueAsCompleteGesture (next - std::floor (next));
}

void MorphKnob::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    float delta = (std::abs (w.deltaY) > 0.0f ? w.deltaY : -w.deltaX) * (w.isReversed ? -1.0f : 1.0f) * 0.08f;
    if (e.mods.isShiftDown()) delta *= 0.2f;
    nudge (delta, false);
}

//==============================================================================
MutaverbsEditor::MutaverbsEditor (MutaverbsProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      morph     (*this, p.state),
      decay     (*this, p.state, params::decay,     "Decay"),
      damping   (*this, p.state, params::damping,   "Damping"),
      diffusion (*this, p.state, params::diffusion, "Diffusion"),
      shimmer   (*this, p.state, params::shimmer,   "Shimmer"),
      drive     (*this, p.state, params::drive,     "Drive"),
      mix       (*this, p.state, params::mix,       "Mix"),
      output    (*this, p.state, params::output,    "Output"),
      freeze    (*this, p.midiLearn.indexOf (params::freeze),  "Freeze"),
      vintage   (*this, p.midiLearn.indexOf (params::vintage), "Vintage")
{
    setLookAndFeel (&lnf);

    for (auto* c : std::initializer_list<Component*> { &morph, &decay, &damping, &diffusion, &shimmer,
                                                       &drive, &mix, &output, &freeze, &vintage, &learnButton })
        addAndMakeVisible (c);

    freezeAttach  = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.state, params::freeze, freeze);
    vintageAttach = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.state, params::vintage, vintage);

    learnButton.setClickingTogglesState (true);
    learnButton.onClick = [this]
    {
        if (! learnButton.getToggleState())
            processor.midiLearn.cancelLearning();
        repaint();
    };

    freeze.setTooltip ("Freeze the tank (Elements-style infinite hold)");
    vintage.setTooltip ("Emulate each module's tank bit depth (Clouds 12-bit, Beads/Elements 16-bit)");
    learnButton.setTooltip ("Click a control, then move a knob on your MIDI controller. Or right-click any control.");

    setWantsKeyboardFocus (true);
    setSize (editorW, editorH);
    startTimerHz (30);
}

MutaverbsEditor::~MutaverbsEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void MutaverbsEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (66);
    learnButton.setBounds (header.removeFromRight (150).reduced (14, 17));
    vintage.setBounds (header.removeFromRight (128).reduced (8, 17));

    statusArea = r.removeFromBottom (96);

    r.reduce (20, 6);
    morphPanel = r.removeFromLeft (318);
    r.removeFromLeft (16);
    knobPanel = r;

    morph.setBounds (morphPanel.reduced (10, 12));

    auto k = knobPanel.reduced (10, 10);
    auto row1 = k.removeFromTop (k.getHeight() / 2);
    auto row2 = k;
    const int w = row1.getWidth() / 4;

    KnobUnit* top[] = { &decay, &damping, &diffusion, &shimmer };
    for (auto* u : top) u->setBounds (row1.removeFromLeft (w).reduced (4, 2));

    KnobUnit* bot[] = { &drive, &mix, &output };
    for (auto* u : bot) u->setBounds (row2.removeFromLeft (w).reduced (4, 2));
    freeze.setBounds (row2.withSizeKeepingCentre (jmin (row2.getWidth() - 8, 116), 44));

    renderBackground();
}

void MutaverbsEditor::renderBackground()
{
    const float scale = (float) Desktop::getInstance().getGlobalScaleFactor() * 2.0f;
    const int W = getWidth(), H = getHeight();
    background = Image (Image::ARGB, roundToInt (W * scale), roundToInt (H * scale), true);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (scale));

    const float w = (float) W, h = (float) H;

    // sky
    g.setGradientFill (ColourGradient (palette::skyTop, 0, 0, palette::skyLow, 0, h * 0.85f, false));
    g.fillAll();
    {
        ColourGradient mid (palette::skyMid.withAlpha (0.0f), 0, 0, palette::skyMid.withAlpha (0.0f), 0, h, false);
        mid.addColour (0.45, palette::skyMid.withAlpha (0.7f));
        g.setGradientFill (mid);
        g.fillAll();
    }

    // nebula clouds
    struct Blob { float x, y, rx, ry; Colour c; float a; };
    const Blob blobs[] = {
        { 0.18f, 0.22f, 0.32f, 0.22f, palette::nebulaPink,   0.42f },
        { 0.08f, 0.40f, 0.22f, 0.18f, palette::nebulaPink,   0.30f },
        { 0.34f, 0.12f, 0.25f, 0.16f, palette::nebulaViolet, 0.45f },
        { 0.70f, 0.30f, 0.30f, 0.20f, palette::nebulaViolet, 0.30f },
        { 0.88f, 0.12f, 0.18f, 0.14f, palette::nebulaPink,   0.18f },
        { 0.55f, 0.55f, 0.40f, 0.16f, palette::nebulaViolet, 0.22f },
    };
    for (auto& b : blobs)
    {
        const float cx = b.x * w, cy = b.y * h;
        ColourGradient grad (b.c.withAlpha (b.a), cx, cy, b.c.withAlpha (0.0f), cx + b.rx * w, cy, true);
        g.setGradientFill (grad);
        g.fillEllipse (cx - b.rx * w, cy - b.ry * h * 1.6f, b.rx * w * 2, b.ry * h * 3.2f);
    }

    // stars
    Random rng (20141128);
    for (int i = 0; i < 260; ++i)
    {
        const float x = rng.nextFloat() * w;
        const float y = rng.nextFloat() * h * 0.82f;
        const float s = 0.4f + rng.nextFloat() * rng.nextFloat() * 1.9f;
        const float a = 0.35f + rng.nextFloat() * 0.65f;
        g.setColour (Colours::white.withAlpha (a));
        g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
        if (s > 1.7f)
        {
            g.setColour (palette::stoneLight.withAlpha (a * 0.6f));
            g.drawLine (x - s * 2.5f, y, x + s * 2.5f, y, 0.6f);
            g.drawLine (x, y - s * 2.5f, x, y + s * 2.5f, 0.6f);
        }
    }

    // distant moons
    drawMoon (g, { w * 0.585f, 36.0f }, 21.0f, -2.1f, 0.62f);
    drawMoon (g, { w * 0.535f, 18.0f }, 6.0f, -2.3f, 0.7f, false);
    drawMoon (g, { w * 0.630f, 14.0f }, 4.0f, -2.0f, 0.7f, false);

    // --- moonlit ruins along the bottom -------------------------------------
    const float groundY = h - 34.0f;

    // floor
    g.setGradientFill (ColourGradient (palette::stone.withAlpha (0.85f), 0, groundY,
                                       palette::stoneDark, 0, h, false));
    g.fillRect (0.0f, groundY, w, h - groundY);
    g.setColour (palette::stoneLight.withAlpha (0.55f));
    g.drawLine (0, groundY, w, groundY, 1.2f);
    for (int i = 0; i < 14; ++i)  // flagstone seams
    {
        const float x = (float) i / 13.0f * w;
        g.setColour (palette::stoneDeep.withAlpha (0.35f));
        g.drawLine (x, groundY, x + (x - w * 0.5f) * 0.25f, h, 1.0f);
    }

    // columns: x, width, height, broken?
    Random cr (1977);
    float x = -10.0f;
    while (x < w)
    {
        const float cw = 16.0f + cr.nextFloat() * 14.0f;
        const float ch = 22.0f + cr.nextFloat() * cr.nextFloat() * 40.0f;  // stay below the panels
        const bool broken = cr.nextFloat() < 0.65f;
        const float top = groundY - ch;

        Path col;
        col.startNewSubPath (x, groundY);
        col.lineTo (x, top + 4);
        if (broken)
        {
            // jagged break
            const int teeth = 3 + cr.nextInt (3);
            for (int t = 1; t <= teeth; ++t)
                col.lineTo (x + cw * (float) t / (float) teeth, top + cr.nextFloat() * 9.0f);
        }
        else
        {
            col.lineTo (x - 3, top + 4);
            col.lineTo (x - 3, top);
            col.lineTo (x + cw + 3, top);
            col.lineTo (x + cw + 3, top + 4);
            col.lineTo (x + cw, top + 4);
        }
        col.lineTo (x + cw, groundY);
        col.closeSubPath();

        g.setGradientFill (ColourGradient (palette::stoneLight, x, top, palette::stoneMid, x + cw, groundY, false));
        g.fillPath (col);

        // fluting
        g.setColour (palette::stoneDark.withAlpha (0.35f));
        for (int f = 1; f < 4; ++f)
            g.drawLine (x + cw * f / 4.0f, top + 10, x + cw * f / 4.0f, groundY - 2, 0.8f);

        g.setColour (palette::stoneDeep.withAlpha (0.6f));
        g.strokePath (col, PathStrokeType (1.0f));

        // the occasional fallen block
        if (cr.nextFloat() < 0.35f)
        {
            const float bw = 14.0f + cr.nextFloat() * 18.0f, bh = 7.0f + cr.nextFloat() * 7.0f;
            const float bx = x + cw + 4.0f + cr.nextFloat() * 10.0f;
            Rectangle<float> blk (bx, groundY - bh + 2, bw, bh);
            g.setGradientFill (ColourGradient (palette::stoneLight, bx, blk.getY(), palette::stoneMid, bx, blk.getBottom(), false));
            g.fillRect (blk);
            g.setColour (palette::stoneDeep.withAlpha (0.6f));
            g.drawRect (blk, 1.0f);
        }

        x += cw + 26.0f + cr.nextFloat() * 46.0f;
    }

    // mist over the ruins
    g.setGradientFill (ColourGradient (palette::skyLow.withAlpha (0.0f), 0, groundY - 90,
                                       palette::nebulaViolet.withAlpha (0.25f), 0, groundY, false));
    g.fillRect (0.0f, groundY - 90, w, 90.0f);

    // --- panels ---------------------------------------------------------------
    auto drawPanel = [&] (Rectangle<int> rr)
    {
        auto p = rr.toFloat();
        Path pp;
        pp.addRoundedRectangle (p, 14.0f);
        DropShadow (Colours::black.withAlpha (0.5f), 18, { 0, 6 }).drawForPath (g, pp);
        g.setGradientFill (ColourGradient (palette::panel.withAlpha (0.62f), 0, p.getY(),
                                           palette::stoneDeep.withAlpha (0.55f), 0, p.getBottom(), false));
        g.fillPath (pp);
        g.setColour (palette::stone.withAlpha (0.45f));
        g.strokePath (pp, PathStrokeType (1.2f));
        // capital moulding along the top, like a lintel
        g.setColour (palette::stoneLight.withAlpha (0.25f));
        g.drawLine (p.getX() + 14, p.getY() + 6, p.getRight() - 14, p.getY() + 6, 1.0f);
    };
    drawPanel (morphPanel);
    drawPanel (knobPanel);

    // --- title ----------------------------------------------------------------
    {
        GlyphArrangement ga;
        ga.addLineOfText (uiFont (34.0f, true), "MUTAVERBS", 28.0f, 44.0f);
        Path titlePath;
        ga.createPath (titlePath);
        DropShadow (palette::accentPink.withAlpha (0.7f), 14, {}).drawForPath (g, titlePath);
        g.setGradientFill (ColourGradient (palette::stoneLight, 0, 18, palette::stone, 0, 46, false));
        g.fillPath (titlePath);

        g.setColour (palette::textDim);
        g.setFont (uiFont (12.5f));
        g.drawText ("beads  /  clouds  /  elements",
                    Rectangle<float> (232.0f, 26.0f, 200.0f, 20.0f), Justification::centredLeft);
    }
}

void MutaverbsEditor::paint (Graphics& g)
{
    g.drawImage (background, getLocalBounds().toFloat());
}

void MutaverbsEditor::paintOverChildren (Graphics& g)
{
    // status strip over the ruins
    auto s = statusArea.toFloat().removeFromBottom (30).reduced (20, 4);
    g.setColour (palette::skyTop.withAlpha (0.55f));
    g.fillRoundedRectangle (s, 8.0f);
    const bool armed = processor.midiLearn.getLearningParam() >= 0;
    g.setColour (armed ? palette::accentPink : palette::text.withAlpha (0.9f));
    g.setFont (uiFont (12.5f, armed));
    g.drawText (statusText(), s.reduced (12, 0), Justification::centredLeft);
}

String MutaverbsEditor::statusText() const
{
    auto& ml = processor.midiLearn;
    const int armed = ml.getLearningParam();
    if (armed >= 0)
        return "Move a knob or fader on your controller to assign it to " + ml.getParamName (armed).toUpperCase()
               + "   (Esc to cancel)";

    String s = learnModeActive() ? "MIDI LEARN: click any control, then move a controller."
                                 : "Drag the moon to morph between reverbs (endless). Right-click any control for MIDI learn.";
    const int act = ml.getLastActivity();
    if (act >= 0)
        s << "      last CC " << (act & 0xff) << " / ch " << (act >> 8);
    return s;
}

bool MutaverbsEditor::keyPressed (const KeyPress& k)
{
    if (k == KeyPress::escapeKey)
    {
        processor.midiLearn.cancelLearning();
        learnButton.setToggleState (false, sendNotification);
        return true;
    }
    return false;
}

//==============================================================================
void MutaverbsEditor::armLearn (int paramIndex)
{
    auto& ml = processor.midiLearn;
    if (ml.getLearningParam() == paramIndex) ml.cancelLearning();
    else                                     ml.startLearning (paramIndex);
    repaint();
}

void MutaverbsEditor::showMidiMenu (int paramIndex, Component& target)
{
    auto& ml = processor.midiLearn;
    const auto m = ml.getMapping (paramIndex);
    const bool armed = ml.getLearningParam() == paramIndex;

    PopupMenu menu;
    menu.addSectionHeader (ml.getParamName (paramIndex).toUpperCase() + (m.mapped ? "   -   " + ccLabel (m) : String()));
    menu.addItem (1, armed ? "Cancel MIDI Learn" : "MIDI Learn");
    menu.addItem (2, "Clear mapping", m.mapped);

    PopupMenu modes;
    modes.addItem (10, "Absolute (0-127)",                     m.mapped, m.mode == MidiLearn::Mode::Absolute);
    modes.addItem (11, "Relative - endless encoder (64 = 0)",  m.mapped, m.mode == MidiLearn::Mode::RelativeOffset64);
    modes.addItem (12, "Relative - endless encoder (2's comp)", m.mapped, m.mode == MidiLearn::Mode::RelativeTwosComplement);
    menu.addSubMenu ("CC mode", modes, m.mapped);

    menu.addSeparator();
    menu.addItem (20, "Clear all MIDI mappings");

    SafePointer<MutaverbsEditor> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (&target),
                        [safe, paramIndex] (int result)
                        {
                            if (safe == nullptr || result == 0) return;
                            auto& learn = safe->processor.midiLearn;
                            switch (result)
                            {
                                case 1:  safe->armLearn (paramIndex); break;
                                case 2:  learn.clearMapping (paramIndex); break;
                                case 10: learn.setMode (paramIndex, MidiLearn::Mode::Absolute); break;
                                case 11: learn.setMode (paramIndex, MidiLearn::Mode::RelativeOffset64); break;
                                case 12: learn.setMode (paramIndex, MidiLearn::Mode::RelativeTwosComplement); break;
                                case 20: learn.clearAll(); break;
                                default: break;
                            }
                            safe->repaint();
                        });
}

void MutaverbsEditor::timerCallback()
{
    auto& ml = processor.midiLearn;
    const int learning = ml.getLearningParam();
    const uint32_t cc = ml.getChangeCount();

    if (learning >= 0 || learnModeActive())
    {
        pulse = 0.5f + 0.5f * std::sin ((float) Time::getMillisecondCounterHiRes() * 0.006f);
        repaint();
    }
    else if (cc != lastChangeCount || learning != lastLearning)
    {
        repaint();
    }

    // (Global learn mode stays on after each assignment so several controls can be
    //  mapped in a row; click MIDI LEARN again or press Esc to leave it.)

    lastChangeCount = cc;
    lastLearning = learning;

    const auto status = statusText();
    if (status != lastStatus)
    {
        lastStatus = status;
        repaint (statusArea);
    }
}
