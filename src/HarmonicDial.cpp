#include <SurgeUI/HarmonicDial.h>
#include <SurgeUI/Grid.h>
#include <SurgeUI/ValueFormat.h>

namespace surge
{
// ---------------------------------------------------------------------------
// Metrics. Everything is a multiple of the grid (Grid::cell) — other
// components of the library are not strict about it, but here the sizes stay
// readable and predictable at any window scale.
// ---------------------------------------------------------------------------
static constexpr int   kTickCells    = 1;     // height of a major tick
static constexpr int   kLabelCells   = 2;     // height of the harmonic caption
static constexpr int   kCaptionCells = 2;     // the frequency / note line
static constexpr float kNeedleCells  = 3.0f;  // needle length in cells

HarmonicDial::HarmonicDial()
{
    setWantsKeyboardFocus (true);
    setTitle ("Harmonic dial");
    setMouseClickGrabsKeyboardFocus (true);

    // Theme changes: without subscribing, the component keeps the brown
    // default theme forever.
    ThemeManager::get().add (this);
}

HarmonicDial::~HarmonicDial() { ThemeManager::get().remove (this); }

void HarmonicDial::applyTheme (const Theme& t) { theme = t; repaint(); }

void HarmonicDial::resized() { repaint(); }

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------
juce::Rectangle<float> HarmonicDial::scaleBounds() const
{
    // A horizontal receiver scale: almost the whole window width, noticeably
    // shorter. One caption line (number + frequency + note) is left below.
    const auto b = getLocalBounds().toFloat();
    const float caption = 22.0f;
    return b.withTrimmedBottom (caption);
}

float HarmonicDial::xForHarmonic (double n) const
{
    const auto s = scaleBounds();
    const double lo = 1.0 - 0.6;                  // a small margin at the edges
    const double hi = (double) numHarmonics + 0.6;
    const double t = juce::jlimit (0.0, 1.0, (n - lo) / (hi - lo));
    return (float) (s.getX() + 10.0f + t * (s.getWidth() - 20.0f));
}

int HarmonicDial::harmonicAt (float x) const
{
    const auto s = scaleBounds();
    const double hi = (double) numHarmonics + 0.6;
    const double lo = 1.0 - 0.6;
    const double t = juce::jlimit (0.0, 1.0,
                                   (double) ((x - s.getX() - 10.0f) / juce::jmax (1.0f, s.getWidth() - 20.0f)));
    return (int) juce::jlimit (1.0, (double) numHarmonics, std::round (lo + t * (hi - lo)));
}

// ---------------------------------------------------------------------------
// State colours
//
// Off    — the needle is darker than the fill: in light themes ledOff is
//          lighter than fill, hence a relative darkening from fill rather
//          than the ledOff token.
// Idle   — an ordinary needle: fill.
// Sing   — the glow token with an alpha pulse.
// Frozen — the hot token, mixed with white for a "heated" look.
// ---------------------------------------------------------------------------
juce::Colour HarmonicDial::strokeColour() const
{
    switch (state)
    {
        case State::Off:    return theme.fill.darker (0.62f);
        case State::Sing:   return theme.glow;
        case State::Frozen: return theme.hot;
        case State::Idle:
        default:            return theme.fill;
    }
}

juce::Colour HarmonicDial::glowColour() const
{
    return theme.glow;
}

// ---------------------------------------------------------------------------
// Value
// ---------------------------------------------------------------------------
void HarmonicDial::setNumHarmonics (int n)
{
    numHarmonics = juce::jmax (2, n);
    if (maxHarmonic > numHarmonics) maxHarmonic = numHarmonics;
    displayed = juce::jlimit (1.0, (double) numHarmonics, displayed);
    harmonic  = juce::jlimit (1, numHarmonics, harmonic);
    repaint();
}

void HarmonicDial::setMaxHarmonic (int n)
{
    maxHarmonic = juce::jlimit (1, numHarmonics, n);
    repaint();
}

void HarmonicDial::setHarmonic (int n, juce::NotificationType notify)
{
    const int clamped = juce::jlimit (1, numHarmonics, n);
    const bool changed = harmonic != clamped;
    harmonic = clamped;
    // Any notifying mode reports the change. choose() uses
    // sendNotificationSync, which this check used to exclude: dragging the
    // scale moved the needle but never told the plugin, so the sound stayed
    // on the old harmonic until the mouse was released.
    if (notify != juce::dontSendNotification && changed && onHarmonicChanged)
        onHarmonicChanged (clamped);
    repaint();
}

void HarmonicDial::setFundamental (double hz)
{
    if (juce::approximatelyEqual (fundamental, hz)) return;
    fundamental = juce::jmax (0.0, hz);
    repaint();
}

void HarmonicDial::setState (State s)
{
    if (s == state) return;
    lastState = state;
    state = s;
    stateBlend = 0.0;
    repaint();
}

juce::String HarmonicDial::valueText() const
{
    const int n = getHarmonic();
    juce::String s = juce::String ((juce::uint32) n) + juce::String::fromUTF8 ("\xc3\x97"); // ×
    if (fundamental > 0.0)
    {
        const auto hz = fundamental * (double) n;
        s << "  " << juce::String (hz, hz < 1000.0 ? 1 : 0) << " Hz";
    }
    return s;
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------
void HarmonicDial::choose (int n)
{
    // While the user drags, the value is ours: it must not be overwritten by
    // the parameter echo that arrives from the host in the same gesture.
    // The needle jumps straight to the picked step: easing it while the
    // mouse is still down reads as the value snapping back to the old one.
    userActive = true;
    dragging = true;
    setHarmonic (n, juce::sendNotificationSync);
    displayed = (double) harmonic;
    repaint();
}

void HarmonicDial::mouseDown (const juce::MouseEvent& e)
{
    dragging = true;
    if (e.mods.isRightButtonDown()) return;
    choose (harmonicAt ((float) e.position.x));
    repaint();
}

void HarmonicDial::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging || e.mods.isRightButtonDown()) return;
    choose (harmonicAt ((float) e.position.x));
}

