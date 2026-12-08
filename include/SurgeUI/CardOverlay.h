#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/Theme.h"

namespace surge
{
/** Base class for every overlay card (About, Help, and any future one).

    One rule set for all of them:
      - a click anywhere on the card closes it (subclasses may consume a click
        first via handleClick());
      - a click outside is handled by the editor owning the card, which calls
        close() — the card never decides about outside clicks itself;
      - content is laid out inside contentArea() so every card has the same
        insets and the same frame.

    A new plugin writes a subclass with layoutContent() and paintContent();
    it does not re-implement frame painting or click handling. */
class CardOverlay : public juce::Component,
                    public ThemeAware
{
public:
    explicit CardOverlay (juce::String cardName);
    ~CardOverlay() override;

    std::function<void()> onClose;

    /** Called after layoutContent(); lets an owner resize an embedded page
        without subclassing the card for one host. */
    std::function<void (juce::Rectangle<int>)> onResized;

    /** Requests closing; the owner decides what that means. */
    void close();

    /** Shows the card centred in parent, at the template size. */
    void showIn (juce::Component& parent, int width = -1, int height = -1);

    void applyTheme (const Theme&) override;
    void paint (juce::Graphics&) override;
    void resized() override;

    /** Area inside the frame, after the template insets. */
    juce::Rectangle<int> contentArea() const;

protected:
    /** Called on every resize with the inner area. */
    virtual void layoutContent (juce::Rectangle<int> area) = 0;

    /** Drawn after the frame, before children. */
    virtual void paintContent (juce::Graphics&) {}

    /** Reaction to a click on the card. Return true to keep the card open. */
    virtual bool handleClick (const juce::Point<int>&) { return false; }

    void mouseUp (const juce::MouseEvent&) override;

    Theme theme = Theme::defaultTheme();

private:
    juce::String name;
};
} // namespace surge
