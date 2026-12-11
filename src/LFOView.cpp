#include "SurgeUI/LFOView.h"

namespace surge
{
namespace
{
inline juce::Font lfoFont (float size)
{
    return juce::Font (juce::FontOptions (size + 0.9f, juce::Font::plain));
}
} // namespace

LFOView::LFOView()
{
    setInterceptsMouseClicks (false, false);

    // Theme changes: without subscribing, the component keeps the brown
    // default theme forever.
    ThemeManager::get().add (this);
}

LFOView::~LFOView()
{
    ThemeManager::get().remove (this);
}

float LFOView::shapeValue (int wave, float t) noexcept
{
    switch (wave)
    {
        case 0:  return std::sin (juce::MathConstants<float>::twoPi * t);      // sine
        case 1:  return 1.0f - 4.0f * std::abs (t - 0.5f);                     // triangle
        case 2:  return t < 0.5f ? 1.0f : -1.0f;                               // square
        case 3:  return 2.0f * t - 1.0f;                                       // saw up
        case 4:  return 1.0f - 2.0f * t;                                       // saw down
        default: return 0.0f;
    }
}

void LFOView::setLive (const Live& l)
{
    live = l;
    repaint();
}

void LFOView::paint (juce::Graphics& g)
{
    const auto& th = ThemeManager::get().getTheme();

    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (th.bg.brighter (0.04f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (th.stroke.withAlpha (0.75f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    auto inner = r.reduced (8.0f, 6.0f);
    const float midY = inner.getCentreY();

    g.setColour (th.stroke.withAlpha (0.40f));
    g.drawHorizontalLine ((int) midY, inner.getX(), inner.getRight());
    for (int i = 1; i < 4; ++i)
        g.drawVerticalLine ((int) (inner.getX() + inner.getWidth() * (float) i / 4.0f),
                            inner.getY(), inner.getBottom());

    const bool randomWave = live.wave >= 5;

    juce::Path p;
    const int steps = juce::jmax (2, (int) inner.getWidth());
    for (int k = 0; k < steps; ++k)
    {
        const float t = (float) k / (float) (steps - 1);
        float v;
        if (randomWave)
        {
            // Sample and hold: eight steps per cycle, deterministic so the
            // picture stays put instead of flickering.
            const int   seg = (int) std::floor (t * 8.0f);
            v = std::sin ((float) seg * 2.399f) * 0.9f;
        }
        else
        {
            v = shapeValue (live.wave, t);
        }

        const float x = inner.getX() + t * inner.getWidth();
        const float y = midY - v * inner.getHeight() * 0.44f;
        if (k == 0) p.startNewSubPath (x, y);
        else        p.lineTo (x, y);
    }

    // A step curve should look like a step curve, not a ramp between holds.
    const juce::Colour c = live.colour.isTransparent() ? th.text : live.colour;
    g.setColour (c.withAlpha (live.on ? 0.95f : 0.28f));
    g.strokePath (p, juce::PathStrokeType (1.5f));

    const float ph = live.phase - std::floor (live.phase);
    g.setColour (th.text.withAlpha (live.on ? 0.80f : 0.25f));
    g.drawVerticalLine ((int) (inner.getX() + ph * inner.getWidth()), inner.getY(), inner.getBottom());

    g.setFont (lfoFont (9.5f));
    g.setColour (th.textDim);
    g.drawText (juce::String::formatted ("%3.0f%%", ph * 100.0f),
                inner.toNearestInt(), juce::Justification::topRight, false);
}
} // namespace surge
