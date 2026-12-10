#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/CardOverlay.h"
#include <vector>

namespace surge
{
/** Owns the set of overlay cards of one editor.

    Every SurgeUI plugin repeated the same four things by hand: show one card
    and hide the rest, close on a click outside it, close on Escape, and keep
    the gear/preset-strip buttons from closing and reopening their own card in
    the same click. The rules were correct but copied per plugin, and the
    exception for the opening control was the part most often forgotten.

    One manager enforces them:

      - show() closes everything else first, so two cards never stack;
      - a press outside every card closes all of them;
      - Escape closes all of them;
      - a press on a registered "opener" (the gear, the preset strip) is left
        to that control, so its own click can open its card again.

    The manager does not own the cards: it holds pointers and the editor keeps
    them alive. */
class CardManager
{
public:
    CardManager() = default;

    /** Called after any show/hide/closeAll, with "any card open".

        The editor uses it for the one thing it still owns: lighting the
        opener button while its card is up. Having it here means a plugin
        cannot forget to clear the light on Escape. */
    std::function<void (bool anyOpen)> onVisibilityChanged;

    /** Registers a card. Returns the card for chaining. */
    CardOverlay& add (CardOverlay& card);

    /** Registers a control that opens a card: a press on it is not treated as
        "outside" even though the card is closed by that press. */
    void addOpener (const juce::Component& opener);

    /** Shows `card` centred in `parent` and hides the others. */
    void show (CardOverlay& card, juce::Component& parent,
               int width = -1, int height = -1);

    /** Hides `card` if it is the visible one. */
    void hide (CardOverlay& card);

    /** Hides every card and clears the opener flags. */
    void closeAll();

    /** True when any card is visible. */
    bool isAnyOpen() const;

    /** True when `card` is the visible card. */
    bool isOpen (const CardOverlay& card) const;

    /** Call from the editor's mouseDown (registered with
        addMouseListener(this, true)). Returns true when the press was
        consumed by card handling, so the caller can stop. */
    bool handlePress (const juce::MouseEvent& e);

    /** Call from the editor's keyPressed. Returns true when Escape closed
        something. */
    bool handleKey (const juce::KeyPress& k);

    /** Re-shows nothing; hides all. Call from the editor destructor. */
    void clear() { cards.clear(); openers.clear(); }

private:
    bool isOpenerOrInside (juce::Component* c) const;
    void notifyChanged();

    std::vector<CardOverlay*> cards;
    std::vector<const juce::Component*> openers;
};
} // namespace surge
