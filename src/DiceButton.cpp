#include "SurgeUI/DiceButton.h"
#include <SurgeUI/SurgeLookAndFeel.h>

namespace surge
{
DiceButton::DiceButton() : juce::Button ("dice")
{
    setTitle ("Randomise");
    setTooltip ("DICE: left click randomises all parameters, right click undoes the last roll");
    ThemeManager::get().add (this);
}

DiceButton::~DiceButton() { ThemeManager::get().remove (this); }

void DiceButton::setFace (int newFace)
{
    face = juce::jlimit (1, 6, newFace);
    repaint();
}

void DiceButton::roll()
{
    setFace (1 + juce::Random::getSystemRandom().nextInt (6));
}

void DiceButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onCancel) onCancel();
        repaint();
        return;
    }
    juce::Button::mouseDown (e);
}

void DiceButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    // Плитка — та же, что у всех кнопок шапки (buttonPlate и радиус 7):
    // DICE это действие-кнопка, а не отдельный виджет, и не должен читаться
    // как другой класс элемента. Меняется только графика на плитке.
    const auto t = ThemeManager::get().getTheme();
    auto b = SurgeLookAndFeel::buttonPlate (*this);
    const float side = juce::jmin (b.getWidth(), b.getHeight());

    // Плоская плитка, как у всех кнопок шапки.
    const float radius = 5.0f;
    // Не `face`: это имя занято номером грани кубика (int face).
    auto fill = t.btn;
    if (down)      fill = fill.darker (0.16f);
    else if (over) fill = fill.brighter (0.10f);

    g.setColour (fill);
    g.fillRoundedRectangle (b, radius);
    g.setColour (t.metalHi.withAlpha (0.12f));
    g.drawHorizontalLine (juce::roundToInt (b.getY() + 1.0f),
                          b.getX() + radius, b.getRight() - radius);
    g.setColour (t.stroke.interpolatedWith (t.metalHi, 0.55f));
    g.drawRoundedRectangle (b, radius, 1.0f);

    // Точки занимают то же поле, что у остальных глифов.
    // Точки крупнее и с более глубокой тенью: на плоской плите прежние
    // 0.125 стороны сливались с фоном, и грань не читалась.
    const float step = side * 0.21f;
    const float d = juce::jmax (3.2f, side * 0.17f);
    const float cx = b.getCentreX(), cy = b.getCentreY();
    auto pip = [&] (int col, int row)
    {
        const float x = cx + (float) (col - 1) * step - d * 0.5f;
        const float y = cy + (float) (row - 1) * step - d * 0.5f;
        g.setColour (t.metalLo.withAlpha (0.85f)); g.fillEllipse (x + 0.9f, y + 0.9f, d, d);
        g.setColour (t.text); g.fillEllipse (x, y, d, d);
    };
    static const int patterns[6][9] =
    {
        { 0,0,0, 0,1,0, 0,0,0 },
        { 1,0,0, 0,1,0, 0,0,1 },
        { 1,0,0, 0,1,0, 0,0,1 },
        { 1,0,1, 0,0,0, 1,0,1 },
        { 1,0,1, 0,1,0, 1,0,1 },
        { 1,0,1, 1,0,1, 1,0,1 }
    };
    for (int i = 0; i < 9; ++i)
        if (patterns[face - 1][i]) pip (i % 3, i / 3);
}
} // namespace surge
