#include <SurgeUI/SurgeLookAndFeel.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace surge
{
SurgeLookAndFeel::SurgeLookAndFeel()
{
    active = Theme::defaultTheme();
    ThemeManager::get().add (this);
}

// Must unregister: the manager keeps raw pointers and calls applyTheme on
// them. Without this, closing a plugin window left a dangling client behind,
// and the next setTheme (for example when a second instance opened) called
// through freed memory - that was the REAPER crash.
SurgeLookAndFeel::~SurgeLookAndFeel()
{
    ThemeManager::get().remove (this);
}

void SurgeLookAndFeel::applyTheme (const Theme& t)
{
    active = t;

    // A light theme (tile): metal cannot glow — it has to be an outline. This
    // is decided by the background's brightness, not the theme's name: a name is
    // free text, brightness is a property of the palette.
    lightTheme = t.bg.getPerceivedBrightness() > 0.55f;
    if (lightTheme)
    {
        active.metalHi = t.metalHi.darker (0.05f);
        active.metalLo = t.text.interpolatedWith (t.metalLo, 0.35f);
        active.glass = t.panel;
        active.keyWhite = t.panelHi;
    }

    // Sliders, text boxes and drop-downs read their colours from the theme,
    // not from LookAndFeel_V4 defaults (that is where the system blue came
    // from: thumb, track and the outline of a text box).
    setColour (juce::Slider::thumbColourId,                 t.metalHi.withAlpha (0.85f));
    setColour (juce::Slider::trackColourId,                 t.grip.withAlpha (0.55f));
    setColour (juce::Slider::backgroundColourId,            t.track);
    setColour (juce::Slider::rotarySliderFillColourId,      t.trem);
    setColour (juce::Slider::rotarySliderOutlineColourId,   t.metalLo);
    setColour (juce::Slider::textBoxTextColourId,           t.text);
    setColour (juce::Slider::textBoxBackgroundColourId,     t.panel);
    setColour (juce::Slider::textBoxHighlightColourId,      t.trem.withAlpha (0.35f));
    setColour (juce::Slider::textBoxOutlineColourId,        t.stroke);
    // A light theme: the field is lighter than the panel and the text is dark.
    // Darkening with panelHi.darker(0.35) only worked for dark themes — on
    // Clinical it produced a grey rectangle with light text.
    const auto fieldBg = lightTheme ? t.panelHi : t.panelHi.darker (0.35f);
    setColour (juce::TextEditor::backgroundColourId,        fieldBg);
    setColour (juce::TextEditor::textColourId,              t.text);
    setColour (juce::TextEditor::highlightColourId,         t.selection);
    setColour (juce::TextEditor::highlightedTextColourId,   t.text);
    setColour (juce::TextEditor::outlineColourId,           t.stroke);
    setColour (juce::TextEditor::focusedOutlineColourId,    t.trem);
    setColour (juce::TextButton::buttonColourId,            t.btn);
    setColour (juce::TextButton::buttonOnColourId,          t.btnHi);
    setColour (juce::TextButton::textColourOffId,           t.text);
    setColour (juce::TextButton::textColourOnId,            t.text);
    setColour (juce::ComboBox::backgroundColourId,          t.panel);
    setColour (juce::ComboBox::textColourId,                t.text);
    setColour (juce::ComboBox::outlineColourId,             t.stroke);
    setColour (juce::ComboBox::arrowColourId,               t.textDim);
    setColour (juce::ComboBox::focusedOutlineColourId,      t.stroke.brighter (0.35f));
    setColour (juce::PopupMenu::backgroundColourId,         t.panelHi);
    setColour (juce::PopupMenu::textColourId,               t.text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.trem.withAlpha (0.28f));
    setColour (juce::PopupMenu::highlightedTextColourId,    t.text);
    setColour (juce::Label::textColourId,                   t.text);
    setColour (juce::ToggleButton::textColourId,            t.text);
    setColour (juce::ToggleButton::tickColourId,            t.trem);
    setColour (juce::TabbedComponent::backgroundColourId,   t.panel);
    setColour (juce::TabbedComponent::outlineColourId,      t.stroke);
    setColour (juce::TabbedButtonBar::tabOutlineColourId,   t.stroke);
    setColour (juce::TabbedButtonBar::frontOutlineColourId, t.trem.withAlpha (0.6f));
    setColour (juce::TabbedButtonBar::tabTextColourId,      t.textDim);
    setColour (juce::TabbedButtonBar::frontTextColourId,    t.text);
    setColour (juce::ScrollBar::thumbColourId,              t.metalHi.withAlpha (0.45f));
    setColour (juce::ScrollBar::trackColourId,              t.track);
    setColour (juce::ListBox::backgroundColourId,           t.panel);
    setColour (juce::ListBox::outlineColourId,              t.stroke);
    setColour (juce::TextEditor::backgroundColourId,        fieldBg);

    // Selection in lists and tables, the scroll thumb and the menu highlight:
    // without them ListBox/ScrollBar/ComboBox took system blue colours that read
    // as foreign in this palette.
    setColour (juce::ListBox::textColourId,                 t.text);
    setColour (juce::TextEditor::highlightedTextColourId,   t.text);
    setColour (juce::PopupMenu::backgroundColourId,         t.panelHi);
    setColour (juce::PopupMenu::headerTextColourId,         t.textDim);
    setColour (juce::ProgressBar::backgroundColourId,       t.track.brighter (0.09f));
    setColour (juce::ProgressBar::foregroundColourId,       t.grip);
    setColour (juce::ColourSelector::backgroundColourId,    t.panel);
    setColour (juce::ColourSelector::labelTextColourId,     t.text);
    setColour (juce::TreeView::backgroundColourId,          t.panel);
    setColour (juce::TextButton::textColourOffId,           t.text);
    setColour (juce::ListBox::outlineColourId,              t.stroke);
    setColour (juce::ScrollBar::thumbColourId,              t.scrollThumb);
    setColour (juce::ScrollBar::trackColourId,              t.track);

    // setColour only stores colours inside the LookAndFeel. Components that
    // already exist keep their own cache and never hear about the change — they
    // need lookAndFeelChanged(). Desktop::getComponents() returns top-level
    // windows only, so the whole tree is walked recursively.
    for (int i = 0; i < juce::Desktop::getInstance().getNumComponents(); ++i)
        if (auto* comp = juce::Desktop::getInstance().getComponent (i))
            notifyThemeChanged (*comp);
}

void SurgeLookAndFeel::notifyThemeChanged (juce::Component& c) const
{
    if (&c.getLookAndFeel() == this)
        c.sendLookAndFeelChange();

    for (auto* child : c.getChildren())
        notifyThemeChanged (*child);

    c.repaint();
}

void SurgeLookAndFeel::paintPlate (juce::Graphics& g, juce::Rectangle<float> r) const
{
    juce::ColourGradient gr (active.panel.brighter (0.05f), r.getX(), r.getY(),
                             active.panel.darker (0.12f), r.getX(), r.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r, metrics.plateRadius);
    g.setColour (active.stroke.withAlpha (0.9f));
    g.drawRoundedRectangle (r.reduced (0.5f), metrics.plateRadius, 1.0f);
    g.setColour (active.metalHi.withAlpha (0.06f));
    g.drawRoundedRectangle (r.reduced (1.5f), metrics.plateRadius - 1.0f, 1.0f);
    g.setColour (active.metalLo.withAlpha (0.22f));
    g.fillEllipse (r.getX() - r.getWidth() * 0.18f, r.getBottom() - r.getHeight() * 0.42f,
                   r.getWidth() * 0.55f, r.getHeight() * 0.50f);
}

void SurgeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float startAngle, float endAngle,
                                         juce::Slider& slider)
{
    const auto side = (float) juce::jmin (w, h);
    const auto cx = x + w * 0.5f, cy = y + h * 0.5f;
    const auto r = side * 0.5f - 2.0f;
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const auto angle = startAngle + pos * (endAngle - startAngle);
    const float arcW = juce::jmax (2.0f, r * metrics.knobArcThickness);
    const float arcR = r - arcW * 0.5f;

    juce::Path bg;
    bg.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (active.metalLo.withAlpha (0.85f));
    g.strokePath (bg, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path fg;
    fg.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, angle, true);
    g.setColour (accent.withMultipliedAlpha (0.95f));
    g.strokePath (fg, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (active.metalHi.withAlpha (0.30f));
    g.strokePath (fg, juce::PathStrokeType (arcW * 0.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = arcR - arcW * (1.0f + metrics.knobBodyInset);
    if (bodyR > 3.0f)
    {
        // A theme may supply a ready knob picture ("images": {"knob": ...}).
        // Then the body, bevel and highlight are not drawn: the sprite already
        // holds the material.
        if (const auto img = themeImage ("knob"); img.isValid())
        {
            const auto side2 = bodyR * 2.0f;
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (img, cx - bodyR, cy - bodyR, side2, side2,
                         0, 0, img.getWidth(), img.getHeight());
        }
        else
        {
        const juce::Rectangle<float> body (cx - bodyR, cy - bodyR, bodyR * 2, bodyR * 2);
        juce::ColourGradient metal (active.metalHi.withAlpha (lightTheme ? 0.85f : 0.16f),
                                    body.getX(), body.getY(),
                                    active.metalLo.withAlpha (lightTheme ? 0.40f : 0.55f),
                                    body.getRight(), body.getBottom(), false);
        g.setGradientFill (metal);
        g.fillEllipse (body);
        g.setColour (active.stroke.brighter (0.12f));
        g.drawEllipse (body.reduced (0.5f), 1.0f);
        g.setColour (active.metalLo.withAlpha (lightTheme ? 0.22f : 0.35f));
        g.fillEllipse (body.reduced (bodyR * (lightTheme ? 0.46f : 0.30f)));

        juce::Path spec;
        spec.addCentredArc (cx, cy, bodyR - 0.8f, bodyR - 0.8f, 0.0f,
                            juce::MathConstants<float>::pi * 1.05f,
                            juce::MathConstants<float>::pi * 1.55f, true);
        g.setColour (active.metalHi.withAlpha (0.42f));
        g.strokePath (spec, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    const float pOut = bodyR * 0.96f, pIn = bodyR * 0.42f;
    const float px0 = cx + std::sin (angle) * pIn, py0 = cy - std::cos (angle) * pIn;
    const float px1 = cx + std::sin (angle) * pOut, py1 = cy - std::cos (angle) * pOut;
    g.setColour (active.metalLo.withAlpha (0.45f));
    g.drawLine (px0 + 1.0f, py0 + 1.0f, px1 + 1.0f, py1 + 1.0f, 2.4f);
    g.setColour (active.text);
    g.drawLine (px0, py0, px1, py1, 2.0f);
}

// The theme's image for an element. An empty Image means "draw procedurally".
// The cache is dropped on a theme change: files are read once, not per frame.
juce::Image SurgeLookAndFeel::themeImage (const juce::String& element) const
{
    if (imageCacheTheme != active.name)
    {
        imageCache.clear();
        imageCacheTheme = active.name;
    }

    if (auto it = imageCache.find (element); it != imageCache.end())
        return it->second;

    juce::Image img;
    if (const auto f = active.imageFor (element); f.existsAsFile())
        if (auto parsed = juce::ImageFileFormat::loadFrom (f); parsed.isValid())
            img = parsed;

    imageCache[element] = img;
    return img;
}

// One ball for everything: switch, checkbox and slider handle. A sphere with a
// dark bevel, a metal gradient and a light highlight on top.
void SurgeLookAndFeel::paintKnobBall (juce::Graphics& g, juce::Rectangle<float> area,
                                      bool on, bool hot) const
{
    // The same constants as the switch's ball: 0.55 → 0.85 metal and a bevel in
    // tickColourId. Otherwise checkbox and slider looked lighter and more tinny
    // than the switch, which reads as brass.
    juce::ColourGradient kg (active.metalHi.withAlpha (hot ? 0.85f : 0.55f),
                             area.getX(), area.getY(),
                             active.metalLo.withAlpha (0.85f),
                             area.getRight(), area.getBottom(), false);
    g.setGradientFill (kg);
    g.fillEllipse (area);
    g.setColour (on ? active.trem : active.textDim.withAlpha (0.5f));
    g.drawEllipse (area.reduced (0.5f), 1.0f);
}

void SurgeLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool)
{
    // Two different looks for one ToggleButton class:
    //   • switch — when the button has a caption next to it (module panels):
    //     a fixed-width slot and a ball, as in TrePan;
    //   • checkbox — when it is a Radio/Option in a group: a ring with a ball
    //     inside, the caption to the right of the ring.
    // The slot used to stretch across all 90 px and the checkbox read as two
    // capsules in a row. The checkbox width is limited below.

    auto bounds = b.getLocalBounds().toFloat();

    // A switch is a compact button (width no more than four heights).
    // A checkbox is a wide row with its caption on the right.
    const bool isSwitch = bounds.getWidth() <= bounds.getHeight() * 4.0f;

    if (isSwitch)
    {
        // A bare switch without a caption: the slot takes the full width.
        drawSwitch (g, bounds, b.getToggleState(), hover, b);
        return;
    }

    // Checkbox: a ring with a ball on the left, the caption on the right.
    const float side = juce::jmin (bounds.getHeight() - 2.0f, 16.0f);
    auto ring = juce::Rectangle<float> (side, side).withCentre (
        {bounds.getX() + side * 0.5f + 1.0f, bounds.getCentreY()});

    g.setColour (lightTheme ? active.track
                            : active.metalLo.withAlpha (0.70f));
    g.fillEllipse (ring);
    g.setColour (b.getToggleState() ? active.grip
                                    : active.stroke.brighter (hover ? 0.30f : 0.10f));
    g.drawEllipse (ring.reduced (0.5f), 1.3f);

    if (b.getToggleState())
    {
        const float ball = side - 5.0f;
        paintKnobBall (g, juce::Rectangle<float> (ball, ball).withCentre (ring.getCentre()),
                       true, hover);
    }

    g.setColour (b.findColour (juce::ToggleButton::textColourId));
    g.setFont (active.font ("body", juce::jmin (14.0f, bounds.getHeight() * 0.68f)));
    g.drawFittedText (b.getButtonText(),
                      b.getLocalBounds().withTrimmedLeft (juce::roundToInt (side) + 8)
                                         .withTrimmedRight (2),
                      juce::Justification::centredLeft, 1);
}

void SurgeLookAndFeel::drawSwitch (juce::Graphics& g, juce::Rectangle<float> area,
                                   bool on, bool hover, const juce::ToggleButton& b) const
{
    // Verbatim from TrePan: a sunken slot, a metal "rocking" ball and a dim
    // brass dot on the lit side.
    area = area.reduced (0.5f);
    const float h = area.getHeight();
    const float r = h * 0.5f;

    g.setColour (lightTheme ? active.track
                            : active.metalLo.withAlpha (0.75f));
    g.fillRoundedRectangle (area, r);
    g.setColour (lightTheme ? active.stroke
                            : active.stroke.brighter (hover ? 0.30f : 0.10f));
    g.drawRoundedRectangle (area, r, 1.0f);
    if (lightTheme)
    {
        // An inner shadow: on white, the slot looks like a sticker without it.
        g.setColour (active.metalLo.withAlpha (hover ? 0.18f : 0.10f));
        g.drawRoundedRectangle (area.reduced (1.0f, 2.0f), r - 1.0f, 1.0f);
    }

    const float knobR = r - 2.0f;
    const float knobX = on ? area.getRight() - r : area.getX() + r;
    const juce::Rectangle<float> knob (knobX - knobR, area.getCentreY() - knobR,
                                       knobR * 2.0f, knobR * 2.0f);

    juce::ColourGradient kg (active.metalHi.withAlpha (0.55f), knob.getX(), knob.getY(),
                             active.metalLo.withAlpha (lightTheme ? 0.95f : 0.85f),
                             knob.getRight(), knob.getBottom(), false);
    g.setGradientFill (kg);
    g.fillEllipse (knob);
    g.setColour (on ? b.findColour (juce::ToggleButton::tickColourId)
                    : active.textDim.withAlpha (0.5f));
    g.drawEllipse (knob.reduced (0.5f), 1.0f);

    if (on)
    {
        g.setColour (active.trem.withAlpha (0.65f));
        g.fillEllipse (area.getRight() - 4.0f, area.getCentreY() - 1.5f, 3.0f, 3.0f);
    }
}

void SurgeLookAndFeel::drawTickBox (juce::Graphics& g, juce::Component& c,
                                    float x, float y, float w, float h,
                                    bool ticked, bool enabled,
                                    bool hover, bool down)
{
    // Called only from the V4 path (CheckBox and the like): a ring with a ball.
    juce::ignoreUnused (down, enabled, c);
    if (w <= 0.0f || h <= 0.0f) return;

    const float side = juce::jmin (w, h);
    auto ring = juce::Rectangle<float> (side, side).withCentre (
        juce::Point<float> (x + w * 0.5f, y + h * 0.5f));

    g.setColour (lightTheme ? active.track
                            : active.metalLo.withAlpha (0.70f));
    g.fillEllipse (ring);
    g.setColour (ticked ? active.grip : active.stroke.brighter (hover ? 0.30f : 0.10f));
    g.drawEllipse (ring.reduced (0.5f), 1.3f);

    if (ticked)
    {
        const float ball = side - 5.0f;
        paintKnobBall (g, juce::Rectangle<float> (ball, ball).withCentre (ring.getCentre()),
                       true, hover);
    }
}

void SurgeLookAndFeel::drawLinearSliderBackground (juce::Graphics& g, int x, int y, int w, int h,
                                                   float, float, float, juce::Slider::SliderStyle,
                                                   juce::Slider&)
{
    // Thin track from the theme: a dark recess with a single outline, the same
    // weight as a text field border. Before, LookAndFeel_V4 painted a thick
    // system-blue rail that read as a different product in this palette.
    // The track sat at lum 14 on a panel at lum 25: 11 levels of contrast, and
    // a 4 px line that JUCE clipped to a partial repaint. It read as absent.
    // It is now drawn as a recessed groove: a dark trough with a light rim,
    // so the line exists whether or not anything is filled.
    // Intentionally empty: everything is drawn in drawLinearSlider below.
    // JUCE calls this BEFORE drawLinearSlider, so painting a track here put a
    // flat bar under the groove and the filled part, and the line looked
    // inconsistent — present at 33 %, gone at 0.
    juce::ignoreUnused (g, x, y, w, h);
}

void SurgeLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float, float, juce::Slider::SliderStyle style,
                                         juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0.0f, 1.0f, style, slider);
        return;
    }

    // JUCE has already removed the value box from this rect
    // (LookAndFeel_V2::getSliderLayout does sliderBounds.removeFromRight),
    // so the track uses the whole width it is given. Trimming it again made
    // the line stop short of the thumb.
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const bool vertical = style == juce::Slider::LinearVertical;

    // The groove used to be active.track.darker(0.35f): #0a0908 on a #1a1917
    // panel, which is invisible. Only the filled part showed, so a slider at
    // its minimum looked like it had no line at all. The groove is now the
    // stroke colour, clear at any value.
    const float trackH = juce::jmin (10.0f, juce::jmax (5.0f, area.getHeight() * 0.30f));
    auto track = vertical ? area.withSizeKeepingCentre (trackH, area.getHeight() - 8.0f)
                          : area.withSizeKeepingCentre (area.getWidth() - 8.0f, trackH);

    // The groove must read at EVERY value, including zero where the filled
    // part has no width. active.track (#0f0e0d) is DARKER than the #1a1917
    // panel, so a rail filled with it disappeared and only the brass fill was
    // left — which is exactly what the screenshots showed. The rail is now a
    // solid mid tone plus its own outline: visible with nothing filled.
    g.setColour (active.textDim.withAlpha (0.55f));
    g.fillRoundedRectangle (track, trackH * 0.5f);
    g.setColour (active.textDim.withAlpha (0.85f));
    g.drawRoundedRectangle (track.reduced (0.5f), trackH * 0.5f, 1.0f);

    // The filled part is the palette's brass (grip), not trem: the module's
    // yellow accent read as a foreign colour on a neutral slider.
    if (pos > track.getX() + 0.5f)
    {
        auto filled = vertical ? track.withTop (pos) : track.withRight (pos);
        g.setColour (active.grip.withMultipliedAlpha (0.85f));
        g.fillRoundedRectangle (filled, trackH * 0.5f);
    }

    // The slider handle is the same ball as in the switch and the checkbox.
    const float d = juce::jmax (12.0f, juce::jmin (area.getHeight() - 4.0f, 16.0f));
    const auto centre = vertical ? juce::Point<float> (area.getCentreX(), pos)
                                 : juce::Point<float> (pos, track.getCentreY());
    const bool hot = slider.isMouseOverOrDragging();
    paintKnobBall (g, juce::Rectangle<float> (d, d).withCentre (centre), true, hot);
}

juce::Rectangle<float> SurgeLookAndFeel::buttonPlate (const juce::Button& b)
{
    // The same inset on both axes: reduced(3, 2) gave 22x24, and the "square"
    // header buttons were two pixels taller than wide. Forcing a square here is
    // NOT allowed: buttonPlate also paints wide buttons ("Pick colour…",
    // STATE) — they were cropped to a square and the text vanished. Squareness
    // comes from the component size itself (28x28).
    return b.getLocalBounds().toFloat().reduced (3.0f);
}

void SurgeLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                             const juce::Colour&, bool hover, bool down)
{
    auto r = buttonPlate (b);

    // A flat plate. A gradient with an inner glow made the button cast and
    // heavy: at 28 px it read as a slab rather than an icon. A flat fill, one
    // light line along the top edge and a thin frame give a "milled" button and
    // do not fight the glyph.
    const float radius = 5.0f;
    auto face = active.btn;
    if (down)       face = face.darker (0.16f);
    else if (hover) face = face.brighter (0.10f);

    g.setColour (face);
    g.fillRoundedRectangle (r, radius);

    g.setColour (active.metalHi.withAlpha (0.12f));
    g.drawHorizontalLine (juce::roundToInt (r.getY() + 1.0f),
                          r.getX() + radius, r.getRight() - radius);

    // The edge is lighter than a plain stroke: on a dark plate a thin frame got
    // lost, and a button with a small glyph (the dice) read as an empty spot.
    g.setColour (active.stroke.interpolatedWith (active.metalHi, 0.55f));
    g.drawRoundedRectangle (r, radius, 1.0f);
}

void SurgeLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b,
                                       bool, bool)
{
    // The text is rounded into the button plate and centred in it rather than
    // in the whole component bounds: otherwise a square header button reads
    // crooked.
    auto area = b.getLocalBounds().toFloat();
    auto plate = buttonPlate (b);
    const auto text = b.getButtonText();

    // A single-character button (↺ ↶ ↷ ?) is a glyph, not a word: the size is
    // taken from the plate almost to its full height, so the symbols read level
    // with the gear (which occupies 0.66 of the plate). Multi-character text
    // stays ordinary and is fitted to the width.
    const bool glyph = text.length() == 1
                       && ! juce::CharacterFunctions::isLetterOrDigit (text[0]);

    g.setColour (b.findColour (juce::TextButton::textColourOffId)
                     .withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.5f));

    if (glyph)
    {
        // The glyph takes 0.62 of the plate, not 0.92: at 0.92 the character hit
        // the frame and the button looked stuffed. 0.62 leaves the air that makes
        // a button an icon.
        g.setFont (active.font ("body",
                                juce::jlimit (11.0f, 22.0f, (float) plate.getHeight() * 0.62f),
                                true));
        g.drawText (text, plate.toNearestInt(), juce::Justification::centred, false);
    }
    else
    {
        g.setFont (getTextButtonFont (b, (int) plate.getHeight()));
        g.drawFittedText (text, plate.toNearestInt(), juce::Justification::centred, 1);
    }
    juce::ignoreUnused (area);
}

