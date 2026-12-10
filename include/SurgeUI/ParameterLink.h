#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <SurgeUI/AnimatedKnob.h>
#include <functional>
#include <vector>

namespace surge
{
/** Ties several controls to one parameter without feedback loops.

    Autophony needed this for the harmonic selector: a dial chooses the
    harmonic, a knob shows it, and the modwheel can drive both. Three writers
    on one value produced the classic symptom — the dial jumped back to where
    it was while the mouse was still dragging — and the fix lived in the
    plugin as a set of ad-hoc flags.

    The rules this class enforces:

      - exactly one control owns a gesture at a time: while the user is
        dragging control A, values arriving from the parameter are not written
        back into A;
      - a write from any control is suppressed while the other controls are
        being updated, so an echo cannot start a second round trip;
      - a companion display (a knob that only shows) can opt out of writing
        entirely, so it never fights the primary control.

    The parameter itself stays the single source of truth. */
class ParameterLink
{
public:
    /** role == primary writes and reads; display only reads. */
    enum class Role { primary, display };

    explicit ParameterLink (juce::AudioProcessorValueTreeState& state, juce::String paramID);

    /** Registers a control. `tolerance` is the value distance treated as "the
        same value" so float round trips do not cause visible updates. */
    void attach (juce::Slider& control, Role role = Role::primary);
    void attach (juce::Button& control, Role role = Role::primary);

    void detach();

    /** Called on the editor's timer. Pushes the parameter value into every
        display control, skipping the one the user is holding. */
    void refresh();

    /** True while the user is dragging any primary control. */
    bool isUserDragging() const;

    /** Value the parameter currently holds, in the control's own units. */
    double currentValue() const;

    /** Writes a value as if the user had set it: one gesture, one parameter
        write, then one refresh. Used by a control that computes its value
        itself (a dial with discrete positions rather than a 0..1 slider). */
    void setValue (double value);

    /** Called after the parameter changed, with the new value in control
        units, for the owner to sync anything else it shows. */
    std::function<void (double)> onChange;

private:
    struct Entry
    {
        juce::Slider* slider = nullptr;
        juce::Button* button = nullptr;
        Role role = Role::primary;
    };

    void write (double value);
    void pushToControls (double value);

    juce::AudioProcessorValueTreeState& apvts;
    juce::RangedAudioParameter* param = nullptr;
    std::vector<Entry> entries;
    bool updating = false;
};
} // namespace surge
