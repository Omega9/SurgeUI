#include <SurgeUI/PianoKeyboard.h>

namespace surge
{
namespace
{
inline bool isBlack (int n) noexcept
{
    const int pc = n % 12;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}
} // namespace

PianoKeyboard::PianoKeyboard()
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTitle ("Keyboard: click to play, right-click to mark");

    // Theme changes: without subscribing, the component keeps the brown
    // default theme forever.
    ThemeManager::get().add (this);
}

PianoKeyboard::~PianoKeyboard() { ThemeManager::get().remove (this); }

void PianoKeyboard::applyTheme (const Theme& t) { theme = t; repaint(); }

void PianoKeyboard::setLowestKey (int note)
{
    lowestKey = juce::jlimit (0, 127 - visibleKeys, note);
    repaint();
}

int PianoKeyboard::whiteKeyCount() const
{
    int n = 0;
    for (int i = 0; i < visibleKeys; ++i)
        if (! isBlack (lowestKey + i)) ++n;
    return juce::jmax (1, n);
}

int PianoKeyboard::whiteKeyIndex (int note) const
{
    int idx = 0;
    for (int i = lowestKey; i < note && i < lowestKey + visibleKeys; ++i)
        if (! isBlack (i)) ++idx;
    return idx;
}

float PianoKeyboard::keyWidth() const
{
    // The keyboard stretches across the window width instead of gathering in a
    // narrow band down the middle: the white key width comes from the available
    // width while the height stays as it is. The limits keep a key from becoming
    // a splinter or a plank.
    const float byWidth = getWidth() / juce::jmax (1.0f, (float) whiteKeyCount());
    return juce::jlimit (8.0f, 40.0f, byWidth);
}

float PianoKeyboard::keyZoneX() const
{
    // No centring: the row starts at the left edge and takes the full width.
    // A remainder of less than one key goes to the right as the edge of the band.
    return 0.0f;
}

juce::Rectangle<float> PianoKeyboard::whiteKeyArea (int note) const
{
    const float w = keyWidth();
    return { keyZoneX() + whiteKeyIndex (note) * w, 0.0f, w - 1.0f, (float) getHeight() };
}

juce::Rectangle<float> PianoKeyboard::blackKeyArea (int note) const
{
    const float w = keyWidth();
    const float bw = w * 0.60f, bh = getHeight() * 0.62f;
    int leftWhite = 0;
    for (int i = lowestKey; i < note; ++i)
        if (! isBlack (i)) ++leftWhite;
    return { keyZoneX() + leftWhite * w - bw * 0.5f, 0.0f, bw, bh };
}

int PianoKeyboard::noteAt (juce::Point<float> p) const
{
    if (p.x < 0 || p.x > getWidth()) return -1;
    for (int i = 0; i < visibleKeys; ++i)
    {
        const int n = lowestKey + i;
        if (isBlack (n) && blackKeyArea (n).contains (p)) return n;
    }
    const float w = keyWidth();
    if (p.x < keyZoneX() || p.x > keyZoneX() + w * whiteKeyCount()) return -1;
    const int wi = juce::jlimit (0, whiteKeyCount() - 1, (int) ((p.x - keyZoneX()) / w));
    int seen = 0;
    for (int i = 0; i < visibleKeys; ++i)
    {
        const int n = lowestKey + i;
        if (isBlack (n)) continue;
        if (seen++ == wi) return n;
    }
    return lowestKey;
}

void PianoKeyboard::setHeld (int note)
{
    if (note == heldNote) return;
    if (heldNote >= 0)
    {
        pressed[(size_t) heldNote] = false;
        if (onNotePlayed) onNotePlayed (heldNote, false);
    }
    heldNote = note;
    if (heldNote >= 0)
    {
        pressed[(size_t) heldNote] = true;
        if (onNotePlayed) onNotePlayed (heldNote, true);
    }
    repaint();
}

void PianoKeyboard::mouseDown (const juce::MouseEvent& e)
{
    const int n = noteAt (e.position);
    if (n < 0) return;
    if (e.mods.isPopupMenu()) { if (onKeyMarked) onKeyMarked (n); repaint(); return; }
    grabKeyboardFocus();
    setHeld (n);
}

void PianoKeyboard::mouseDrag (const juce::MouseEvent& e)
{
    const int n = noteAt (e.position);
    if (n >= 0) setHeld (n);
}

void PianoKeyboard::mouseUp (const juce::MouseEvent&) { setHeld (-1); }

