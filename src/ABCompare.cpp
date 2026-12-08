#include "SurgeUI/ABCompare.h"

namespace surge
{
ABCompare::ABCompare()
{
    setTooltip ("A>B: click A or B to pick a slot; the arrow copies the active slot into the other one");
    ThemeManager::get().add (this);
    applyTheme (ThemeManager::get().getTheme());
}

ABCompare::~ABCompare() { ThemeManager::get().remove (this); }

void ABCompare::setActive (int slot)
{
    active = juce::jlimit (0, 1, slot);
    repaint();
}

void ABCompare::applyTheme (const Theme& t)
{
    theme = t;
    repaint();
}

ABCompare::Zones ABCompare::zonesFor (juce::Rectangle<float> r)
{
    // A и B — полные квадраты, стрелка узкая и ниже: она передаёт действие
    // между слотами, а не выбирает своё состояние. Свободное место уходит
    // в зазоры, поэтому внешняя ширина группы не меняется.
    r = r.reduced (0.5f);
    const float gap = 8.0f;
    const float slot = juce::jmin (r.getHeight(), (r.getWidth() - gap * 2.0f) * 0.40f);
    const float narrow = slot * 0.55f;
    const float pad = juce::jmax (gap * 0.5f, (r.getWidth() - slot * 2.0f - narrow) / 4.0f);

    Zones z;
    z.a = r.removeFromLeft (slot);
    r.removeFromLeft (pad);
    z.arrow = r.removeFromLeft (narrow).withSizeKeepingCentre (narrow, slot * 0.74f);
    r.removeFromLeft (pad);
    z.b = r.removeFromLeft (slot);
    return z;
}

void ABCompare::paint (juce::Graphics& g)
{
    const auto z = zonesFor (getLocalBounds().toFloat());

    auto side = [&] (juce::Rectangle<float> box, const juce::String& label, bool on)
    {
        juce::ColourGradient bg (theme.btn.brighter (on ? 0.22f : 0.06f), box.getX(), box.getY(),
                                 theme.btn.darker (on ? 0.02f : 0.14f), box.getX(), box.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (on ? theme.trem : theme.stroke);
        g.drawRoundedRectangle (box.reduced (0.5f), 6.0f, on ? 1.8f : 1.0f);
        g.setColour (on ? theme.text : theme.textDim);
        g.setFont (theme.font ("body", juce::jlimit (13.0f, 20.0f, box.getHeight() * 0.42f), true));
        g.drawText (label, box, juce::Justification::centred, false);
    };

    side (z.a, "A", active == 0);
    side (z.b, "B", active == 1);

    // Средняя кнопка — только стрелка направления копирования.
    // Находясь в A, она смотрит вправо (>): A уйдёт в B.
    // Находясь в B — влево (<): B уйдёт в A.
    auto box = z.arrow;
    juce::ColourGradient bg (theme.btn.brighter (0.06f), box.getX(), box.getY(),
                             theme.btn.darker (0.16f), box.getX(), box.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (box, 6.0f);
    g.setColour (theme.stroke);
    g.drawRoundedRectangle (box.reduced (0.5f), 6.0f, 1.0f);

    const auto c = box.getCentre();
    const float arm = juce::jmin (box.getHeight() * 0.24f, box.getWidth() * 0.22f);
    const float dir = (active == 0) ? 1.0f : -1.0f;

    juce::Path arrow;
    const float x0 = c.x - arm * 1.35f * dir;
    const float x1 = c.x + arm * 1.15f * dir;
    arrow.startNewSubPath (x0, c.y);
    arrow.lineTo (x1, c.y);
    arrow.startNewSubPath (x1 - arm * 0.75f * dir, c.y - arm * 0.85f);
    arrow.lineTo (x1, c.y);
    arrow.lineTo (x1 - arm * 0.75f * dir, c.y + arm * 0.85f);

    juce::Path shadow = arrow;
    shadow.applyTransform (juce::AffineTransform::translation (1.0f, 1.0f));
    g.setColour (theme.metalLo.withAlpha (0.55f));
    g.strokePath (shadow, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    g.setColour (theme.text);
    g.strokePath (arrow, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

void ABCompare::mouseDown (const juce::MouseEvent& e)
{
    const auto z = zonesFor (getLocalBounds().toFloat());
    const auto p = e.position;

    if (z.a.contains (p))          { if (onSelect) onSelect (0); }
    else if (z.arrow.contains (p)) { if (onCopy) onCopy(); }
    else if (z.b.contains (p))     { if (onSelect) onSelect (1); }
}
} // namespace surge
