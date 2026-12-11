#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** MIDI keyboard: click to play, drag to glide, right-click to mark a key. */
class PianoKeyboard : public juce::Component,
                      public juce::SettableTooltipClient,
                      public ThemeAware
{
public:
    PianoKeyboard();

    void setLowestKey (int note);
    int  getLowestKey() const noexcept { return lowestKey; }
    void setVisibleKeys (int count) { visibleKeys = juce::jlimit (12, 88, count); resized(); repaint(); }

    /** Called with MIDI note 0..127 and on/off. */
    std::function<void (int note, bool on)> onNotePlayed;
    /** Right-click: mark/unmark as functional. */
    std::function<void (int note)> onKeyMarked;
    /** Optional lookup: keys that should render as marked. */
    std::function<bool (int note)> isMarked;

    /** What a key is doing right now. Held and recorded are looked up per
        key, so a plugin can show chords that the keyboard itself never
        pressed. Active is the one key that currently owns the slot. */
    struct KeyState
    {
        bool held     = false;   // note is down (an F-key being held)
        bool sounding = false;   // this pitch is part of the output chord
        bool recorded = false;   // this pitch is in the chord being recorded
        bool active   = false;   // currently selected slot / key
    };

    /** Optional lookup: full state of a key. Takes precedence over isMarked
        for colouring; isMarked is still used so older callers keep working. */
    std::function<KeyState (int note)> keyState;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    ~PianoKeyboard() override;

    void applyTheme (const Theme&) override;

    /** Hit test in the keyboard's own coordinates. Virtual so a plugin that
        draws its keys differently can keep hit testing and painting in sync. */
    virtual int noteAt (juce::Point<float>) const;

private:
    int whiteKeyCount() const;
    int whiteKeyIndex (int note) const;
    float keyWidth() const;
    float keyZoneX() const;
    juce::Rectangle<float> whiteKeyArea (int note) const;
    juce::Rectangle<float> blackKeyArea (int note) const;
    void setHeld (int note);
    KeyState stateOf (int note) const;
    static juce::Colour treadge (juce::Colour c);

    Theme theme = Theme::defaultTheme();
    int lowestKey = 36;
    int visibleKeys = 36;
    int hoveredNote = -1, heldNote = -1;
    std::array<bool, 128> pressed {};
};
} // namespace surge
