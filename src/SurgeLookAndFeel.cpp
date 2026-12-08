#include <SurgeUI/SurgeLookAndFeel.h>

namespace surge
{
SurgeLookAndFeel::SurgeLookAndFeel()
{
    active = Theme::clinical();
    ThemeManager::get().add (this);
}

void SurgeLookAndFeel::applyTheme (const Theme& t)
{
    active = t;

    // Sliders, text boxes and drop-downs read their colours from the theme,
    // not from LookAndFeel_V4 defaults (that is where the system blue came
    // from: thumb, track and the outline of a text box).
    setColour (juce::Slider::thumbColourId,                 t.metalHi.withAlpha (0.85f));
    setColour (juce::Slider::trackColourId,                 t.trem.withAlpha (0.85f));
    setColour (juce::Slider::backgroundColourId,            t.track);
    setColour (juce::Slider::rotarySliderFillColourId,      t.trem);
    setColour (juce::Slider::rotarySliderOutlineColourId,   t.metalLo);
    setColour (juce::Slider::textBoxTextColourId,           t.text);
    setColour (juce::Slider::textBoxBackgroundColourId,     t.panel);
    setColour (juce::Slider::textBoxHighlightColourId,      t.trem.withAlpha (0.35f));
    setColour (juce::Slider::textBoxOutlineColourId,        t.stroke);
    setColour (juce::TextEditor::backgroundColourId,        t.panel);
    setColour (juce::TextEditor::textColourId,              t.text);
    setColour (juce::TextEditor::highlightColourId,         t.trem.withAlpha (0.35f));
    setColour (juce::TextEditor::outlineColourId,           t.stroke);
    setColour (juce::TextEditor::focusedOutlineColourId,    t.trem.withAlpha (0.8f));
    setColour (juce::TextButton::buttonColourId,            t.btn);
    setColour (juce::TextButton::buttonOnColourId,          t.btnHi);
    setColour (juce::TextButton::textColourOffId,           t.text);
    setColour (juce::TextButton::textColourOnId,            t.text);
    setColour (juce::ComboBox::backgroundColourId,          t.panel);
    setColour (juce::ComboBox::textColourId,                t.text);
    setColour (juce::ComboBox::outlineColourId,             t.stroke);
    setColour (juce::ComboBox::arrowColourId,               t.textDim);
    setColour (juce::ComboBox::focusedOutlineColourId,      t.trem.withAlpha (0.55f));
    setColour (juce::PopupMenu::backgroundColourId,         t.panelHi);
    setColour (juce::PopupMenu::textColourId,               t.text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.trem.withAlpha (0.28f));
    setColour (juce::PopupMenu::highlightedTextColourId,    t.text);
    setColour (juce::Label::textColourId,                   t.text);
    setColour (juce::ToggleButton::textColourId,            t.text);
    setColour (juce::ToggleButton::tickColourId,            t.trem);
    setColour (juce::TabbedComponent::backgroundColourId,   t.panel);
    setColour (juce::TabbedComponent::outlineColourId,      t.stroke);
    setColour (juce::TabbedButtonBar::tabOutlineColourId,   t.stroke);
    setColour (juce::TabbedButtonBar::frontOutlineColourId, t.trem.withAlpha (0.6f));
    setColour (juce::TabbedButtonBar::tabTextColourId,      t.textDim);
    setColour (juce::TabbedButtonBar::frontTextColourId,    t.text);
    setColour (juce::ScrollBar::thumbColourId,              t.metalHi.withAlpha (0.45f));
    setColour (juce::ScrollBar::trackColourId,              t.track);
    setColour (juce::ListBox::backgroundColourId,           t.panel);
    setColour (juce::ListBox::outlineColourId,              t.stroke);
    setColour (juce::TextEditor::backgroundColourId,        t.panel);
}

void SurgeLookAndFeel::paintPlate (juce::Graphics& g, juce::Rectangle<float> r) const
{
    juce::ColourGradient gr (active.panel.brighter (0.05f), r.getX(), r.getY(),
                             active.panel.darker (0.12f), r.getX(), r.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r, metrics.plateRadius);
    g.setColour (active.stroke.withAlpha (0.9f));
    g.drawRoundedRectangle (r.reduced (0.5f), metrics.plateRadius, 1.0f);
    g.setColour (active.metalHi.withAlpha (0.06f));
    g.drawRoundedRectangle (r.reduced (1.5f), metrics.plateRadius - 1.0f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.10f));
    g.fillEllipse (r.getX() - r.getWidth() * 0.18f, r.getBottom() - r.getHeight() * 0.42f,
                   r.getWidth() * 0.55f, r.getHeight() * 0.50f);
}

void SurgeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float startAngle, float endAngle,
                                         juce::Slider& slider)
{
    const auto side = (float) juce::jmin (w, h);
    const auto cx = x + w * 0.5f, cy = y + h * 0.5f;
    const auto r = side * 0.5f - 2.0f;
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const auto angle = startAngle + pos * (endAngle - startAngle);
    const float arcW = juce::jmax (2.0f, r * metrics.knobArcThickness);
    const float arcR = r - arcW * 0.5f;

    juce::Path bg;
    bg.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (active.metalLo.withAlpha (0.85f));
    g.strokePath (bg, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path fg;
    fg.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, angle, true);
    g.setColour (accent.withMultipliedAlpha (0.95f));
    g.strokePath (fg, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (active.metalHi.withAlpha (0.30f));
    g.strokePath (fg, juce::PathStrokeType (arcW * 0.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = arcR - arcW * (1.0f + metrics.knobBodyInset);
    if (bodyR > 3.0f)
    {
        const juce::Rectangle<float> body (cx - bodyR, cy - bodyR, bodyR * 2, bodyR * 2);
        juce::ColourGradient metal (active.metalHi.withAlpha (0.16f), body.getX(), body.getY(),
                                    active.metalLo.withAlpha (0.55f), body.getRight(), body.getBottom(), false);
        g.setGradientFill (metal);
        g.fillEllipse (body);
        g.setColour (active.stroke.brighter (0.12f));
        g.drawEllipse (body.reduced (0.5f), 1.0f);
        g.setColour (active.metalLo.withAlpha (0.35f));
        g.fillEllipse (body.reduced (bodyR * 0.30f));

        juce::Path spec;
        spec.addCentredArc (cx, cy, bodyR - 0.8f, bodyR - 0.8f, 0.0f,
                            juce::MathConstants<float>::pi * 1.05f,
                            juce::MathConstants<float>::pi * 1.55f, true);
        g.setColour (active.metalHi.withAlpha (0.42f));
        g.strokePath (spec, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float pOut = bodyR * 0.96f, pIn = bodyR * 0.42f;
    const float px0 = cx + std::sin (angle) * pIn, py0 = cy - std::cos (angle) * pIn;
    const float px1 = cx + std::sin (angle) * pOut, py1 = cy - std::cos (angle) * pOut;
    g.setColour (active.metalLo.withAlpha (0.45f));
    g.drawLine (px0 + 1.0f, py0 + 1.0f, px1 + 1.0f, py1 + 1.0f, 2.4f);
    g.setColour (active.text);
    g.drawLine (px0, py0, px1, py1, 2.0f);
}

void SurgeLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool)
{
    auto area = b.getLocalBounds().toFloat().reduced (0.5f);
    const float h = area.getHeight(), r = h * 0.5f;
    g.setColour (active.metalLo.withAlpha (0.75f));
    g.fillRoundedRectangle (area, r);
    g.setColour (active.stroke.brighter (hover ? 0.30f : 0.10f));
    g.drawRoundedRectangle (area, r, 1.0f);

    const float knobR = r - 2.0f;
    const bool on = b.getToggleState();
    const float knobX = on ? area.getRight() - r : area.getX() + r;
    const juce::Rectangle<float> knob (knobX - knobR, area.getCentreY() - knobR, knobR * 2, knobR * 2);
    juce::ColourGradient kg (active.metalHi.withAlpha (0.55f), knob.getX(), knob.getY(),
                             active.metalLo.withAlpha (0.85f), knob.getRight(), knob.getBottom(), false);
    g.setGradientFill (kg);
    g.fillEllipse (knob);
    g.setColour (on ? active.trem : active.textDim.withAlpha (0.5f));
    g.drawEllipse (knob.reduced (0.5f), 1.0f);
    if (on)
    {
        g.setColour (active.trem.withAlpha (0.65f));
        g.fillEllipse (area.getRight() - 4.0f, area.getCentreY() - 1.5f, 3.0f, 3.0f);
    }
}

void SurgeLookAndFeel::drawLinearSliderBackground (juce::Graphics& g, int x, int y, int w, int h,
                                                   float, float, float, juce::Slider::SliderStyle,
                                                   juce::Slider&)
{
    // Thin track from the theme: a dark recess with a single outline, the same
    // weight as a text field border. Before, LookAndFeel_V4 painted a thick
    // system-blue rail that read as a different product in this palette.
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float trackH = 4.0f;
    auto track = area.withSizeKeepingCentre (area.getWidth() - 8.0f, trackH);
    g.setColour (active.track.brighter (0.09f));
    g.fillRoundedRectangle (track, trackH * 0.5f);
    g.setColour (active.stroke);
    g.drawRoundedRectangle (track.reduced (0.5f), trackH * 0.5f, 1.0f);
}

void SurgeLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float, float, juce::Slider::SliderStyle style,
                                         juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0.0f, 1.0f, style, slider);
        return;
    }

    auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const bool vertical = style == juce::Slider::LinearVertical;
    const float trackH = 4.0f;
    auto track = vertical ? area.withSizeKeepingCentre (trackH, area.getHeight() - 8.0f)
                          : area.withSizeKeepingCentre (area.getWidth() - 8.0f, trackH);

    // Filled part: theme accent, but low-key — a slider is a control, not the
    // focus of the row.
    auto filled = vertical ? track.withTop (pos) : track.withRight (pos);
    g.setColour (active.trem.withMultipliedAlpha (0.62f));
    g.fillRoundedRectangle (filled, trackH * 0.5f);

    // Small flat grip: 8 px wide, 16 px tall, metal with a dark outline. The
    // previous 22 px sphere swallowed the whole 64 px row.
    const float gripW = vertical ? 14.0f : 8.0f;
    const float gripH = vertical ? 8.0f : 16.0f;
    const auto centre = vertical ? juce::Point<float> (area.getCentreX(), pos)
                                 : juce::Point<float> (pos, area.getCentreY());
    auto grip = juce::Rectangle<float> (gripW, gripH).withCentre (centre);
    const bool hot = slider.isMouseOverOrDragging();
    juce::ColourGradient kg (active.metalHi.withAlpha (hot ? 0.95f : 0.80f), grip.getX(), grip.getY(),
                             active.grip.darker (0.55f), grip.getRight(), grip.getBottom(), false);
    g.setGradientFill (kg);
    g.fillRoundedRectangle (grip, 2.5f);
    g.setColour (hot ? active.text.withAlpha (0.75f) : active.metalLo.withAlpha (0.85f));
    g.drawRoundedRectangle (grip.reduced (0.5f), 2.5f, 1.0f);
    g.setColour (active.metalHi.withAlpha (0.35f));
    g.drawLine (grip.getX() + 2.5f, grip.getCentreY(), grip.getRight() - 2.5f, grip.getCentreY(), 1.0f);
}

juce::Rectangle<float> SurgeLookAndFeel::buttonPlate (const juce::Button& b)
{
    return b.getLocalBounds().toFloat().reduced (3.0f, 2.0f);
}

void SurgeLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                             const juce::Colour&, bool hover, bool down)
{
    auto r = buttonPlate (b);
    juce::ColourGradient bg (active.btn.brighter (hover ? 0.18f : 0.05f), r.getX(), r.getY(),
                             active.btn.darker (down ? 0.35f : 0.10f), r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (active.stroke);
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
    g.setColour (active.metalHi.withAlpha (0.08f));
    g.drawRoundedRectangle (r.reduced (1.5f), 6.0f, 1.0f);
}

void SurgeLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b,
                                       bool, bool)
{
    // Текст Sin округлён в плитку кнопки и центрируется в ней, а не в целых
    // границах компонента: иначе квадратная кнопка шапки читается криво.
    auto area = b.getLocalBounds().toFloat();
    auto plate = buttonPlate (b);
    g.setFont (getTextButtonFont (b, (int) plate.getHeight()));
    g.setColour (b.findColour (juce::TextButton::textColourOffId)
                     .withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.5f));
    g.drawFittedText (b.getButtonText(), plate.toNearestInt(),
                      juce::Justification::centred, 1);
    juce::ignoreUnused (area);
}

void SurgeLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.5f);
    g.setColour (active.metalLo.withAlpha (0.55f));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (active.stroke.brighter (box.hasKeyboardFocus (false) ? 0.35f : 0.10f));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    juce::Path tri;
    const float tx = (float) width - 11.0f, ty = height * 0.5f;
    tri.addTriangle (tx, ty - 2.0f, tx + 6.0f, ty - 2.0f, tx + 3.0f, ty + 2.0f);
    g.setColour (active.textDim);
    g.fillPath (tri);
}

juce::Font SurgeLookAndFeel::getLabelFont (juce::Label&)          { return juce::Font (juce::FontOptions (13.0f)); }
juce::Font SurgeLookAndFeel::getComboBoxFont (juce::ComboBox&)    { return juce::Font (juce::FontOptions (13.0f)); }
juce::Font SurgeLookAndFeel::getPopupMenuFont()                   { return juce::Font (juce::FontOptions (13.0f)); }

juce::Font SurgeLookAndFeel::getTextButtonFont (juce::TextButton&, int height)
{
    // Квадратная кнопка шапки: символ масштабируется от высоты плитки,
    // иначе «?» и шестерёнка читаются как мелкий текст в 40 px полях.
    const auto size = juce::jlimit (13.0f, 22.0f, (float) height * 0.5f);
    return juce::Font (juce::FontOptions (size, juce::Font::bold));
}

