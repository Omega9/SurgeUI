#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** Paints ONLY the tab strip. A separate object rather than the component
    itself: if the TabbedComponent were the LookAndFeel, its pages would
    inherit it through sendLookAndFeelChange() and lose SurgeLookAndFeel —
    which is exactly why sliders and toggles stayed system-drawn. */
class SurgeTabBarPainter : public juce::LookAndFeel_V4
{
public:
    SurgeTabBarPainter();

    Theme theme = Theme::defaultTheme();
    bool moduleAccents = true;
    juce::Array<int> accents;

    juce::Colour accentForTab (const juce::TabBarButton&) const;

    // --- TabbedButtonBar::LookAndFeelMethods ------------------------------
    int getTabButtonSpaceAroundImage() override;
    int getTabButtonOverlap (int tabDepth) override;
    int getTabButtonBestWidth (juce::TabBarButton&, int tabDepth) override;
    juce::Rectangle<int> getTabButtonExtraComponentBounds (const juce::TabBarButton&,
                                                           juce::Rectangle<int>& textArea,
                                                           juce::Component& extraComp) override;
    void drawTabButton (juce::TabBarButton&, juce::Graphics&,
                        bool isMouseOver, bool isMouseDown) override;
    juce::Font getTabButtonFont (juce::TabBarButton&, float height) override;
    void drawTabButtonText (juce::TabBarButton&, juce::Graphics&,
                            bool isMouseOver, bool isMouseDown) override;
    void drawTabbedButtonBarBackground (juce::TabbedButtonBar&, juce::Graphics&) override;
    void drawTabAreaBehindFrontButton (juce::TabbedButtonBar&, juce::Graphics&,
                                       int w, int h) override;
    void createTabButtonShape (juce::TabBarButton&, juce::Path&,
                               bool isMouseOver, bool isMouseDown) override;
    void fillTabButtonShape (juce::TabBarButton&, juce::Graphics&, const juce::Path&,
                             bool isMouseOver, bool isMouseDown) override;
    juce::Button* createTabBarExtrasButton() override;
};

/** The tab strip in the SurgeUI language. The component stays an ordinary
    TabbedComponent: the tab LookAndFeel is a separate SurgeTabBarPainter, and
    the pages and their children live on the window's SurgeLookAndFeel. */
class SurgeTabbedComponent : public juce::TabbedComponent,
                             public ThemeAware
{
public:
    explicit SurgeTabbedComponent (juce::TabbedButtonBar::Orientation orientation);
    ~SurgeTabbedComponent() override;

    void applyTheme (const Theme&) override;
    void paint (juce::Graphics&) override;

    void setUseModuleAccents (bool on);
    bool getUseModuleAccents() const noexcept { return painter.moduleAccents; }

    void setTabAccentIndex (int tabIndex, int moduleIndex);
    int getTabAccentIndex (int tabIndex) const;

private:
    Theme theme = Theme::defaultTheme();
    SurgeTabBarPainter painter;
};
} // namespace surge
