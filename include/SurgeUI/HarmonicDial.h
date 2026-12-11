#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** A radio-receiver scale for choosing the feedback harmonic.

    The ticks are harmonic numbers 1..N, not frequencies: the scale domain
    does not depend on the current note, so the needle does not jump when the
    player changes note. The real frequency n*f0 is shown as a caption under
    the needle and is recomputed from outside through setFundamental().

    The needle encodes four states (see DialState). Colours come only from
    the Theme; the glow is an alpha pulse over a token, with no constants of
    its own.

    The component knows nothing about parameters and owns no timer: the owner
    calls tick() from its own 30 Hz tick, together with AnimatedKnob. */
class HarmonicDial : public juce::Component,
                     public juce::SettableTooltipClient,
                     public ThemeAware
{
public:
    enum class State
    {
        Off,      // bypass: the needle is darkened
        Idle,     // no signal: an ordinary needle on the chosen harmonic
        Sing,     // signal present, feedback singing: the needle glows and pulses
        Frozen    // frozen: the needle holds, brightens and heats up
    };

    HarmonicDial();

    ~HarmonicDial() override;

    void applyTheme (const Theme&) override;
    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    /** True while the user owns the value: between mouseDown and the next
        frame after mouseUp. Host echo must not overwrite it in that window. */
    bool isUserDragging() const noexcept;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;

    /** The 30 Hz tick: the needle glides and the glow breathes.
        The Off/Frozen states animate here too, with no separate timer. */
    void tick (double dtSeconds);

    // --- value --------------------------------------------------------------
    void setNumHarmonics (int n);
    int  getNumHarmonics() const noexcept { return numHarmonics; }

    /** The chosen harmonic 1..N. Called by the owner (mouse, CC, parameter). */
    void setHarmonic (int n, juce::NotificationType notify = juce::sendNotificationSync);
    /** The value the mouse last set. Not the animated needle position:
        during a drag the needle lags behind, and comparing against it made
        the owner think the parameter had not been updated. */
    int  getHarmonic() const noexcept { return juce::jlimit (1, numHarmonics, harmonic); }

    /** Snaps the needle without animation and without notifying the owner.
        Any external write (automation, host echo, preset) goes through here. */
    void showHarmonic (int n) noexcept { harmonic = juce::jlimit (1, numHarmonics, n); displayed = harmonic; repaint(); }

    /** Fundamental of the input: drives the frequency caption under the needle.
        0 means unknown, and the caption shows only the harmonic number. */
    void setFundamental (double hz);
    double getFundamental() const noexcept { return fundamental; }

    void setState (State s);
    State getState() const noexcept { return state; }

    /** 0..1 — how strong the live signal is. For Sing it damps or boosts the pulse. */
    void setLevel (float n) { level = juce::jlimit (0.0f, 1.0f, n); }

    /** Obstacle: ticks above Nyquist for the current f0 are drawn greyed out. */
    void setMaxHarmonic (int n);

    /** Called on mouse-up / key change: time to commit the value (host
        parameter, preset). Fired once per gesture, never per pixel - writing
        a parameter on every drag step makes the host echo it back and fight
        the pointer. */
    std::function<void (int)> onHarmonicCommitted;

    /** Called when the choice is made by mouse, wheel or key. */
    std::function<void (int)> onHarmonicChanged;

    /** A readout for tooltips and tests. */
    juce::String valueText() const;

private:
    float xForHarmonic (double n) const;
    int   harmonicAt (float x) const;
    void  choose (int n);
    juce::Rectangle<float> scaleBounds() const;
    juce::Colour strokeColour() const;
    juce::Colour glowColour() const;

    Theme theme = Theme::defaultTheme();

    int    numHarmonics = 8;
    int    maxHarmonic  = 8;
    int    harmonic     = 1;     // the chosen harmonic (an int, not a double)
    double displayed    = 1.0;   // the animated needle position
    double fundamental  = 0.0;
    float  level        = 0.0f;
    State  state        = State::Idle;

    double phase        = 0.0;   // glow pulse phase, 0..1
    double stateBlend   = 0.0;   // 0..1 crossfade between states
    State  lastState    = State::Idle;

    bool   dragging     = false;
    bool   userActive   = false;
    int    hoverHarm    = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HarmonicDial)
};
} // namespace surge
