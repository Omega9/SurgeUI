#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>
#include <map>

namespace surge
{
/** The TrePan drawing language, moved here once and reused everywhere. */
class SurgeLookAndFeel : public juce::LookAndFeel_V4, public ThemeAware
{
public:
    SurgeLookAndFeel();
    ~SurgeLookAndFeel() override;

    void applyTheme (const Theme&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle,
                           juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool hover, bool down) override;
    /** A square with a tick (checkbox) or a circle with a dot (radio).
        Radio buttons are drawn as circles, like little switches. */
    void drawTickBox (juce::Graphics&, juce::Component&,
                      float x, float y, float w, float h,
                      bool ticked, bool isEnabled,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;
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

    /** A progress bar in the theme palette: a dark rounded trough, a brass
        fill and a percentage caption in the middle. The default
        LookAndFeel_V4 drew a blue bar from the system highlight colour. */
    void drawProgressBar (juce::Graphics&, juce::ProgressBar&,
                          int width, int height, double progress,
                          const juce::String& textToShow) override;

private:
    void paintPlate (juce::Graphics&, juce::Rectangle<float>) const;

    /** One and the same ball for a switch, a checkbox and a slider handle:
        a metal sphere with a dark bevel and a light highlight. */
    void paintKnobBall (juce::Graphics&, juce::Rectangle<float> area,
                        bool on, bool hot) const;

    /** The theme's image for an element, when themes/<name>/icons has one.
        The cache keeps a juce::Image per path and re-reads on a theme change:
        otherwise the file would be loaded from disk every frame. */
    juce::Image themeImage (const juce::String& element) const;
    mutable std::map<juce::String, juce::Image> imageCache;
    mutable juce::String imageCacheTheme;

    /** Recursively send lookAndFeelChanged down the component tree and repaint
        them: setColour alone does not refresh live components. */
    void notifyThemeChanged (juce::Component&) const;

    /** A switch as in TrePan: a sunken slot, a rocking ball, a dot on the
        right. Separate from the checkbox — different shape, different meaning. */
    void drawSwitch (juce::Graphics&, juce::Rectangle<float> area,
                     bool on, bool hover, const juce::ToggleButton&) const;

    Theme active;
    /** The light palette (tile): metal is drawn as an outline, not a highlight. */
    bool lightTheme = false;
};
} // namespace surge
