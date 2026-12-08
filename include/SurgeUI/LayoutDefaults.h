#pragma once

#include <juce_graphics/juce_graphics.h>

namespace surge
{
/** Compiled default layout for the template window (1180x760, grid 8 px).

    These are the numbers a plugin ships with. layout.json is only an override:
    when the file sits next to the executable (or next to the VST3 bundle) it
    is read on start and replaces the entries it names. */
struct LayoutDefaults
{
    struct Item
    {
        const char* name;
        float x, y, w, h;      // grid cells
    };

    static constexpr int grid = 8;
    static constexpr int baseWidth  = 1180;
    static constexpr int baseHeight = 760;

    /** Every movable rectangle: header buttons, stage, panels, EQ, keyboard,
        bottom row. Coordinates from the reference layout. */
    static constexpr Item items[] = {
        { "header.settings", 227.0f,   4.0f,  5.0f,  5.0f },
        { "header.help",     221.0f,   4.0f,  5.0f,  5.0f },
        { "header.dice",     215.0f,   4.0f,  5.0f,  5.0f },
        { "header.undo",     204.0f,   4.0f,  5.0f,  5.0f },
        { "header.redo",     209.0f,   4.0f,  5.0f,  5.0f },
        { "header.ab",       182.0f,   4.0f, 11.0f,  5.0f },
        { "header.reset",    194.0f,   4.0f,  9.0f,  5.0f },
        { "stage",             3.0f,  12.0f,230.0f, 14.0f },
        { "panel.0",           3.0f,  27.0f, 76.0f, 37.0f },
        { "panel.1",          80.0f,  27.0f, 76.0f, 37.0f },
        { "panel.2",         157.0f,  27.0f, 76.0f, 37.0f },
        { "eq",                3.0f,  65.0f,230.0f, 38.0f },
        { "kb",                3.0f, 104.0f,230.0f, 17.0f },
        { "bottom",            3.0f, 122.0f,230.0f, 10.0f },
    };

    static constexpr int numItems = (int) (sizeof (items) / sizeof (items[0]));

    /** Fills `store` with the compiled defaults, so a missing item always has
        a home and export writes a complete file. */
    template <typename Store>
    static void apply (Store& store, juce::Rectangle<int> window)
    {
        for (const auto& it : items)
        {
            const auto r = scaled (it, window);
            if (! r.isEmpty())
                store.set (it.name, r);
        }
    }

    static juce::Rectangle<int> scaled (const Item& it, juce::Rectangle<int> window)
    {
        return {
            juce::roundToInt (it.x * (float) window.getWidth()  / (float) baseWidth),
            juce::roundToInt (it.y * (float) window.getHeight() / (float) baseHeight),
            juce::roundToInt (it.w * (float) window.getWidth()  / (float) baseWidth),
            juce::roundToInt (it.h * (float) window.getHeight() / (float) baseHeight)
        };
    }

    static const Item* find (const juce::String& name)
    {
        for (const auto& it : items)
            if (name == it.name) return &it;
        return nullptr;
    }
};
} // namespace surge
