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

void ABCompare::flashInactive()
{
    flashPart = 1 - active;
    repaint();

    const int part = flashPart;
    juce::Timer::callAfterDelay (450, [safe = juce::Component::SafePointer<ABCompare> (this), part]
    {
        if (safe != nullptr && safe->flashPart == part)
        {
            safe->flashPart = -1;
            safe->repaint();
        }
    });
}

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
    // A row of three parts with EQUAL gaps, centred in the plate. The arrow
    // used to have a hard 10 px minimum: in a narrow header the middle was
    // thinner than that minimum and the arrow with its shadow ran over B. Now
    // the parts are computed from the real space, not from a minimum.
    r = r.reduced (3.0f);

    const float gap    = 5.0f;
    const float arrowW = juce::jlimit (12.0f, 18.0f, r.getWidth() * 0.24f);
    const float slot   = juce::jlimit (10.0f, r.getHeight(),
                                       (r.getWidth() - arrowW - gap * 2.0f) * 0.5f);

    const float total = slot * 2.0f + arrowW + gap * 2.0f;
    auto row = r.withSizeKeepingCentre (juce::jmin (total, r.getWidth()), r.getHeight());
    const float rowTop = row.getY(), rowBottom = row.getBottom();

    Zones z;
    z.a = row.removeFromLeft (slot);
    row.removeFromLeft (gap);
    z.arrow = row.removeFromLeft (arrowW);
    row.removeFromLeft (gap);
    z.b = row.removeFromLeft (slot);

    // A click on the arrow is accepted over the whole plate height: on a narrow
    // arrow the visible part is 18x20 px and some presses went nowhere.
    z.arrow = juce::Rectangle<float> (z.arrow.getX(), rowTop, z.arrow.getWidth(),
                                      rowBottom - rowTop);
    return z;
}

void ABCompare::paint (juce::Graphics& g)
{
    const auto z = zonesFor (getLocalBounds().toFloat());

    // One plate for all three parts: A, the arrow and B read as one element
    // with three halves, not as three separate buttons. One outer frame, inner
    // dividers.
    const auto plate = getLocalBounds().toFloat().reduced (3.0f);
    const float radius = 5.0f;

    g.setColour (theme.btn);
    g.fillRoundedRectangle (plate, radius);
    g.setColour (theme.stroke.interpolatedWith (theme.metalHi, 0.55f));
    g.drawRoundedRectangle (plate, radius, 1.0f);

    // The active half: a fill and a gold segment frame.
    const auto seg = (active == 0 ? z.a : z.b).reduced (1.0f, 2.0f);
    g.setColour (theme.trem.withAlpha (0.16f));
    g.fillRoundedRectangle (seg, 4.0f);
    g.setColour (theme.trem);
    g.drawRoundedRectangle (seg, 4.0f, 1.4f);

    // Hover: the part that can be pressed is highlighted — otherwise the arrow
    // between A and B reads as a picture rather than an action.
    if (flashPart >= 0)
    {
        const auto fz = (flashPart == 0 ? z.a : z.b).reduced (1.0f, 2.0f);
        g.setColour (theme.trem.withAlpha (0.30f));
        g.fillRoundedRectangle (fz, 4.0f);
        g.setColour (theme.trem.withAlpha (0.85f));
        g.drawRoundedRectangle (fz, 4.0f, 1.4f);
    }

    if (hoverPart >= 0)
    {
        const auto hz = (hoverPart == 0 ? z.a : (hoverPart == 1 ? z.arrow : z.b))
                            .reduced (1.0f, 2.0f);
        g.setColour (theme.text.withAlpha (0.08f));
        g.fillRoundedRectangle (hz, 4.0f);
    }

    g.setColour (theme.text);
    g.setFont (theme.font ("body", juce::jlimit (12.0f, 18.0f, plate.getHeight() * 0.50f), true));
    g.drawText ("A", z.a.toNearestInt(), juce::Justification::centred, false);
    g.drawText ("B", z.b.toNearestInt(), juce::Justification::centred, false);

    // The copy-direction arrow: it points right in A and left in B.
    auto box = z.arrow.withSizeKeepingCentre (z.arrow.getWidth(),
                                              juce::jmin (z.arrow.getHeight(),
                                                          z.a.getHeight() * 0.80f));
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

int ABCompare::partAt (juce::Point<float> p) const
{
    const auto z = zonesFor (getLocalBounds().toFloat());
    if (z.a.contains (p)) return 0;
    if (z.b.contains (p)) return 2;
    return 1;                      // everything that is not A and not B is the arrow
}

void ABCompare::mouseMove (const juce::MouseEvent& e)
{
    const int part = partAt (e.position);
    if (part != hoverPart) { hoverPart = part; repaint(); }
}

void ABCompare::mouseExit (const juce::MouseEvent&)
{
    if (hoverPart != -1) { hoverPart = -1; repaint(); }
}

void ABCompare::mouseDown (const juce::MouseEvent& e)
{
    const auto z = zonesFor (getLocalBounds().toFloat());
    const auto p = e.position;

    // Order matters: A and B are their own squares and EVERYTHING else in the
    // plate counts as the arrow. The middle used to have its own zone: a click
    // beside it (in the gap) did nothing and the arrow seemed dead.
    if (z.a.contains (p))      { if (onSelect) onSelect (0); }
    else if (z.b.contains (p)) { if (onSelect) onSelect (1); }
    else                       { if (onCopy) onCopy(); }
}
} // namespace surge