void SurgeLookAndFeel::drawProgressBar (juce::Graphics& g, juce::ProgressBar& bar,
                                        int width, int height, double progress,
                                        const juce::String& textToShow)
{
    // The slot matches the slider track: a dark nest with a 1 px stroke frame.
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    const float radius = (float) height * 0.5f;

    g.setColour (active.track.brighter (0.09f));
    g.fillRoundedRectangle (bounds, radius);
    g.setColour (active.stroke);
    g.drawRoundedRectangle (bounds, radius, 1.0f);

    // The fill is the palette's brass (grip), like the filled part of a slider.
    // No system blue: the colour comes from the palette, not from V4 defaults.
    if (progress > 0.0 && progress <= 1.0)
    {
        auto fill = bounds.reduced (1.0f);
        fill.setWidth (juce::jmax (radius * 2.0f, fill.getWidth() * (float) progress));
        g.setColour (active.grip.withMultipliedAlpha (0.72f));
        g.fillRoundedRectangle (fill, fill.getHeight() * 0.5f);
    }

    if (textToShow.isNotEmpty())
    {
        g.setColour (active.text);
        g.setFont (active.font ("body", (float) height * 0.58f));
        g.drawText (textToShow, 0, 0, width, height, juce::Justification::centred, false);
    }

    juce::ignoreUnused (bar);
}

void SurgeLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.5f);
    // A light theme: the field is light, otherwise "Init" was lost on a grey plate.
    g.setColour (lightTheme ? active.panelHi : active.metalLo.withAlpha (0.55f));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (active.stroke.brighter (box.hasKeyboardFocus (false) ? 0.35f : 0.10f));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    juce::Path tri;
    const float tx = (float) width - 11.0f, ty = height * 0.5f;
    tri.addTriangle (tx, ty - 2.0f, tx + 6.0f, ty - 2.0f, tx + 3.0f, ty + 2.0f);
    g.setColour (lightTheme ? active.text : active.textDim);
    g.fillPath (tri);
}

// Every interface font goes through the theme tokens: family and size
// multiplier are set in theme.json, so the handwriting changes without a rebuild.
juce::Font SurgeLookAndFeel::getLabelFont (juce::Label& label)
{
    // IMPORTANT: return the Label's own font. A fixed body/13 used to be
    // returned here and JUCE drew every caption at that size, ignoring
    // setFont — which is why the name in About could not become large no matter
    // what it was set to.
    return label.getFont();
}
juce::Font SurgeLookAndFeel::getComboBoxFont (juce::ComboBox&) { return active.font ("body", 13.0f); }
juce::Font SurgeLookAndFeel::getPopupMenuFont()                { return active.font ("body", 13.0f); }

