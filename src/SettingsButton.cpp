#include "SurgeUI/SettingsButton.h"
#include <SurgeUI/Icons.h>
#include "SurgeUI/SurgeLookAndFeel.h"

namespace surge
{
void SettingsButton::drawGear (juce::Graphics& g, juce::Rectangle<float> area,
                               juce::Colour stroke, juce::Colour hole)
{
    // The gear is built as one contour: teeth rise outward from the base circle
    // and arcs run between them. The arcs must be drawn CLOCKWISE from the
    // current vertex: the contour used to jump from radius to radius along a
    // radial line and half the teeth came out ragged.
    const auto c = area.getCentre();
    const float R = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const float rOut = R * 0.50f;                 // root circle
    const float rTip = R * 0.88f;                 // tooth tips
    const float rBody = R * 0.56f;
    const int teeth = 8;
    const float pitch = juce::MathConstants<float>::twoPi / (float) teeth;
    const float tipHalf = pitch * 0.16f;          // half the tip width
    const float flankHalf = pitch * 0.30f;        // half the tooth width at the root
    const float small = juce::MathConstants<float>::pi / 180.0f;

    auto pt = [&] (float ang, float rad)
    {
        return juce::Point<float> (c.x + std::cos (ang) * rad, c.y + std::sin (ang) * rad);
    };
    auto arc = [&] (juce::Path& path, float from, float to, float rad)
    {
        if (to <= from) return;
        const int steps = juce::jmax (2, (int) std::ceil ((to - from) / small));
        for (int i = 1; i <= steps; ++i)
            path.lineTo (pt (from + (to - from) * (float) i / (float) steps, rad));
    };

    juce::Path gear;
    gear.startNewSubPath (pt (0.0f, rBody));
    for (int t = 0; t < teeth; ++t)
    {
        const float a = (float) t * pitch;
        // the root up to the tooth rise
        arc (gear, a, a + pitch * 0.5f - flankHalf, rBody);
        // the flank and the tooth tip
        gear.lineTo (pt (a + pitch * 0.5f - flankHalf * 0.6f, rTip));
        arc (gear, a + pitch * 0.5f - flankHalf * 0.6f, a + pitch * 0.5f + flankHalf * 0.6f, rTip);
        gear.lineTo (pt (a + pitch * 0.5f + flankHalf, rBody));
    }
    gear.closeSubPath();

    juce::Path shadow = gear;
    shadow.applyTransform (juce::AffineTransform::translation (0.6f, 0.6f));
    g.setColour (hole.withAlpha (0.45f));
    g.strokePath (shadow, juce::PathStrokeType (juce::jmax (1.1f, R * 0.13f),
                                                juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    g.setColour (stroke);
    g.strokePath (gear, juce::PathStrokeType (juce::jmax (1.1f, R * 0.13f),
                                              juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));

    // A hole with a shoulder: the ring reads as a part, not as a dot.
    g.setColour (stroke.withAlpha (0.35f));
    g.drawEllipse (c.x - R * 0.20f, c.y - R * 0.20f, R * 0.40f, R * 0.40f, 1.2f);
    g.setColour (stroke);
    g.fillEllipse (c.x - R * 0.11f, c.y - R * 0.11f, R * 0.22f, R * 0.22f);

    juce::ignoreUnused (rOut, rTip, tipHalf);
}

SettingsButton::SettingsButton() : juce::Button ("settings")
{
    setTitle ("Settings");
    setTooltip ("Settings: theme and plugin options");
    onClick = nullptr;
    ThemeManager::get().add (this);
}

SettingsButton::~SettingsButton() { ThemeManager::get().remove (this); }

void SettingsButton::applyTheme (const Theme&) { repaint(); }

void SettingsButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        // The secret way into the layout editor: three right clicks in a row.
        // A pause longer than a second and a half resets the count so a stray
        // click does not "arm" the button for later.
        const auto now = juce::Time::getMillisecondCounter();
        if (now - lastSecretMs > 1500) secretCount = 0;
        lastSecretMs = now;
        ++secretCount;

        juce::Logger::writeToLog ("settings right click " + juce::String (secretCount)
                                  + " of " + juce::String (secretClicks));

        if (secretCount >= secretClicks)
        {
            secretCount = 0;
            if (onSecretLayoutEntry) onSecretLayoutEntry();
        }
        return;
    }

    juce::Button::mouseDown (e);
}

void SettingsButton::mouseUp (const juce::MouseEvent& e)
{
    // A right click does not open the usual plate: it is taken by the secret gesture.
    if (e.mods.isPopupMenu()) return;

    juce::Button::mouseUp (e);
    if (! e.mouseWasDraggedSinceMouseDown() && isEnabled())
        if (onClick) onClick();
}

void SettingsButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto t = ThemeManager::get().getTheme();
    const auto plate = SurgeLookAndFeel::buttonPlate (*this);

    // The same plate as every button: the gear is a button, not a badge. The
    // same flat plate as the other header buttons: a plain fill, a light line
    // along the top edge, a thin frame. The gradient is left to panels, where it
    // means volume rather than a button.
    const float radius = 5.0f;
    auto face = t.btn;
    if (down)      face = face.darker (0.16f);
    else if (over) face = face.brighter (0.10f);

    g.setColour (face);
    g.fillRoundedRectangle (plate, radius);
    g.setColour (t.metalHi.withAlpha (0.12f));
    g.drawHorizontalLine (juce::roundToInt (plate.getY() + 1.0f),
                          plate.getX() + radius, plate.getRight() - radius);
    g.setColour (cardOpen ? t.trem : t.stroke.interpolatedWith (t.metalHi, 0.55f));
    g.drawRoundedRectangle (plate, radius, cardOpen ? 1.6f : 1.0f);

    // The icon goes through the shared registry: a theme may replace it with a
    // picture, otherwise a procedural gear is drawn. Field and stroke weight are
    // shared.
    Icons::draw (g, "settings", Icons::iconBox (plate), t,
                 t.text.withAlpha (over ? 1.0f : 0.86f));
}
} // namespace surge
