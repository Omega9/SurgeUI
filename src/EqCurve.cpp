#include <SurgeUI/EqCurve.h>

namespace surge
{
EqCurve::EqCurve()
{
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    setTitle ("EQ: drag a node to change gain and frequency, double-click to reset");
    const float defaults[numBands] = { 80.0f, 250.0f, 1000.0f, 4000.0f, 12000.0f };
    for (int i = 0; i < numBands; ++i)
        bands[(size_t) i].freq = defaults[i];

    // Theme changes: without subscribing, the component keeps the brown
    // default theme forever.
    ThemeManager::get().add (this);
}

EqCurve::~EqCurve() { ThemeManager::get().remove (this); }

void EqCurve::applyTheme (const Theme& t) { theme = t; repaint(); }

float EqCurve::toX (float hz) const
{
    const float lo = std::log10 (minFreq), hi = std::log10 (maxFreq);
    return juce::jmap (std::log10 (juce::jmax (minFreq, hz)), lo, hi, 26.0f, (float) getWidth() - 10.0f);
}

float EqCurve::fromX (float x) const
{
    const float lo = std::log10 (minFreq), hi = std::log10 (maxFreq);
    return std::pow (10.0f, juce::jmap (x, 26.0f, (float) getWidth() - 10.0f, lo, hi));
}

float EqCurve::toY (float db) const
{ return juce::jmap (juce::jlimit (-maxGain, maxGain, db), -maxGain, maxGain,
                     (float) getHeight() - 16.0f, 22.0f); }

float EqCurve::fromY (float y) const
{ return juce::jmap (y, (float) getHeight() - 16.0f, 22.0f, -maxGain, maxGain); }

float EqCurve::magnitudeDb (float hz) const
{
    // sum of bell responses: g * exp(-(log(f/hz0)/bw)^2)
    float db = 0.0f;
    for (auto& b : bands)
    {
        if (! b.on) continue;
        const float d = std::log2 (hz / b.freq) / (0.55f + 0.35f / b.q);
        db += b.gain * std::exp (-d * d);
    }
    return db;
}

int EqCurve::nodeAt (juce::Point<float> p) const
{
    for (int i = 0; i < numBands; ++i)
    {
        const auto& b = bands[(size_t) i];
        if (juce::Point<float> (toX (b.freq), toY (b.gain)).getDistanceFrom (p) < 14.0f)
            return i;
    }
    return -1;
}

void EqCurve::mouseDown (const juce::MouseEvent& e)
{
    dragging = e.mods.isPopupMenu() ? -1 : nodeAt (e.position);
    if (dragging < 0 && ! e.mods.isPopupMenu())
    {
        // the node nearest in X, so it can be dragged right after the click
        float best = 1e9f; int idx = -1;
        for (int i = 0; i < numBands; ++i)
        {
            const float d = std::abs (toX (bands[(size_t) i].freq) - e.position.x);
            if (d < best) { best = d; idx = i; }
        }
        dragging = idx;
    }
    if (dragging >= 0) { grabKeyboardFocus(); repaint(); }
}

void EqCurve::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    auto& b = bands[(size_t) dragging];
    b.freq = juce::jlimit (minFreq, maxFreq, fromX (e.position.x));
    b.gain = juce::jlimit (-maxGain, maxGain, fromY (e.position.y));
    if (onChange) onChange (dragging);
    repaint();
}

void EqCurve::mouseUp (const juce::MouseEvent&) { dragging = -1; repaint(); }

void EqCurve::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = nodeAt (e.position);
    if (i >= 0) { bands[(size_t) i].gain = 0.0f; if (onChange) onChange (i); repaint(); }
}

