#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Presets.h>
#include <SurgeUI/Theme.h>
#include <SurgeUI/SplitButton.h>

namespace surge
{
/** A preset row: [<] [name ▾] [>] [SAVE].

    One control for every SurgeUI plugin, so saving and recalling sounds is
    the same gesture everywhere. The bar owns no state: PresetManager keeps
    the list, the plugin keeps the parameters. */
class PresetBar : public juce::Component,
                  public ThemeAware
{
public:
    explicit PresetBar (PresetManager& manager);
    ~PresetBar() override;

    void applyTheme (const Theme&) override;
    void paint (juce::Graphics&) override;
    void resized() override;

    /** Asks the user for a name, then saves. */
    std::function<void()> onSaveRequested;

    /** Saves the current preset as a .vstpreset. The plugin supplies the
        target file because only it knows its VST3 identity and state. */
    std::function<void()> onExportRequested;

    /** A click on the preset NAME (not on the arrows and not on SAVE).
        The plugin opens its preset plate from here, so the strip on the panel
        stays the quick way to step through sounds. */
    std::function<void()> onNameClicked;

public:
    /** Re-reads the preset list (after the plate saved something). */
    void refresh();

    /** Shows or hides the SAVE / VST3 buttons. A plugin whose preset plate
        already carries save and export turns them off here, so the same
        action is not offered twice on one screen. */
    void setShowSaveExport (bool shouldShow);

    /** Hides only the export button, keeping SAVE. A plugin that exports
        through its own plate still keeps the quick save. */
    void setShowExport (bool shouldShow);

    bool isShowingSaveExport() const noexcept { return showSaveExport; }

private:

    PresetManager& presets;
    bool showSaveExport = true;
    bool showExport = true;
    Theme theme = Theme::defaultTheme();
    /** Both arrows are one tile with two halves: the back / forward order is
        set by the component itself, not by the edge the layout counts from. */
    SplitButton step { juce::String::fromUTF8 ("\xe2\x80\xb9"),
                       juce::String::fromUTF8 ("\xe2\x80\xba") };
    juce::TextButton save { "SAVE" }, exp { "VST3" };
    juce::ComboBox box;

    /** Sits over the combo box and reports a click on the name. The combo
        keeps its own mouse handling for the drop-down list. */
    struct NameHit : public juce::Component
    {
        std::function<void()> onClick;
        void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); }
    };
    NameHit nameHit;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBar)
};
} // namespace surge
