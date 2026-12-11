#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/Theme.h"

namespace surge
{
/** Per-module waveform display: one LFO cycle, a phase cursor and the
    phase read-out in percent (from TrePan).

    The component knows nothing about parameters or a plugin's processor.
    The owner pushes a snapshot with setLive() from its timer, the same way
    a meter or a scope is fed, so any plugin can reuse it unchanged.

    Waveform numbers are the ones the owner passes in: 0-4 are the usual
    sine, triangle, square, saw up, saw down, and anything beyond that is
    drawn as a sample-and-hold step curve, which is what a random source
    looks like. */
class LFOView final : public juce::Component,
                      public ThemeAware
{
public:
    LFOView();
    ~LFOView();

    struct Live
    {
        /** Waveform index. 0-4 are the classic shapes, >= 5 is S&H. */
        int          wave = 0;
        /** LFO phase in cycles; the fractional part is used. */
        float        phase = 0.0f;
        /** Off modules are drawn dim, the shape and cursor stay readable. */
        bool         on = true;
        /** Empty means "use the theme text colour". */
        juce::Colour colour;
        /** Reserved for owners that draw their own caption. */
        juce::String title;
    };

    void setLive (const Live& l);

    void applyTheme (const Theme&) override { repaint(); }

    /** Value of a classic waveform in 0-1, shared so a scope and a DSP
        read the same curve. */
    static float shapeValue (int wave, float t) noexcept;

    void paint (juce::Graphics&) override;

private:
    Live live;
};
} // namespace surge
