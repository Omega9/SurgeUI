#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/Theme.h"

namespace surge
{
/** The plugin mark, drawn once and used everywhere.

    Rules (see ideas/0016 and 0017): the header shows it left of the title,
    About shows it above the name at a larger size. The image comes from
    `themes/<theme>/icons/logo.(png|svg|webp)` when the theme supplies one;
    otherwise a procedural mark is drawn, so the demo and a plugin without
    artwork still look like the same family. */
namespace Logo
{
    /** Draws the mark into `area`, keeping its aspect ratio.

        `image` — готовая картинка от плагина (как в Autophony). Если она
        пустая, берётся `icons/logo` темы, а если нет и её — процедурный
        знак. Одна функция на шапку и About: они не могут разойтись. */
    void draw (juce::Graphics&, juce::Rectangle<float> area, const Theme&,
               const juce::Image& image = {});

    /** Draws a logo FILE: SVG stays vector, PNG/WebP/JPEG keep their alpha.
        One entry point for the header, About and a plugin's own artwork. */
    void drawFile (juce::Graphics&, juce::Rectangle<float> area, const juce::File&);

    /** The area the mark occupies inside a given box, square and centred. */
    juce::Rectangle<float> fitted (juce::Rectangle<float> box);

    /** True when the theme ships its own logo. */
    bool hasImage (const Theme&);
} // namespace Logo
} // namespace surge
