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
    // The same plate as every header button (buttonPlate and radius 7): DICE is
    // an action button, not a separate widget, and must not read as a different
    // class of element. Only the graphics on the plate change.
    const auto t = ThemeManager::get().getTheme();
    auto b = SurgeLookAndFeel::buttonPlate (*this);
    const float side = juce::jmin (b.getWidth(), b.getHeight());

    // A flat plate, like every header button.
    const float radius = 5.0f;
    // Not `face`: that name is taken by the die's face number (int face).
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

    // The pips take the same field as other glyphs. They are larger and
    // deeper in shadow: on the flat plate the previous 0.125 of a side merged
    // with the background and the face could not be read.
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
