#include "SurgeUI/DiceButton.h"

namespace surge
{
DiceButton::DiceButton() : juce::Button ("dice")
{
    setTitle ("Randomise");
    setTooltip ("DICE: left click randomises all parameters, right click undoes the last roll");
    ThemeManager::get().add (this);
}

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

void DiceButton::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto t = ThemeManager::get().getTheme();
    auto b = getLocalBounds().toFloat().reduced (3.0f);
    const float side = juce::jmin (b.getWidth(), b.getHeight());
    b = b.withSizeKeepingCentre (side, side);
    const float corner = side * 0.22f;
    juce::ColourGradient kg (t.metalHi.withAlpha (over ? 0.40f : 0.28f), b.getX(), b.getY(),
                             t.metalLo.withAlpha (0.72f), b.getRight(), b.getBottom(), false);
    g.setGradientFill (kg);
    g.fillRoundedRectangle (b, corner);
    g.setColour (t.stroke.brighter (over ? 0.42f : 0.18f));
    g.drawRoundedRectangle (b.reduced (0.5f), corner, 1.2f);

    const float step = side * 0.24f;
    const float d = juce::jmax (2.6f, side * 0.115f);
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
