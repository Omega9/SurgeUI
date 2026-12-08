#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace surge
{
/** Template raster. Every size in a plugin layout is a whole number of cells,
    so the header, panels and gaps line up without per-pixel nudging.

    Sizes are written in cells in layout.json; Grid turns them into pixels for
    the current window. `snap()` keeps dragging and resizing on the raster. */
struct Grid
{
    static constexpr int cell = 8;

    static int px (int cells) noexcept            { return cells * cell; }
    static int px (float cells) noexcept          { return juce::roundToInt (cells * (float) cell); }
    static int cells (int pixels) noexcept        { return juce::roundToInt ((float) pixels / (float) cell); }
    static int snap (int pixels) noexcept         { return cells (pixels) * cell; }
    static float snap (float pixels) noexcept     { return (float) snap (juce::roundToInt (pixels)); }

    static juce::Rectangle<int> snap (juce::Rectangle<int> r) noexcept
    {
        return r.withPosition (snap (r.getX()), snap (r.getY())).withSize (snap (r.getWidth()), snap (r.getHeight()));
    }

    static juce::Point<int> snap (juce::Point<int> p) noexcept { return { snap (p.x), snap (p.y) }; }

    /** True when a rectangle already sits exactly on the raster. */
    static bool onGrid (juce::Rectangle<int> r) noexcept
    {
        return r.getX() % cell == 0 && r.getY() % cell == 0
            && r.getWidth() % cell == 0 && r.getHeight() % cell == 0;
    }
};
} // namespace surge
