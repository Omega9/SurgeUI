#include <SurgeUI/Layout.h>

namespace surge
{
void ZoneLayout::declare (const juce::String& name, ZoneBounds b)
{
    zones.push_back ({ name, b, {} });
}

void ZoneLayout::setContentBox (juce::Rectangle<int> r)
{
    content = r;
    recompute (r);
}

juce::Rectangle<int> ZoneLayout::operator[] (const juce::String& name) const
{
    for (auto& z : zones)
        if (z.name == name) return z.area;
    return {};
}

void ZoneLayout::recompute (juce::Rectangle<int> window)
{
    const float sw = window.getWidth()  / (float) baseW_;
    const float sh = window.getHeight() / (float) baseH_;
    scale = juce::jmin (sw, sh);

    int fixed = 0, weights = 0;
    for (auto& z : zones)
    {
        if (z.bounds.weight == 0)
            fixed += juce::jlimit (z.bounds.minHeight, z.bounds.maxHeight,
                                   juce::roundToInt (z.bounds.minHeight * scale));
        else
            weights += z.bounds.weight;
    }
    int remaining = juce::jmax (0, window.getHeight() - fixed);

    int y = 0;
    for (auto& z : zones)
    {
        int h;
        if (z.bounds.weight > 0)
            h = weights > 0 ? remaining * z.bounds.weight / weights : 0;
        else
            h = juce::jlimit (z.bounds.minHeight, z.bounds.maxHeight,
                              juce::roundToInt (z.bounds.minHeight * scale));
        z.area = { window.getX(), window.getY() + y, window.getWidth(), h };
        y += h;
    }
    if (weights > 0)
    {
        // give any rounding residue to the last weighted zone
        for (auto it = zones.rbegin(); it != zones.rend(); ++it)
            if (it->bounds.weight > 0) { it->area.setBottom (window.getBottom()); break; }
    }
}

bool FocusGroup::keyPressed (const juce::KeyPress& k)
{
    auto* focused = juce::Component::getCurrentlyFocusedComponent();
    return focused != nullptr && isParentOf (focused) && keyPressedInBox (k, *focused);
}

bool FocusGroup::keyPressedInBox (const juce::KeyPress& k, juce::Component& box)
{
    if (auto* s = dynamic_cast<juce::Slider*> (&box))
    {
        const auto nr = s->getRange();
        const double span = (double) (nr.getLength());
        const double d = span * step;
        const double p = span * pageStep;
        if      (k == juce::KeyPress::leftKey)  { s->setValue (s->getValue() - d); return true; }
        else if (k == juce::KeyPress::rightKey) { s->setValue (s->getValue() + d); return true; }
        else if (k == juce::KeyPress::upKey)    { s->setValue (s->getValue() + d); return true; }
        else if (k == juce::KeyPress::downKey)  { s->setValue (s->getValue() - d); return true; }
        else if (k.getKeyCode() == juce::KeyPress::pageUpKey)   { s->setValue (s->getValue() + p); return true; }
        else if (k.getKeyCode() == juce::KeyPress::pageDownKey) { s->setValue (s->getValue() - p); return true; }
        else if (k.getTextCharacter() == 'r') { s->setValue (s->getDoubleClickReturnValue(), juce::sendNotificationSync); return true; }
    }
    if (auto* b = dynamic_cast<juce::Button*> (&box))
    {
        if (k == juce::KeyPress::returnKey || k.getTextCharacter() == ' ')
        { b->triggerClick(); return true; }
    }
    return false;
}
} // namespace surge
