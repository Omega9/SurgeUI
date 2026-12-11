#include "SurgeUI/SplitButton.h"
namespace surge
{
namespace { juce::Rectangle<float> plateOf (const juce::Component& c)
{
    // The same plate as the buttons: an equal inset on both axes.
    return c.getLocalBounds().toFloat().reduced (3.0f);
} }

SplitButton::SplitButton (juce::String left, juce::String right)
    : leftText (std::move (left)), rightText (std::move (right))
{
    setTitle (leftText + " / " + rightText);
    applyTheme (ThemeManager::get().getTheme());
    ThemeManager::get().add (this);
}

void SplitButton::setText (juce::String left, juce::String right)
{
    leftText = std::move (left);
    rightText = std::move (right);
    repaint();
}

SplitButton::~SplitButton() { ThemeManager::get().remove (this); }

void SplitButton::applyTheme (const Theme& t)
{
    theme = t;
    repaint();
}

juce::Rectangle<float> SplitButton::leftHalf() const
{
    auto r = plateOf (*this);
    return r.removeFromLeft (r.getWidth() * 0.5f);
}

juce::Rectangle<float> SplitButton::rightHalf() const
{
    auto r = plateOf (*this);
    r.removeFromLeft (r.getWidth() * 0.5f);
    return r;
}

void SplitButton::paint (juce::Graphics& g)
{
    const auto plate = plateOf (*this);
    const float radius = 5.0f;

    // One plate for both halves: that way the component sets the order, not the
    // edge the layout started from (which is why undo and redo swapped places).
    g.setColour (theme.btn);
    g.fillRoundedRectangle (plate, radius);

    // A divider: the halves must read as two buttons in one plate.
    const float mid = plate.getCentreX();
    g.setColour (theme.stroke.interpolatedWith (theme.metalHi, 0.35f));
    g.drawVerticalLine (juce::roundToInt (mid), plate.getY() + 4.0f, plate.getBottom() - 4.0f);

    g.setColour (theme.stroke.interpolatedWith (theme.metalHi, 0.55f));
    g.drawRoundedRectangle (plate, radius, 1.0f);

    // The halves are drawn as glyphs when the string is a single character.
    auto drawHalf = [&] (juce::Rectangle<float> half, const juce::String& text, bool on, bool down)
    {
        if (down)
        {
            g.setColour (theme.btn.darker (0.16f));
            g.fillRect (half.reduced (1.0f, 1.0f));
        }

        g.setColour (on ? theme.text : theme.textDim.withAlpha (0.5f));

        const bool glyph = text.length() == 1
                           && ! juce::CharacterFunctions::isLetterOrDigit (text[0]);
        if (glyph)
        {
            g.setFont (theme.font ("body",
                                   juce::jlimit (11.0f, 22.0f, plate.getHeight() * 0.62f),
                                   true));
            g.drawText (text, half.toNearestInt(), juce::Justification::centred, false);
        }
        else
        {
            g.setFont (theme.font ("body", juce::jlimit (10.0f, 16.0f, plate.getHeight() * 0.42f),
                                   true));
            g.drawFittedText (text, half.toNearestInt(), juce::Justification::centred, 1);
        }
    };

    drawHalf (leftHalf(),  leftText,  leftOn,  pressedHalf == 1);
    drawHalf (rightHalf(), rightText, rightOn, pressedHalf == 2);
}

void SplitButton::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;
    if (leftHalf().contains (p) && leftOn)       pressedHalf = 1;
    else if (rightHalf().contains (p) && rightOn) pressedHalf = 2;
    else                                          pressedHalf = 0;
    repaint();
}

void SplitButton::mouseUp (const juce::MouseEvent& e)
{
    const int pressed = pressedHalf;
    pressedHalf = 0;
    repaint();

    if (e.mouseWasDraggedSinceMouseDown()) return;

    const auto p = e.position;
    if (pressed == 1 && leftHalf().contains (p) && onLeft)   onLeft();
    if (pressed == 2 && rightHalf().contains (p) && onRight) onRight();
}
} // namespace surge
