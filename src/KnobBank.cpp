#include <SurgeUI/KnobBank.h>
#include <SurgeUI/Defaults.h>

namespace surge
{
void KnobBank::Knob::setBoundsWithLabel (juce::Rectangle<int> r, int labelHeight)
{
    label.setBounds (r.getX(), r.getBottom(), r.getWidth(), labelHeight);
    knob.setBounds (r);
}

KnobBank::Knob& KnobBank::add (const juce::String& caption, const juce::String& name)
{
    auto k = std::make_unique<Knob>();
    k->name = name.isNotEmpty() ? name : "knob." + caption;

    k->label.setText (caption, juce::dontSendNotification);
    k->label.setFont (juce::Font (juce::FontOptions (10.0f)));
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setInterceptsMouseClicks (false, false);

    // First frame shows the real value: without this every knob slid up from
    // zero when the window opened.
    k->knob.tick (1.0);

    knobs.push_back (std::move (k));
    return *knobs.back();
}

AnimatedKnob& KnobBank::adopt (AnimatedKnob& knob, const juce::String& name)
{
    adopted.push_back ({ &knob, name });
    return knob;
}

void KnobBank::addTo (juce::Component& parent)
{
    for (auto& k : knobs)
    {
        parent.addAndMakeVisible (k->knob);
        parent.addAndMakeVisible (k->label);
    }
}

void KnobBank::tick (double dt)
{
    for (auto& k : knobs) k->knob.tick (dt);
    for (auto& a : adopted) a.knob->tick (dt);
}

void KnobBank::snap()
{
    for (auto& k : knobs) k->knob.tick (1.0);
    for (auto& a : adopted) a.knob->tick (1.0);
}

KnobBank::Knob* KnobBank::find (const juce::String& name)
{
    for (auto& k : knobs)
        if (k->name == name) return k.get();
    return nullptr;
}

AnimatedKnob* KnobBank::findAdopted (const juce::String& name) const
{
    for (auto& a : adopted)
        if (a.name == name) return a.knob;
    return nullptr;
}

std::vector<AnimatedKnob*> KnobBank::all() const
{
    std::vector<AnimatedKnob*> list;
    list.reserve (knobs.size() + adopted.size());
    for (auto& k : knobs) list.push_back (&k->knob);
    for (auto& a : adopted) list.push_back (a.knob);
    return list;
}
} // namespace surge
