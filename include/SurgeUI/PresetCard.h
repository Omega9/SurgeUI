#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/CardOverlay.h>
#include <SurgeUI/Presets.h>
#include <SurgeUI/SplitButton.h>

namespace surge
{
/** The preset picker as its own plate.

    Same rule set as every card (CardOverlay draws the frame, a click outside
    closes it), so a plugin gets one consistent picker by constructing this
    class instead of laying a bar into the panel. Contents:

        [<]  [ preset name ▾ ]  [>]        SAVE
        ------------------------------------------
        Export VST Preset

    The export button keeps the .vstpreset logic in the plugin: only the
    plugin knows its VST3 identity and the state blob to write. */
class PresetCard : public CardOverlay
{
public:
    explicit PresetCard (PresetManager& manager);
    ~PresetCard() override;

    void applyTheme (const Theme&) override;
    void layoutContent (juce::Rectangle<int> area) override;

    /** Asks the user for a name, then saves. */
    std::function<void()> onSaveRequested;

    /** Writes the current preset as a .vstpreset. */
    std::function<void()> onExportRequested;

    /** Called after a preset has been chosen from the card's list. The plate
        is a picker: the caller closes it, the library does not. */
    std::function<void (int)> onPresetChosen;

    /** Re-reads the manager: call after the list changed from outside. */
    void refresh();

    /** The card's own combo box, so the bar on the panel can share the list
        instead of keeping a second one in sync by hand. */
    juce::ComboBox& getComboBox() noexcept { return box; }

protected:
    /** Clicks on the card's own buttons must not close it. */
    bool handleClick (const juce::Point<int>&) override;

private:
    PresetManager& presets;
    juce::Label title;
    /** As in the strip on the panel: both arrows are one tile of two halves. */
    SplitButton step { juce::String::fromUTF8 ("\xe2\x80\xb9"),
                       juce::String::fromUTF8 ("\xe2\x80\xba") };
    juce::TextButton save { "SAVE" };
    juce::TextButton exportPreset { "Export VST Preset" };
    juce::ComboBox box;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetCard)
};
} // namespace surge
