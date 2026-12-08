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
    // Одно и то же оптическое поле для всех иконок: 0.66 стороны плитки.
    // Меняется только здесь, поэтому картинки не «прыгают» между кнопками.
    const float side = juce::jmin (plate.getWidth(), plate.getHeight());
    return plate.withSizeKeepingCentre (side * 0.66f, side * 0.66f);
}

// --- процедурные глифы -----------------------------------------------------
// Все строятся в единичном квадрате (0..1) и масштабируются в area, чтобы
// стрелки и шестерня имели одинаковую толщину штриха при любом размере.

static void arrowCurve (juce::Graphics& g, juce::Rectangle<float> a,
                        juce::Colour colour, bool mirrored)
{
    auto r = a;
    if (mirrored) r = r.transformedBy (juce::AffineTransform::scale (-1.0f, 1.0f)
                                           .translated (r.getX() * 2.0f + r.getWidth(), 0.0f));

    const float w = juce::jmax (1.4f, a.getWidth() * 0.10f);
    const auto c = r.getCentre();

    // Дуга от левого нижнего края вверх и вправо, затем стрелка у конца.
    juce::Path p;
    p.startNewSubPath (c.x - r.getWidth() * 0.28f, c.y + r.getHeight() * 0.22f);
    p.cubicTo (c.x - r.getWidth() * 0.40f, c.y - r.getHeight() * 0.34f,
               c.x + r.getWidth() * 0.16f, c.y - r.getHeight() * 0.42f,
               c.x + r.getWidth() * 0.30f, c.y - r.getHeight() * 0.16f);

    // Острие: короткий клин в конце дуги, направленный вниз и влево.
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

    // Круговая стрелка против часовой: от 300° до 190° по цикличности.
    juce::Path p;
    p.addCentredArc (c.x, c.y, rad, rad, 0.0f,
                     juce::MathConstants<float>::pi * 1.62f,
                     juce::MathConstants<float>::pi * 2.85f, true);

    // Острие у начала дуги.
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
