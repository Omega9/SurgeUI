#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace surge
{
/** Interface standards shared by every plugin built on SurgeUI.

    These numbers are deliberately not per-plugin settings: the whole point is
    that a SurgeUI plugin is recognisable by its header, the size and spacing
    of its buttons and the place of its title. A plugin may compose its body
    freely; the header strip it gets from here.

    Anything a plugin *must* supply (title, subtitle, actions) is a parameter
    of SurgeHeader, not a constant. Anything here is a constant on purpose. */
namespace HIG
{
    // --- Header strip -----------------------------------------------------
    inline constexpr int headerHeight     = 96;
    inline constexpr int headerPadding    = 24;

    /** Square header buttons.

        Compact on purpose: 28 px reads as hardware next to a 40 px slab, and
        the whole action row loses 30 % of its width — that is what makes a
        logo + title + preset bar + actions fit on one line without hiding
        anything. */
    inline constexpr int buttonSize       = 28;
    inline constexpr int buttonGap        = 6;    // within a pair and between singles
    inline constexpr int groupGap         = 12;   // between neighbouring groups
    inline constexpr int buttonInsetY     = headerHeight / 2 - buttonSize / 2;   // vertically centred

    /** When the action row cannot fit on one line, actions continue on a
        second line. Two compact rows are still shorter than one slab row and
        nothing has to be hidden. */
    inline constexpr int actionRows       = 2;
    inline constexpr int actionRowGap     = 6;

    /** Title block. */
    inline constexpr int titleX           = 24;
    inline constexpr int titleY           = 4;
    // 430, not 380: with the logo left of the name (as in TrePan) the word
    // "Autophony" at 50 px takes 305 px, and it was clipped at 380.
    inline constexpr int titleWidth       = 430;
    inline constexpr int titleHeight      = headerHeight - 8;
    inline constexpr float titleMin       = 30.0f;
    inline constexpr float titleMax       = 50.0f;
    inline constexpr float titleRatio     = 0.72f;  // block height * ratio, clamped

    inline constexpr int subtitleHeight   = 16;
    inline constexpr int subtitleBottomGap = 26;

    /** Grid used by the layout editor; header slots snap to it. */
    inline constexpr int gridCell         = 4;

    /** Corners of every plate: panels, cards, header buttons. */
    inline constexpr float cornerRadius   = 9.0f;

    /** Header actions, right to left. The order below is the canonical order
        and is what makes two different plugins look like the same family. */
    enum class Action
    {
        settings,
        help,
        dice,
        undo,
        redo,
        ab,
        reset
    };

    /** Stable identifier used in layout.json and for theme icons. */
    const char* actionName (Action);

    /** Title block in component coordinates. */
    juce::Rectangle<int> titleArea();

    /** Subtitle line, pinned to the bottom edge of the strip. */
    juce::Rectangle<int> subtitleArea();

    /** Rect of the n-th action slot, counted from the right edge.
        Every step is exactly buttonGap, so a run of singles is even. */
    juce::Rectangle<int> slot (int windowWidth, int indexFromRight);
} // namespace HIG
} // namespace surge
