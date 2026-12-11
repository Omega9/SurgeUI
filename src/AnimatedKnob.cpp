#include <SurgeUI/AnimatedKnob.h>

namespace surge
{
AnimatedKnob::AnimatedKnob()
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setWantsKeyboardFocus (true);
    setTitle ("Knob");

    // Theme changes: without subscribing, the component keeps the brown
    // default theme forever.
    ThemeManager::get().add (this);
}

AnimatedKnob::~AnimatedKnob() { ThemeManager::get().remove (this); }

void AnimatedKnob::applyTheme (const Theme& t) { theme = t; repaint(); }

void AnimatedKnob::mouseDown (const juce::MouseEvent& e)
{
    touched = true;
    juce::Slider::mouseDown (e);
}

void AnimatedKnob::mouseUp (const juce::MouseEvent& e)
{
    touched = false;
    juce::Slider::mouseUp (e);
}

void AnimatedKnob::setShownImmediately (double value)
{
    shown = target = value;
    repaint();
}

void AnimatedKnob::tick (double dt)
{
    target = getValue();

    // While the user drags, the slider value is the truth: show it at once
    // and keep `shown` in step with it. Easing here fought the drag and left
    // the pointer stuck wherever an external set had parked it.
    // `touched` is set in mouseDown and cleared in mouseUp, so it stays true
    // for the whole drag. isMouseButtonDown() goes false as soon as the
    // pointer leaves the knob, which let a 30 Hz owner fight the drag and
    // leave the pointer stuck at the top of its range.
    if (touched || isMouseOverOrDragging())
    {
        if (! juce::approximatelyEqual (shown, target))
        {
            shown = target;
            repaint();
        }
        return;
    }

    const double k = juce::jlimit (0.0, 1.0, dt * 14.0);
    const double next = shown + (target - shown) * k;
    if (std::abs (next - shown) > 1.0e-5)
    {
        shown = next;
        repaint();
    }
}

void AnimatedKnob::paint (juce::Graphics& g)
{
    // a strictly square area, otherwise the ring becomes an oval
    const auto side = (float) juce::jmin (getWidth(), getHeight());
    auto b = juce::Rectangle<float> (0, 0, side, side)
                 .withCentre (getLocalBounds().toFloat().getCentre()).reduced (2.0f);
    const auto r = b.getWidth() * 0.5f;
    const auto cx = b.getCentreX(), cy = b.getCentreY();
    const auto range = getRange();   // NormalisableRange<double>
    const auto start = juce::MathConstants<float>::pi * 1.25f;
    const auto end   = juce::MathConstants<float>::pi * 2.75f;
    const auto pos = juce::jlimit (0.0f, 1.0f,
                                   (float) juce::jmap ((double) shown, (double) range.getStart(),
                                                       (double) range.getEnd(), 0.0, 1.0));

    const float arcW = juce::jmax (2.0f, r * 0.13f);
    const float arcR = r - arcW * 0.5f;
    juce::Path bg;
    bg.addCentredArc (cx, cy, arcR, arcR, 0.0f, start, end, true);
    g.setColour (theme.metalLo); g.strokePath (bg, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path fg;
    fg.addCentredArc (cx, cy, arcR, arcR, 0.0f, start, start + pos * (end - start), true);
    g.setColour (theme.trem.withAlpha (0.95f));
    g.strokePath (fg, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (theme.metalHi.withAlpha (0.30f));
    g.strokePath (fg, juce::PathStrokeType (arcW * 0.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (automation > 0.001f)
    {
        juce::Path auto_arc;
        auto_arc.addCentredArc (cx, cy, arcR + arcW * 0.85f, arcR + arcW * 0.85f, 0.0f, start, end, true);
        g.setColour (theme.info.withAlpha (0.45f * automation));
        g.strokePath (auto_arc, juce::PathStrokeType (1.5f));
    }

    const float bodyR = arcR - arcW * 1.35f;
    juce::Rectangle<float> body (cx - bodyR, cy - bodyR, bodyR * 2, bodyR * 2);
    juce::ColourGradient metal (theme.metalHi.withAlpha (0.17f), body.getX(), body.getY(),
                                theme.metalLo.withAlpha (0.55f), body.getRight(), body.getBottom(), false);
    g.setGradientFill (metal); g.fillEllipse (body);
    if (isMouseOverOrDragging() || touched)
    {
        g.setColour (theme.trem.withAlpha (0.35f));
        g.drawEllipse (body.reduced (-1.0f), 2.0f);
    }
    if (hasKeyboardFocus (false))
    {
        g.setColour (theme.trem.withAlpha (0.8f));
        g.drawEllipse (b.reduced (0.5f), 1.5f);
    }
    g.setColour (theme.stroke.brighter (0.12f)); g.drawEllipse (body.reduced (0.5f), 1.0f);
    g.setColour (theme.metalLo.withAlpha (0.35f)); g.fillEllipse (body.reduced (bodyR * 0.30f));

    const float angle = start + pos * (end - start);
    const float pIn = bodyR * 0.42f, pOut = bodyR * 0.96f;
    const float px0 = cx + std::sin (angle) * pIn, py0 = cy - std::cos (angle) * pIn;
    const float px1 = cx + std::sin (angle) * pOut, py1 = cy - std::cos (angle) * pOut;
    g.setColour (theme.metalLo.withAlpha (0.45f)); g.drawLine (px0 + 1, py0 + 1, px1 + 1, py1 + 1, 2.4f);
    g.setColour (theme.text); g.drawLine (px0, py0, px1, py1, 2.0f);
}
} // namespace surge
