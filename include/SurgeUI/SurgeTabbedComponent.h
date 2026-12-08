#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** Рисует ТОЛЬКО полосу вкладок. Отдельный объект, а не сам компонент:
    если TabbedComponent был бы LookAndFeel, страницы вкладок наследовали
    бы его через sendLookAndFeelChange() и теряли SurgeLookAndFeel —
    именно из-за этого слайдеры и тумблеры оставались системными. */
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

/** Полоса вкладок в языке SurgeUI. Компонент остаётся обычным
    TabbedComponent: LookAndFeel вкладок — отдельный SurgeTabBarPainter,
    а страницы и их дети живут на SurgeLookAndFeel окна. */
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
