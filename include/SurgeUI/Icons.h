#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** Icons for the header actions every SurgeUI plugin shares.

    Lookup order for an action name:
      1. themes/<name>/icons/<action>.(svg|png|webp) — the theme overrides it;
      2. the procedural path built here.
    Both are drawn inside the same box with the same optical weight, so a
    themed icon and a built-in one sit side by side without fighting.

    The procedural set is deliberately small: only glyphs that read at 26 px
    inside a 40 px button. Anything more decorative belongs in a theme. */
namespace Icons
{
    /** Draws the icon for `action` ("header.settings", "undo", "reset",
        "redo", "help", "dice", "ab"...). Returns false when the name is
        unknown and nothing was drawn. */
    bool draw (juce::Graphics&, const juce::String& action,
               juce::Rectangle<float> area, const Theme&, juce::Colour colour);

    /** True when the theme supplies an image for this action. */
    bool hasImage (const juce::String& action);

    /** Bounding box an icon is expected to occupy inside a button plate:
        a square inset from the plate, the same for every icon. */
    juce::Rectangle<float> iconBox (juce::Rectangle<float> plate);

    /** Normalises an "header.undo"/"undo" pair to the same short name. */
    juce::String shortName (const juce::String& action);
} // namespace Icons
} // namespace surge
