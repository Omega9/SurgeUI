#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/Theme.h"

namespace surge
{
/** Template dice button (from TrePan): click randomises, right click undoes
    the last roll. Every plugin that needs "randomise" uses this control, so
    the gesture and the look stay identical across plugins. */
class DiceButton : public juce::Button,
                   public ThemeAware
{
public:
    DiceButton();
    ~DiceButton() override;

    /** Sub-caption under the control, so the gesture is readable twice. */
    static constexpr const char* tooltip = "DICE: left click randomises, right click undoes the last roll";

    /** Called on right click: undo the last randomisation. */
    std::function<void()> onCancel;

    /** Sets the visible face, 1..6. */
    void setFace (int newFace);
    int getFace() const noexcept { return face; }

    /** Rolls a new face for display; the owner does the actual randomising. */
    void roll();

    void applyTheme (const Theme&) override { repaint(); }

    void mouseDown (const juce::MouseEvent&) override;
    void paintButton (juce::Graphics&, bool over, bool down) override;

private:
    int face = 6;
};
} // namespace surge
