#pragma once

#include <juce_graphics/juce_graphics.h>

namespace surge
{
/** Theme tokens, runtime-swappable. No compile-time constants. */
struct Theme
{
    juce::String name = "A - Clinical";

    juce::Colour bg, panel, panelHi, stroke, divider;
    juce::Colour text, textDim;
    juce::Colour metalHi, metalLo;
    juce::Colour track, fill, grip;
    juce::Colour btn, btnHi, glass;
    juce::Colour trem, pan, dop, warn, ok, info, active;
    juce::Colour ledOff, ledOn;
    juce::Colour keyWhite, keyBlack;

    juce::Colour accentFor (int moduleIndex) const;

    static Theme clinical();
    static Theme mineral();
    static Theme lab();
    static juce::Array<Theme> all();
};

/** Every component that wants recolouring without restart implements this. */
struct ThemeAware
{
    virtual ~ThemeAware() = default;
    virtual void applyTheme (const Theme&) = 0;
};

/** Source of truth for the active theme. */
class ThemeManager
{
public:
    static ThemeManager& get();

    const Theme& getTheme() const noexcept { return theme; }
    void setTheme (const Theme& t);
    void setThemeByName (const juce::String& name);

    void add (ThemeAware* client);
    void remove (ThemeAware* client);

private:
    Theme theme = Theme::clinical();
    juce::Array<ThemeAware*> clients;
};
} // namespace surge