void HarmonicDial::mouseUp (const juce::MouseEvent&)
{
    const bool wasDragging = dragging || userActive;
    dragging = false;
    if (wasDragging && onHarmonicCommitted)
        onHarmonicCommitted (getHarmonic());
    // One frame later the parameter value has settled; from then on echo wins.
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<HarmonicDial> (this)]
    {
        if (safe != nullptr) safe->userActive = false;
    });
}

bool HarmonicDial::isUserDragging() const noexcept { return dragging || userActive; }

void HarmonicDial::mouseMove (const juce::MouseEvent& e)
{
    hoverHarm = harmonicAt ((float) e.position.x);
    repaint();
}

void HarmonicDial::mouseExit (const juce::MouseEvent&) { hoverHarm = 0; repaint(); }

void HarmonicDial::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) < 1.0e-4f) return;
    choose (getHarmonic() + (w.deltaY > 0.0f ? 1 : -1));
}

bool HarmonicDial::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::rightKey || k == juce::KeyPress::upKey)
    {
        choose (getHarmonic() + (k.getModifiers().isShiftDown() ? 4 : 1));
        return true;
    }
    if (k == juce::KeyPress::leftKey || k == juce::KeyPress::downKey)
    {
        choose (getHarmonic() - (k.getModifiers().isShiftDown() ? 4 : 1));
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Tick
// ---------------------------------------------------------------------------
void HarmonicDial::tick (double dt)
{
    // The needle glides to the value. In Frozen the position is fixed by
    // definition: the value does not change, so there is nowhere to glide.
    const double k = juce::jlimit (0.0, 1.0, dt * 14.0);
    const double next = displayed + ((double) harmonic - displayed) * k;
    if (std::abs (next - displayed) > 1.0e-4)
    {
        displayed = next;
        repaint();
    }

    // The glow breathes at 0.5–2 Hz. A 30 Hz tick is unusable as a pulse rate:
    // at the flicker-fusion threshold against a 60 Hz screen you see shimmer,
    // so there is a separate phase at ~1.2 Hz and the tick only advances it.
    const double hz = (state == State::Frozen) ? 0.6 : 1.2;
    phase += dt * hz;
    if (phase >= 1.0) phase -= 1.0;

    if (stateBlend < 1.0)
    {
        stateBlend = juce::jmin (1.0, stateBlend + dt * 5.0);
        repaint();
    }
    if (state == State::Sing || state == State::Frozen)
        repaint();
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------
void HarmonicDial::paint (juce::Graphics& g)
{
    const auto s = scaleBounds();
    const auto& th = theme;
    const int sel = getHarmonic();

    // The scale bed: receiver glass across the full width.
    juce::Path base;
    base.addRoundedRectangle (s.getX(), s.getY(), s.getWidth(), s.getHeight(), 6.0f);
    g.setColour (th.glass);
    g.fillPath (base);
    g.setColour (th.stroke);
    g.strokePath (base, juce::PathStrokeType (1.0f));

    // The inner glow in Sing and Frozen is a fast crossfade between states,
    // so a change reads as an event rather than a jump.
    const float breathe = (float) (0.5 + 0.5 * std::sin (phase * juce::MathConstants<double>::twoPi));
    if (state == State::Sing || state == State::Frozen)
    {
        const float alpha = juce::jlimit (0.0f, 1.0f,
                                          (float) stateBlend * (0.08f + 0.10f * breathe)
                                              * (state == State::Sing ? juce::jmax (0.35f, level) : 1.0f));
        g.setColour (strokeColour().withAlpha (alpha));
        g.fillPath (base);
    }

    // The chosen-harmonic zone: a clear highlight behind the needle, so you
    // see where the mouse landed before the pointer is repainted.
    {
        const float step = xForHarmonic (2.0) - xForHarmonic (1.0);
        const float halfW = step * 0.5f;
        const float x = xForHarmonic ((double) sel);
        juce::Rectangle<float> band (x - halfW, s.getY() + 1.5f, step, s.getHeight() - 3.0f);
        g.setColour (strokeColour().withAlpha (state == State::Off ? 0.10f : 0.16f));
        g.fillRect (band);
        if (hoverHarm == sel && dragging)
        {
            g.setColour (th.text.withAlpha (0.10f));
            g.fillRect (band);
        }
    }

    // Ticks: vertical marks from the bottom of the scale upwards, majors with a caption.
    const float tickTop    = s.getY() + 6.0f;
    const float tickBottom = s.getBottom() - 6.0f;
    for (int n = 1; n <= numHarmonics; ++n)
    {
        const float x = xForHarmonic ((double) n);
        const bool over = (maxHarmonic > 0 && n > maxHarmonic);
        const bool hovered = (n == hoverHarm && ! over);
        const bool isSel = (n == sel);

        const juce::Colour tick = over ? th.textDim.withAlpha (0.22f)
                                      : (hovered ? th.text : (isSel ? th.text : th.textDim.withAlpha (0.55f)));
        g.setColour (tick);
        const float w = isSel ? 2.0f : 1.0f;
        g.fillRect (juce::Rectangle<float> (x - w * 0.5f, tickTop, w, tickBottom - tickTop));

        // The "n×" captions sit on the wide part of the wedge and used to be
        // lost against it. They are now 3 px higher, larger, with a dark shadow
        // plate and full text brightness — readable on light and dark themes.

    }

    // The needle spans the scale height: a thin line plus a wide wedge on top,
    // so it reads across the whole scale instead of being a microscopic pin.
    const float needleX = xForHarmonic (displayed);
    const float top = s.getY() + 3.0f;
    const float bottom = s.getBottom() - 3.0f;
    const auto col = strokeColour();

    if (state == State::Sing || state == State::Frozen)
    {
        const float amp = (state == State::Sing)
                            ? (0.0f + 0.45f * breathe) * juce::jmax (0.25f, level)
                            : (0.35f + 0.4f * breathe);
        for (int ring = 3; ring >= 1; --ring)
        {
            const float w = 6.0f + (float) ring * 5.0f;
            g.setColour (col.withAlpha (amp * (0.26f / (float) ring)));
            g.drawLine (needleX, top, needleX, bottom, w);
        }
    }

    // The wide pointer wedge (a triangle with its apex down), 18 px across the base.
    juce::Path head;
    head.addTriangle (needleX, bottom,
                      needleX - 9.0f, top,
                      needleX + 9.0f, top);
    g.setColour (col);
    g.fillPath (head);

    // The wedge outline: a thin light edge so the shape reads on any background.
    g.setColour (th.panelHi.withAlpha (0.35f));
    g.strokePath (head, juce::PathStrokeType (1.0f));

    // Non-colour state markers.
    // A state marker is drawn ON TOP of the wedge, in its wide part, as before.
    // One size for every state (18x18): the dark plate gives contrast on light
    // bone, and the mark itself is near white, so it reads on both light and
    // dark themes.
    // TEMPORARILY DISABLED (idea 0020): the marks read but look bad. The code is
    // kept so we can come back to it with a different shape.
    static constexpr bool showStateMarks = false;
    if (showStateMarks)
    {
        const float markSize = 18.0f;
        const juce::Rectangle<float> mark (needleX - markSize * 0.5f,
                                           s.getY() + 16.0f, markSize, markSize);

        const bool hasMark = (state == State::Frozen || state == State::Off
                              || state == State::Sing);
        if (hasMark)
        {
            g.setColour (th.bg.withAlpha (0.88f));
            g.fillRoundedRectangle (mark, 3.0f);
            g.setColour (th.panelHi.withAlpha (0.35f));
            g.drawRoundedRectangle (mark, 3.0f, 1.0f);
        }

        const auto c = mark.getCentre();
        g.setColour (th.text);

        if (state == State::Frozen)
        {
            // Pause: two 4x11 strokes with a gap of 4 — readable even at 18 px.
            const float bw = 5.0f, bh = 12.0f, gapB = 3.5f;
            g.fillRect (c.x - gapB - bw, c.y - bh * 0.5f, bw, bh);
            g.fillRect (c.x + gapB,      c.y - bh * 0.5f, bw, bh);
        }
        else if (state == State::Off)
        {
            const float r = 5.0f;
            g.drawLine (c.x - r, c.y - r, c.x + r, c.y + r, 2.2f);
            g.drawLine (c.x + r, c.y - r, c.x - r, c.y + r, 2.2f);
        }
        else if (state == State::Sing)
        {
            // The record dot: the same plate size, so every state takes the
            // same space.
            g.fillEllipse (c.x - 4.5f, c.y - 4.5f, 9.0f, 9.0f);
        }
    }

    // The "n×" captions come AFTER the needle: they must lie on top of it,
    // otherwise the wedge painted over the number beneath it. The shadow plate
    // keeps contrast on a light needle and on a dark scale.
    for (int n = 1; n <= numHarmonics; ++n)
    {
        const float x = xForHarmonic ((double) n);
        const bool over = (maxHarmonic > 0 && n > maxHarmonic);
        const bool isSel = (n == sel);

        const auto label = juce::String ((juce::uint32) n) + juce::String::fromUTF8 ("\xc3\x97");
        const float labelW = 22.0f, labelH = 14.0f;
        auto labelRect = juce::Rectangle<float> (x - labelW * 0.5f, s.getY() + 1.0f,
                                                 labelW, labelH);
        labelRect = labelRect.constrainedWithin (s);

        // The plate is opaque: the caption lies ON TOP of the wedge, and
        // without it the light bone swallowed the digit.
        g.setColour (th.bg.withAlpha (0.92f));
        g.fillRoundedRectangle (labelRect.reduced (1.0f, 0.0f), 3.0f);

        g.setFont (th.font ("body", 13.0f, true));
        g.setColour (over ? th.textDim.withAlpha (0.40f) : th.text);
        g.drawText (label, labelRect, juce::Justification::centred, false);
    }

    // The caption: number and frequency / note on one line under the scale.
    const auto caption = juce::Rectangle<float> (s.getX(), s.getBottom() + 2.0f, s.getWidth(), 18.0f);
    juce::String main = juce::String ((juce::uint32) sel) + juce::String::fromUTF8 ("\xc3\x97");
    juce::String sub;
    if (fundamental > 0.0)
    {
        const auto hz = fundamental * (double) sel;
        sub << juce::String (hz, hz < 1000.0 ? 1 : 0) << " Hz";
        const auto midi = 69.0 + 12.0 * std::log2 (hz / 440.0);
        if (midi > 0.0 && midi < 128.0)
            sub << "  " << ValueFormat::note().format (midi);
    }
    else
    {
        sub = "no pitch";
    }

    g.setColour (col);
    g.setFont (th.font ("body", 15.0f, true));
    g.drawText (main, caption, juce::Justification::centredLeft, false);
    g.setColour (th.textDim);
    g.setFont (th.font ("body", 12.0f));
    g.drawText (sub, caption.withTrimmedLeft (main.length() * 9.0f + 14.0f),
                juce::Justification::centredLeft, false);

    if (hasKeyboardFocus (false))
    {
        g.setColour (col.withAlpha (0.5f));
        g.drawRoundedRectangle (s.expanded (1.0f), 7.0f, 1.2f);
    }
}
} // namespace surge
