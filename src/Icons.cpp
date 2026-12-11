#include <SurgeUI/Icons.h>
#include <SurgeUI/SurgeLookAndFeel.h>
#include <SurgeUI/SettingsButton.h>

namespace surge
{
namespace Icons
{
juce::String shortName (const juce::String& action)
{
    return action.containsChar ('.') ? action.fromLastOccurrenceOf (".", false, false)
                                     : action;
}

juce::Rectangle<float> iconBox (juce::Rectangle<float> plate)
{
    // One and the same optical field for every icon: 0.66 of the plate side.
    // It changes only here, so pictures do not jump between buttons.
    const float side = juce::jmin (plate.getWidth(), plate.getHeight());
    return plate.withSizeKeepingCentre (side * 0.66f, side * 0.66f);
}

// --- procedural glyphs -----------------------------------------------------
// All are built in the unit square (0..1) and scaled into area, so arrows and
// the gear keep the same stroke weight at any size.

static void arrowCurve (juce::Graphics& g, juce::Rectangle<float> a,
                        juce::Colour colour, bool mirrored)
{
    auto r = a;
    if (mirrored) r = r.transformedBy (juce::AffineTransform::scale (-1.0f, 1.0f)
                                           .translated (r.getX() * 2.0f + r.getWidth(), 0.0f));

    const float w = juce::jmax (1.4f, a.getWidth() * 0.10f);
    const auto c = r.getCentre();

    // An arc from the bottom left edge up and to the right, then an arrow at its end.
    juce::Path p;
    p.startNewSubPath (c.x - r.getWidth() * 0.28f, c.y + r.getHeight() * 0.22f);
    p.cubicTo (c.x - r.getWidth() * 0.40f, c.y - r.getHeight() * 0.34f,
               c.x + r.getWidth() * 0.16f, c.y - r.getHeight() * 0.42f,
               c.x + r.getWidth() * 0.30f, c.y - r.getHeight() * 0.16f);

    // The tip: a short wedge at the end of the arc, pointing down and left.
    p.startNewSubPath (c.x + r.getWidth() * 0.06f, c.y - r.getHeight() * 0.22f);
    p.lineTo (c.x + r.getWidth() * 0.30f, c.y - r.getHeight() * 0.16f);
    p.lineTo (c.x + r.getWidth() * 0.26f, c.y + r.getHeight() * 0.08f);

    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved,
                                           juce::PathStrokeType::rounded));
}

static void gear (juce::Graphics& g, juce::Rectangle<float> area,
                  juce::Colour stroke, juce::Colour hole)
{
    SettingsButton::drawGear (g, area, stroke, hole);
}

static void resetGlyph (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour)
{
    const float w = juce::jmax (1.4f, a.getWidth() * 0.10f);
    const auto c = a.getCentre();
    const float rad = juce::jmin (a.getWidth(), a.getHeight()) * 0.34f;

    // A counter-clockwise circular arrow: from 300° to 190° the cyclic way.
    juce::Path p;
    p.addCentredArc (c.x, c.y, rad, rad, 0.0f,
                     juce::MathConstants<float>::pi * 1.62f,
                     juce::MathConstants<float>::pi * 2.85f, true);

    // The tip sits at the start of the arc.
    const float ang = juce::MathConstants<float>::pi * 1.62f;
    const float tipX = c.x + std::sin (ang) * rad, tipY = c.y - std::cos (ang) * rad;
    p.startNewSubPath (tipX - a.getWidth() * 0.16f, tipY - a.getHeight() * 0.02f);
    p.lineTo (tipX, tipY + a.getHeight() * 0.02f);
    p.lineTo (tipX + a.getWidth() * 0.02f, tipY + a.getHeight() * 0.18f);

    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved,
                                           juce::PathStrokeType::rounded));
    g.fillEllipse (c.x - w * 0.5f, c.y - w * 0.5f, w, w);
}

static void helpGlyph (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour)
{
    const auto f = juce::Font (juce::FontOptions (a.getHeight() * 0.95f, juce::Font::bold));
    g.setColour (colour);
    g.setFont (f);
    g.drawFittedText ("?", a.toNearestInt(), juce::Justification::centred, 1);
}
} // namespace Icons

bool Icons::hasImage (const juce::String& action)
{
    const auto& th = ThemeManager::get().getTheme();
    return th.hasImage (shortName (action));
}

bool Icons::draw (juce::Graphics& g, const juce::String& action, juce::Rectangle<float> area,
                  const Theme& theme, juce::Colour colour)
{
    const auto name = shortName (action);
    juce::ignoreUnused (theme);

    if (name == "settings") { gear (g, area, colour, theme.btn.darker (0.35f)); return true; }
    if (name == "undo")     { arrowCurve (g, area, colour, false); return true; }
    if (name == "redo")     { arrowCurve (g, area, colour, true); return true; }
    if (name == "reset")    { resetGlyph (g, area, colour); return true; }
    if (name == "help")     { helpGlyph (g, area, colour); return true; }

    return false;
}
} // namespace surge
