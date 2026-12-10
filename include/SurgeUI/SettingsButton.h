#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "SurgeUI/Theme.h"

namespace surge
{
/** Template settings button: a gear on the same plate as every other button,
    opening the settings card. Every plugin puts its settings behind this
    control, so the entry point is in the same place and looks the same. */
class SettingsButton : public juce::Button,
                       public ThemeAware
{
public:
    SettingsButton();
    ~SettingsButton() override;

    /** Settings card state, so the button shows it is open. */
    void setCardOpen (bool open) { cardOpen = open; repaint(); }
    bool isCardOpen() const noexcept { return cardOpen; }

    /** Opens the settings card; the card lives in the library so every plugin
        gets the same one. */
    std::function<void()> onClick;

    /** Hidden entry point to the layout editor in a release build.

        In a dev build the editor is a switch inside Settings, where it is
        discoverable. In a release build there is no visible way in, but the
        tool still has to be reachable for support: three right-clicks in a
        row on the gear open it. Two consecutive right-clicks reset the count,
        so a stray right-click cannot leave the build "armed". */
    std::function<void()> onSecretLayoutEntry;

    /** Right-clicks needed in a row to open the layout editor. */
    static constexpr int secretClicks = 3;

    void applyTheme (const Theme&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void paintButton (juce::Graphics&, bool over, bool down) override;

    /** Draws the gear glyph centred in `area`; shared so a plugin can reuse
        it in a menu header or a toolbar. */
    static void drawGear (juce::Graphics&, juce::Rectangle<float> area,
                          juce::Colour stroke, juce::Colour hole);

private:
    bool cardOpen = false;
    int secretCount = 0;
    juce::uint32 lastSecretMs = 0;
};
} // namespace surge
