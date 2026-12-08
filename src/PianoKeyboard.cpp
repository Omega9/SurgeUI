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
}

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
    // пианино: белая клавиша примерно 22% высоты, не шире 26 px и не уже 14
    return juce::jlimit (14.0f, 26.0f, getHeight() * 0.22f);
}

float PianoKeyboard::keyZoneX() const
{
    const float total = keyWidth() * whiteKeyCount();
    return (getWidth() - total) * 0.5f;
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

void PianoKeyboard::paint (juce::Graphics& g)
{
    const float w = keyWidth();
    for (int i = 0; i < visibleKeys; ++i)
    {
        const int n = lowestKey + i;
        if (isBlack (n)) continue;
        auto r = whiteKeyArea (n);
        const bool down = pressed[(size_t) n];
        const bool marked = isMarked && isMarked (n);
        const auto base = down ? theme.keyWhite.darker (0.22f) : theme.keyWhite;
        g.setColour (base);
        g.fillRect (r);
        g.setColour (theme.stroke.withAlpha (0.9f));
        g.drawRect (r, 1.0f);
        g.setColour (theme.metalHi.withAlpha (0.35f));
        g.drawLine (r.getX() + 2, r.getY() + 1, r.getRight() - 2, r.getY() + 1);
        if (marked)
        {
            g.setColour (theme.trem);
            g.fillRect (juce::Rectangle<float> (r.getX() + 4, r.getBottom() - 7, r.getWidth() - 8, 4));
        }
        if (n == hoveredNote || n == heldNote)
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
        const bool down = pressed[(size_t) n];
        juce::ColourGradient grad (down ? theme.keyBlack.brighter (0.25f) : theme.keyBlack.brighter (0.12f),
                                   r.getX(), r.getY(),
                                   theme.keyBlack.darker (0.4f), r.getRight(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (r);
        g.setColour (theme.metalLo);
        g.drawRect (r, 1.0f);
        g.setColour (theme.metalHi.withAlpha (0.16f));
        g.drawLine (r.getX() + 2, r.getY() + 1, r.getRight() - 2, r.getY() + 1);
        if (n == heldNote)
        {
            g.setColour (theme.trem.withAlpha (0.35f));
            g.fillRect (r.reduced (2.0f));
        }
    }
}
} // namespace surge