juce::Rectangle<int> SurgeLookAndFeel::getTooltipBounds (const juce::String& tipText,
                                                         juce::Point<int> screenPos,
                                                         juce::Rectangle<int> parentArea)
{
    const juce::Font f (juce::FontOptions ("DejaVu Sans", 11.0f, juce::Font::plain));
    const int maxW = juce::jmin (320, juce::jmax (80, parentArea.getWidth() - 20));
    juce::AttributedString as;
    as.append (tipText, f, active.text);
    as.setWordWrap (juce::AttributedString::byWord);
    juce::TextLayout tl;
    tl.createLayout (as, (float) maxW);
    const int w = juce::jlimit (40, maxW, (int) std::ceil (tl.getWidth()) + 14);
    const int h = (int) std::ceil (tl.getHeight()) + 10;
    auto r = juce::Rectangle<int> (screenPos.x > parentArea.getRight() - w - 8 ? screenPos.x - w - 8 : screenPos.x + 12,
                                   screenPos.y + 20 - parentArea.getY(), w, h);
    r.setPosition (juce::jlimit (0, juce::jmax (0, parentArea.getRight() - w), r.getX()),
                   juce::jlimit (0, juce::jmax (0, parentArea.getBottom() - h), r.getY()));
    return r;
}

void SurgeLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.setColour (active.panelHi);
    g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 4.0f);
    g.setColour (active.stroke);
    g.drawRoundedRectangle (0.5f, 0.5f, w - 1.0f, h - 1.0f, 4.0f, 1.0f);
    juce::AttributedString as;
    as.append (text, juce::Font (juce::FontOptions ("DejaVu Sans", 11.0f, juce::Font::plain)), active.text);
    as.setWordWrap (juce::AttributedString::byWord);
    juce::TextLayout tl;
    tl.createLayout (as, (float) juce::jmax (10, w - 14));
    tl.draw (g, juce::Rectangle<float> (7.0f, 5.0f, (float) (w - 14), (float) (h - 10)));
}
} // namespace surge