juce::Font SurgeLookAndFeel::getTextButtonFont (juce::TextButton&, int height)
{
    // A text button: the size comes from the plate height. Large header glyphs
    // are measured separately in drawButtonText — a word must not swell here.
    const auto size = juce::jlimit (13.0f, 22.0f, (float) height * 0.5f);
    return active.font ("body", size, true);
}

juce::Rectangle<int> SurgeLookAndFeel::getTooltipBounds (const juce::String& tipText,
                                                         juce::Point<int> screenPos,
                                                         juce::Rectangle<int> parentArea)
{
    const juce::Font f (active.font ("body", 11.0f));
    const int maxW = juce::jmin (320, juce::jmax (80, parentArea.getWidth() - 20));
    juce::AttributedString as;
    as.append (tipText, f, active.text);
    as.setWordWrap (juce::AttributedString::byWord);
    juce::TextLayout tl;
    tl.createLayout (as, (float) maxW);
    const int w = juce::jlimit (40, maxW, (int) std::ceil (tl.getWidth()) + 14);
    const int h = (int) std::ceil (tl.getHeight()) + 10;
    auto r = juce::Rectangle<int> (screenPos.x > parentArea.getRight() - w - 8 ? screenPos.x - w - 8 : screenPos.x + 12,
                                   screenPos.y + 20 - parentArea.getY(), w, h);
    r.setPosition (juce::jlimit (0, juce::jmax (0, parentArea.getRight() - w), r.getX()),
                   juce::jlimit (0, juce::jmax (0, parentArea.getBottom() - h), r.getY()));
    return r;
}

void SurgeLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.setColour (active.panelHi);
    g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 4.0f);
    g.setColour (active.stroke);
    g.drawRoundedRectangle (0.5f, 0.5f, w - 1.0f, h - 1.0f, 4.0f, 1.0f);
    juce::AttributedString as;
    as.append (text, active.font ("body", 11.0f), active.text);
    as.setWordWrap (juce::AttributedString::byWord);
    juce::TextLayout tl;
    tl.createLayout (as, (float) juce::jmax (10, w - 14));
    tl.draw (g, juce::Rectangle<float> (7.0f, 5.0f, (float) (w - 14), (float) (h - 10)));
}
} // namespace surge
