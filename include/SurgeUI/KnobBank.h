#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/AnimatedKnob.h>
#include <memory>
#include <vector>

namespace surge
{
/** One list of the editor's animated knobs, used by the timer, the layout and
    the design page.

    Every editor kept the same knob list three times: once to place them in
    resized(), once to tick them at 30 Hz, once to export them to the design
    page. Adding a knob meant editing three places and one of them was
    regularly forgotten — the symptom was "the sound changes but the knob does
    not move", because a knob missing from the tick never advanced `shown`.

    Register once here and all three consumers read the same list. */ 
class KnobBank
{
public:
    /** A knob with its caption. The name is the layout key ("knob.MIX"). */
    struct Knob
    {
        AnimatedKnob knob;
        juce::Label label;
        juce::String name;

        /** Bounds the label under the knob by `labelHeight`. */
        void setBoundsWithLabel (juce::Rectangle<int> r, int labelHeight = 16);
    };

    /** Adds a knob; `name` defaults to "knob." + caption. Returns the knob. */
    Knob& add (const juce::String& caption, const juce::String& name = {});

    /** Registers a knob the editor already owns (created with its own style
        and captions). The bank never deletes an adopted knob: the editor keeps
        ownership, the bank only lists and ticks it. */
    AnimatedKnob& adopt (AnimatedKnob& knob, const juce::String& name);

    /** Adds a child to `parent` and makes it visible. */
    void addTo (juce::Component& parent);

    /** Advances every knob's easing by `dt`. Call from the editor timer. */
    void tick (double dt);

    /** Sets every knob to its value without easing: first frame after open. */
    void snap();

    size_t size() const noexcept { return knobs.size(); }
    Knob& operator[] (size_t i) { return *knobs[i]; }
    const Knob& operator[] (size_t i) const { return *knobs[i]; }

    /** Looks a knob up by its layout name. */
    Knob* find (const juce::String& name);

    /** Adopted knobs are looked up separately: they belong to the editor, so
        `find()` keeps returning only bank-owned knobs. */
    AnimatedKnob* findAdopted (const juce::String& name) const;

    /** Every knob, owned and adopted, in registration order: what the layout
        pass and the design page iterate over. */
    std::vector<AnimatedKnob*> all() const;

private:
    struct Adopted
    {
        AnimatedKnob* knob;
        juce::String name;
    };

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Adopted> adopted;
};
} // namespace surge