void EqCurve::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (theme.glass);
    g.fillRoundedRectangle (r, 6.0f);

    // the grid: the 0 dB line and the octave lines
    g.setColour (theme.stroke.withAlpha (0.55f));
    g.drawLine (r.getX(), toY (0.0f), r.getRight(), toY (0.0f), 1.0f);
    for (float db : { -12.0f, -6.0f, 6.0f, 12.0f })
    { g.setColour (theme.stroke.withAlpha (0.22f)); g.drawLine (r.getX(), toY (db), r.getRight(), toY (db), 1.0f); }
    for (float hz : { 50.0f, 100.0f, 500.0f, 1000.0f, 5000.0f, 10000.0f })
    { g.setColour (theme.stroke.withAlpha (0.22f)); g.drawLine (toX (hz), r.getY() + 18, toX (hz), r.getBottom(), 1.0f); }
    g.setColour (theme.textDim);
    g.setFont (theme.font ("body", 9.0f));
    for (auto hz : { 50, 100, 200, 500, 1000, 2000, 5000, 10000 })
        g.drawText (hz >= 1000 ? juce::String (hz / 1000) + "k" : juce::String (hz),
                    toX ((float) hz) - 14, r.getY() + 3, 28, 12, juce::Justification::centred);
    g.setColour (theme.textDim.withAlpha (0.8f));
    g.setFont (theme.font ("body", 9.0f));
    g.drawText ("dB", r.getX() + 6, r.getY() + 2, 30, 12, juce::Justification::left);

    // the background path: the sum of all bands
    juce::Path sum;
    sum.startNewSubPath (r.getX() + 6, toY (0.0f));
    for (float xx = r.getX() + 6; xx < r.getRight() - 6; xx += 1.0f)
        sum.lineTo (xx, toY (magnitudeDb (fromX (xx))));
    sum.lineTo (r.getRight() - 6, toY (0.0f));
    sum.closeSubPath();
    // The main equalisation line: light bone, noticeably thicker than the bands
    g.setColour (theme.text.withAlpha (0.10f));
    g.fillPath (sum);
    // The curve's backing comes from text, not metalLo: on a light theme metalLo
    // is nearly black, but in a light palette the backing must be dark while the
    // line itself still comes from text (otherwise it disappears).
    g.setColour (theme.metalLo.interpolatedWith (theme.panel, 0.45f).withAlpha (0.75f));
    g.strokePath (sum, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
    g.setColour (theme.text);
    g.strokePath (sum, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
    if (! bands[0].on)
        g.setColour (theme.panelHi.withAlpha (0.4f));
    else
        g.setColour (theme.panelHi.withAlpha (0.0f));

    for (int i = 0; i < numBands; ++i)
    {
        const auto& b = bands[(size_t) i];
        juce::Path curve;
        const float x = toX (b.freq);
        // the half-width of a band in pixels: the axis is logarithmic, so we
        // take the segment between neighbouring octaves
        const float pxPerOct = (toX (b.freq * 2.0f) - toX (b.freq * 0.5f)) / 2.0f;
        const float bwPx = juce::jmax (24.0f, pxPerOct * (0.75f + 0.5f / b.q));
        bool started = false;
        for (float xx = juce::jmax (r.getX() + 2, x - bwPx * 3);
             xx <= juce::jmin (r.getRight() - 2, x + bwPx * 3); xx += 1.0f)
        {
            const float d = (xx - x) / bwPx;
            const float y = toY ((b.on ? b.gain : 0.0f) * std::exp (-d * d));
            if (! started) { curve.startNewSubPath (xx, y); started = true; }
            else curve.lineTo (xx, y);
        }
        g.setColour (theme.accentFor (i % 3).withAlpha (b.on ? 0.85f : 0.25f));
        g.strokePath (curve, juce::PathStrokeType (i == dragging ? 2.6f : 1.8f));

        const auto node = juce::Point<float> (x, toY (b.on ? b.gain : 0.0f));
        g.setColour (theme.metalLo); g.fillEllipse (node.x - 7, node.y - 7, 14, 14);
        g.setColour (theme.metalHi); g.fillEllipse (node.x - 4.5f, node.y - 4.5f, 9, 9);
        g.setColour (theme.accentFor (i % 3));
        g.fillEllipse (node.x - 2.5f, node.y - 2.5f, 5, 5);
        g.setColour (theme.textDim);
        g.setFont (theme.font ("body", 9.0f));
        g.drawText (b.freq >= 1000 ? juce::String (b.freq / 1000.0f, 0) + "k"
                                   : juce::String (juce::roundToInt (b.freq)),
                    (int) node.x - 18, (int) node.y - 22, 36, 11, juce::Justification::centred);
    }
    g.setColour (theme.stroke.withAlpha (0.8f));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
}
} // namespace surge
