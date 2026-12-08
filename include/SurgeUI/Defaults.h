#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace surge
{
/** Template metrics for every plugin built on SurgeUI.
    One place for the numbers the demo uses, so a new plugin starts from the
    same header, title, buttons and cards instead of inventing its own. */
struct Defaults
{
    /** Header strip. */
    static constexpr int headerHeight    = 96;
    static constexpr int headerPadding   = 24;

    /** Square header buttons (DICE, help, undo...). */
    static constexpr int buttonSize      = 40;
    static constexpr int buttonGap       = 8;    // и внутри пар, и между группами
    static constexpr int groupGap        = 16;   // между соседними группами/одиночками
    static constexpr int buttonInsetY    = 28;   // vertical offset inside the header

    /** Title block, drawn exactly like TrePan. */
    static constexpr int titleX          = 24;
    static constexpr int titleY          = 4;
    static constexpr int titleWidth      = 380;
    static constexpr int titleHeight     = headerHeight - 8;
    static constexpr float titleMin      = 30.0f;
    static constexpr float titleMax      = 50.0f;
    static constexpr float titleRatio    = 0.72f;  // blockHeight * ratio, clamped
    static constexpr const char* titleFont = "DejaVu Serif";

    static constexpr int subtitleHeight  = 16;
    static constexpr int subtitleBottomGap = 26;

    /** Cards (About, Help, any future overlay). */
    static constexpr int cardWidth       = 460;
    static constexpr int cardMinWidth    = 360;
    static constexpr int cardPaddingX    = 18;
    static constexpr int cardPaddingY    = 14;
    static constexpr float cardCorner    = 10.0f;

    static juce::Font titleFontFor (int blockHeight);
    static juce::Font cardTitleFont();
    static juce::Font cardBodyFont();
    static juce::Font cardLinkFont();

    /** Bounds helpers so plugins place things the same way. */
    static juce::Rectangle<int> titleArea();
    /** Bounds of the n-th vertical slot, counting from the right edge.
        Each slot is `buttonGap` wider than the button, so every step from one
        button to the next is exactly buttonGap regardless of pair grouping. */
    static juce::Rectangle<int> headerSlot (int windowWidth, int indexFromRight);
};
} // namespace surge
