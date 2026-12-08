#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** The TrePan drawing language, moved here once and reused everywhere. */
class SurgeLookAndFeel : public juce::LookAndFeel_V4, public ThemeAware
{
public:
    SurgeLookAndFeel();

    void applyTheme (const Theme&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle,
                           juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool hover, bool down) override;
    /** Linear sliders are drawn from the theme tokens, never from the
        LookAndFeel_V4 defaults whose track/thumb come out system blue. */
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float min, float max, juce::Slider::SliderStyle,
                           juce::Slider&) override;
    void drawLinearSliderBackground (juce::Graphics&, int x, int y, int w, int h,
                                     float, float, float, juce::Slider::SliderStyle,
                                     juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&,
                               const juce::Colour& bg, bool hover, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool hover, bool down) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool down,
                       int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;

    /** Layout metrics every control agrees on. */
    struct Metrics
    {
        float knobArcThickness = 0.13f;
        float knobBodyInset = 0.18f;
        float cornerRadius = 9.0f;
        float plateRadius = 9.0f;
        int   headerHeight = 76;
        int   bottomHeight = 88;
    };
    Metrics metrics;

    const Theme& getTheme() const noexcept { return active; }

    /** Rect of the button's drawn plate; icon-only buttons centre their glyph
        inside it, so a square header button fills evenly without clipping. */
    static juce::Rectangle<float> buttonPlate (const juce::Button& b);
    juce::Font getTextButtonFont (juce::TextButton&, int) override;

private:
    void paintPlate (juce::Graphics&, juce::Rectangle<float>) const;
    Theme active;
};
} // namespace surge
