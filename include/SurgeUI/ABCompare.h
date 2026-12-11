#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/Theme.h"

namespace surge
{
/** Template A/B compare control: three hit areas in one frame.
      [A] [> / <] [B]
    A and B select which slot is active; the middle arrow copies the active
    slot into the other one and switches to it. The arrow points the way the
    values will travel, so it reads as a promise, not a decoration. */
class ABCompare : public juce::Component,
                  public juce::SettableTooltipClient,
                  public ThemeAware
{
public:
    ABCompare();
    ~ABCompare() override;

    std::function<void (int)> onSelect;   // 0 = A, 1 = B
    std::function<void()> onCopy;         // copy active slot into the other

    void setActive (int slot);

    /** Briefly highlights the slot that just received a copy, so the action
        is visible even when both slots hold the same values. */
    void flashInactive();
    int getActive() const noexcept { return active; }

    void applyTheme (const Theme&) override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    /** Which part the pointer is over: -1 none, 0 A, 1 arrow, 2 B. */
    int partAt (juce::Point<float> p) const;

    /** Hit zones, shared by paint() and mouseDown() so they cannot drift. */
    struct Zones { juce::Rectangle<float> a, arrow, b; };
    static Zones zonesFor (juce::Rectangle<float> bounds);

private:
    Theme theme = Theme::defaultTheme();
    int active = 0;
    int hoverPart = -1;
    int flashPart = -1;
};
} // namespace surge
