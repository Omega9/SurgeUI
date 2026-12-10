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

    juce::ColourGradient kg (t.btn.brighter (over ? 0.18f : 0.05f), b.getX(), b.getY(),
                             t.btn.darker (down ? 0.35f : 0.10f), b.getX(), b.getBottom(), false);
    g.setGradientFill (kg);
    g.fillRoundedRectangle (b, 7.0f);
    g.setColour (t.stroke);
    g.drawRoundedRectangle (b, 7.0f, 1.0f);
    g.setColour (t.metalHi.withAlpha (0.08f));
    g.drawRoundedRectangle (b.reduced (1.5f), 6.0f, 1.0f);

    // Точки занимают то же поле, что у остальных глифов.
    const float step = side * 0.20f;
    const float d = juce::jmax (2.8f, side * 0.125f);
    const float cx = b.getCentreX(), cy = b.getCentreY();
    auto pip = [&] (int col, int row)
    {
        const float x = cx + (float) (col - 1) * step - d * 0.5f;
        const float y = cy + (float) (row - 1) * step - d * 0.5f;
        g.setColour (t.metalLo.withAlpha (0.55f)); g.fillEllipse (x + 0.8f, y + 0.8f, d, d);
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
