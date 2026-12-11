#pragma once

#include <juce_graphics/juce_graphics.h>
#include <juce_data_structures/juce_data_structures.h>
#include <map>

namespace surge
{
/** Theme tokens, runtime-swappable. No compile-time constants.

    A theme is a set of colours plus the path of the directory it was loaded
    from. A theme directory holds theme.json (colours) and, optionally,
    artwork: svg/png/webp whose names are tied to elements. Missing values
    are taken from the default theme. */
struct Theme
{
    juce::String name = "default";

    juce::Colour bg, panel, panelHi, stroke, divider;
    juce::Colour text, textDim;
    juce::Colour metalHi, metalLo;
    juce::Colour track, fill, grip;
    juce::Colour btn, btnHi, glass;
    juce::Colour trem, pan, dop, warn, ok, info, active;
    juce::Colour ledOff, ledOn;
    /** States of a "live" indicator: glow — signal present, hot — heated
        (frozen). Optional: when theme.json omits them, the defaults from
        defaultTheme() are used, derived from ledOn and active. */
    juce::Colour glow, hot;
    juce::Colour keyWhite, keyBlack;
    juce::Colour selection, scrollThumb, menuHighlight;

    // --- Fonts ------------------------------------------------------------
    // A family name plus a size multiplier. Separate tokens rather than one
    // "font", because the title is almost always a serif and captions are a
    // grotesque, and a theme must be able to change them independently.
    juce::String fontTitle = "DejaVu Serif";
    juce::String fontBody  = "DejaVu Sans";
    float fontScaleTitle = 1.0f;
    float fontScaleBody  = 1.0f;

    /** Grain density on panels, 0..1. Zero is a smooth panel (default);
        Aged sets a non-zero value, so the theme differs by more than colour. */
    float grain = 0.0f;

    /** Paints grain over a panel area when the theme defines it. */
    void drawGrain (juce::Graphics&, juce::Rectangle<float> area, float radius) const;

    /** Font by role: title / body. The size is multiplied by the theme's
        factor. An unknown role returns body. */
    juce::Font font (const juce::String& role, float height,
                     bool bold = false) const;

    /** Directory the theme was loaded from. Empty for a built-in theme. */
    juce::File sourceDir;

    /** Name of the template this theme inherits missing keys from (the
        "extends" entry in theme.json). "default" for an ordinary theme. */
    juce::String parentName = "default";
    /** Image bindings from theme.json: "images": {"knob": "icons/knob.png"}.
        Paths are relative to the theme directory. */
    std::map<juce::String, juce::String> imagePaths;
    /** Image paths of the parent theme (default), used when ours has none. */
    std::map<juce::String, juce::String> fallbackImagePaths;
    /** Parent theme directory used to look up missing images. */
    juce::File fallbackDir;
    /** Image for an element: first our own from "images", then
        <sourceDir>/icons/<element>.(svg|png|webp), then the same in default.
        Empty means it is drawn procedurally. */
    juce::File imageFor (const juce::String& element) const;
    /** The image itself, when there is one. */
    bool hasImage (const juce::String& element) const;

    juce::Colour accentFor (int moduleIndex) const;

    /** The built-in default theme: A Clinical. */
    static Theme defaultTheme();

    /** Palette 1.0 (a cold blue-grey with bright module accents).
        It lives here, not in a plugin: a plugin that started with its own
        scheme moves to the library theme and only switches it. */
    static Theme originalTheme();

    /** Load from a directory: theme.json layered over defaultTheme().
        Missing keys leave the default values untouched. */
    static Theme loadFromDirectory (const juce::File& dir, const Theme& fallback);

    /** Write to theme.json (every token). */
    bool saveToDirectory (const juce::File& dir) const;

    /** Token ↔ colour pairs: one list for JSON, saving and debugging. */
    struct Token { const char* key; juce::Colour Theme::*member; };
    static const juce::Array<Token>& tokens();

    /** The theme as a tree of colours (for JSON). */
    juce::var toVar() const;
    /** Layer a tree over the theme: unknown keys are ignored. */
    void applyVar (const juce::var& v);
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

    /** Available themes: default plus every directory in the themes folder. */
    const juce::Array<Theme>& getThemes() const noexcept { return themes; }

    /** Root for theme lookup: <app>/themes, or the SURGEUI_THEMES variable. */
    static juce::File themesRoot();

    /** Re-read the theme directories. The active theme is kept by name. */
    void rescan();

    void setTheme (const Theme& t);
    void setThemeByName (const juce::String& name);

    void add (ThemeAware* client);
    void remove (ThemeAware* client);

private:
    ThemeManager();

    Theme theme;
    juce::Array<Theme> themes;
    juce::Array<ThemeAware*> clients;
};
} // namespace surge
