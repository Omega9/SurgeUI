#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** A module section: plate, accent strip on top, enable switch, title.
    The strip is the enable indicator, exactly as in TrePan: saturated
    module colour when on, desaturated grey when off. */
class ModulePanel : public juce::Component, public ThemeAware
{
public:
    ModulePanel (const juce::String& title, juce::Colour accentColour);
    ~ModulePanel() override;

    /** Content area below the strip and title row. */
    juce::Rectangle<int> getContentArea() const;

    void setEnabled (bool on);
    bool isEnabled() const noexcept { return enabled; }

    /** Called when the switch is clicked (before any host parameter). */
    std::function<void (bool)> onEnabledChanged;
    /** Exposed so a ParameterBinder can attach the host parameter. */
    juce::ToggleButton& getToggleButton() noexcept { return toggle; }

    void setAccent (juce::Colour c) { accent = c; repaint(); }
    juce::Colour getAccent() const noexcept { return accent; }

    void paint (juce::Graphics&) override;
    void resized() override;
    void applyTheme (const Theme&) override;

private:
    Theme theme = Theme::defaultTheme();
    juce::String title;
    juce::Colour accent;
    juce::ToggleButton toggle { "ON" };
    bool enabled = true;
};
} // namespace surge