void PianoKeyboard::mouseMove (const juce::MouseEvent& e)
{
    const int n = noteAt (e.position);
    if (n != hoveredNote) { hoveredNote = n; repaint(); }
}

void PianoKeyboard::mouseExit (const juce::MouseEvent&) { hoveredNote = -1; repaint(); }

PianoKeyboard::KeyState PianoKeyboard::stateOf (int note) const
{
    KeyState st;
    if (note < 0 || note > 127) return st;
    st.held = pressed[(size_t) note] || note == heldNote;
    if (keyState) return keyState (note);
    return st;
}

juce::Colour PianoKeyboard::treadge (juce::Colour c)
{
    return c.getPerceivedBrightness() > 0.5f ? c.darker (0.55f) : c.brighter (0.35f);
}

void PianoKeyboard::paint (juce::Graphics& g)
{
    const float w = keyWidth();
    for (int i = 0; i < visibleKeys; ++i)
    {
        const int n = lowestKey + i;
        if (isBlack (n)) continue;
        auto r = whiteKeyArea (n);
        const auto st = stateOf (n);
        const bool down = st.held;
        const bool marked = isMarked && isMarked (n);

        // Three independent signals, each with its own cue so they never mix:
        //   sounding  — the pitch is in the output chord (pan-coloured top)
        //   recorded  — the pitch is being recorded (warn-coloured top)
        //   active    — the slot owning this key (bright F-key mark)
        juce::Colour top = down ? theme.keyWhite.darker (0.22f) : theme.keyWhite;
        if (st.sounding) top = marked ? theme.trem.withMultipliedBrightness (0.80f)
                                      : theme.pan.withMultipliedBrightness (0.88f);
        if (st.recorded) top = theme.warn.withMultipliedBrightness (0.92f);

        if (marked || st.active || st.sounding || st.recorded)
        {
            const auto bottom = top.darker (st.active ? 0.16f : 0.10f);
            juce::ColourGradient grad (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false);
            g.setGradientFill (grad);
        }
        else
        {
            g.setColour (top);
        }
        g.fillRect (r);

        g.setColour (theme.stroke.withAlpha (0.9f));
        g.drawRect (r, 1.0f);
        g.setColour (theme.metalHi.withAlpha (0.35f));
        g.drawLine (r.getX() + 2, r.getY() + 1, r.getRight() - 2, r.getY() + 1);

        if (marked)
        {
            g.setColour (st.active ? theme.trem : theme.trem.withMultipliedBrightness (0.66f));
            g.fillRect (juce::Rectangle<float> (r.getX() + 4, r.getBottom() - 7, r.getWidth() - 8, 4));
        }
        if (st.recorded)
        {
            g.setColour (theme.warn);
            g.fillRect (r.withHeight (3.0f));
        }
        if (st.active)
        {
            g.setColour (theme.trem);
            g.drawRect (r.reduced (0.5f), 1.5f);
        }
        if (n == hoveredNote || down)
        {
            g.setColour (theme.trem.withAlpha (0.12f));
            g.fillRect (r);
        }
    }
    for (int i = 0; i < visibleKeys; ++i)
    {
        const int n = lowestKey + i;
        if (! isBlack (n)) continue;
        auto r = blackKeyArea (n);
        const auto st = stateOf (n);
        const bool down = st.held;
        const bool marked = isMarked && isMarked (n);

        juce::Colour top = down ? theme.keyBlack.brighter (0.25f) : theme.keyBlack.brighter (0.12f);
        if (marked)      top = st.active ? theme.trem.darker (0.30f) : theme.trem.darker (0.58f);
        if (st.sounding) top = marked ? theme.trem.darker (0.30f) : theme.pan.darker (0.45f);
        if (st.recorded) top = theme.warn.darker (0.25f);

        juce::ColourGradient grad (top, r.getX(), r.getY(),
                                   top.darker (0.35f), r.getRight(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (r);
        g.setColour (marked || st.active || st.sounding ? treadge (top) : theme.metalLo);
        g.drawRect (r, 1.0f);
        g.setColour (theme.metalHi.withAlpha (0.16f));
        g.drawLine (r.getX() + 2, r.getY() + 1, r.getRight() - 2, r.getY() + 1);
        if (st.recorded)
        {
            g.setColour (theme.warn);
            g.fillRect (r.withHeight (3.0f));
        }
        if (down)
        {
            g.setColour (theme.trem.withAlpha (0.35f));
            g.fillRect (r.reduced (2.0f));
        }
    }
}
} // namespace surge
