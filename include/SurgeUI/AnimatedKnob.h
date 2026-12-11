#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** Slider that eases towards the parameter value instead of jumping,
    tracks host automation and shows a "touched" ring. */
class AnimatedKnob : public juce::Slider,
                     public ThemeAware
{
public:
    AnimatedKnob();

    void paint (juce::Graphics&) override;
    ~AnimatedKnob() override;

    void applyTheme (const Theme&) override;

    /** Called from a 30 Hz timer of the editor. */
    void tick (double dtSeconds);

    /** Jumps the pointer to a value without easing. For controls whose value
        is set by the owner (a companion display), so the beat of the 30 Hz
        tick does not lag behind the source. */
    void setShownImmediately (double value);

    /** 0..1 indicator: draws an outer arc while the host automates the param. */
    void setAutomationAmount (float n) { automation = juce::jlimit (0.0f, 1.0f, n); }
    void setTouched (bool t) { touched = t; }
    bool isTouched() const noexcept { return touched; }

    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    Theme theme = Theme::defaultTheme();
    double shown = 0.0, target = 0.0;
    float automation = 0.0f;
    bool touched = false;
};
} // namespace surge
