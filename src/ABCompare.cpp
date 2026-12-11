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
    // Ряд из трёх частей с РАВНЫМИ зазорами, отцентрованный в плитке.
    // Раньше ширина стрелки имела жёсткий минимум 10 px: в узкой шапке
    // середина была уже этого минимума, и стрелка с тенью налезала на B.
    // Теперь части считаются от реального места, а не от минимума.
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

    // Клик по стрелке принимаем по всей высоте плитки: у узкой стрелки
    // видимая часть — 18x20 px, и часть нажатий уходила впустую.
    z.arrow = juce::Rectangle<float> (z.arrow.getX(), rowTop, z.arrow.getWidth(),
                                      rowBottom - rowTop);
    return z;
}

void ABCompare::paint (juce::Graphics& g)
{
    const auto z = zonesFor (getLocalBounds().toFloat());

    // Одна плитка на все три части: A, стрелка и B читаются как один
    // элемент с тремя половинами, а не как три отдельные кнопки. Рамка
    // общая, разделители — внутренние.
    const auto plate = getLocalBounds().toFloat().reduced (3.0f);
    const float radius = 5.0f;

    g.setColour (theme.btn);
    g.fillRoundedRectangle (plate, radius);
    g.setColour (theme.stroke.interpolatedWith (theme.metalHi, 0.55f));
    g.drawRoundedRectangle (plate, radius, 1.0f);

    // Активная половина: заливка и золотая рамка сегмента.
    const auto seg = (active == 0 ? z.a : z.b).reduced (1.0f, 2.0f);
    g.setColour (theme.trem.withAlpha (0.16f));
    g.fillRoundedRectangle (seg, 4.0f);
    g.setColour (theme.trem);
    g.drawRoundedRectangle (seg, 4.0f, 1.4f);

    // Наведение: та часть, на которую можно нажать, подсвечивается — иначе
    // стрелка между A и B читается как рисунок, а не как действие.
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

    // Стрелка направления копирования: в A смотрит вправо, в B — влево.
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
    return 1;                      // всё, что не A и не B, — стрелка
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

    // Порядок важен: A и B — свои квадраты, а ВСЁ остальное в плитке
    // считается стрелкой. Раньше середина имела отдельную зону: клик мимо
    // неё (в зазор) не делал ничего, и стрелка казалась мёртвой.
    if (z.a.contains (p))      { if (onSelect) onSelect (0); }
    else if (z.b.contains (p)) { if (onSelect) onSelect (1); }
    else                       { if (onCopy) onCopy(); }
}
} // namespace surge
