#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "SurgeUI/Theme.h"

namespace surge
{
/** One plate, two independent halves.

    Prev/next, undo/redo and similar pairs are one action with two
    directions. Drawn as two separate buttons they read as two unrelated
    controls and, worse, their order depends on where the layout starts
    counting — which is how undo and redo ended up swapped more than once.
    As a single plate the order is fixed by the component: left half first,
    right half second, always.

    Each half reports its own click and can be enabled on its own. */
class SplitButton : public juce::Component,
                    public juce::SettableTooltipClient,
                    public ThemeAware
{
public:
    SplitButton (juce::String leftText, juce::String rightText);

    std::function<void()> onLeft, onRight;

    void setLeftEnabled (bool on)  { leftOn  = on;  repaint(); }
    void setRightEnabled (bool on) { rightOn = on;  repaint(); }
    bool isLeftEnabled() const noexcept  { return leftOn; }
    bool isRightEnabled() const noexcept { return rightOn; }

    /** Text is a glyph for icon pairs ("↶", "↷") or a word. */
    void setText (juce::String left, juce::String right);

    ~SplitButton() override;

    void applyTheme (const Theme&) override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    /** Half rectangles, so a caller can test them in tests. */
    juce::Rectangle<float> leftHalf() const;
    juce::Rectangle<float> rightHalf() const;

private:
    juce::String leftText, rightText;
    bool leftOn = true, rightOn = true;
    int pressedHalf = 0;   // 0 none, 1 left, 2 right
    Theme theme = Theme::defaultTheme();
};
} // namespace surge
