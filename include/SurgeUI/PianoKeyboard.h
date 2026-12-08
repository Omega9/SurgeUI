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

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void applyTheme (const Theme&) override;

    int noteAt (juce::Point<float>) const;

private:
    int whiteKeyCount() const;
    int whiteKeyIndex (int note) const;
    float keyWidth() const;
    float keyZoneX() const;
    juce::Rectangle<float> whiteKeyArea (int note) const;
    juce::Rectangle<float> blackKeyArea (int note) const;
    void setHeld (int note);

    Theme theme = Theme::clinical();
    int lowestKey = 36;
    int visibleKeys = 36;
    int hoveredNote = -1, heldNote = -1;
    std::array<bool, 128> pressed {};
};
} // namespace surge
