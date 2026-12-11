#include "SurgeUI/CardOverlay.h"
#include "SurgeUI/Defaults.h"
#include "SurgeUI/Theme.h"

namespace surge
{
CardOverlay::CardOverlay (juce::String cardName) : name (cardName)
{
    ThemeManager::get().add (this);
    applyTheme (ThemeManager::get().getTheme());
}

CardOverlay::~CardOverlay() { ThemeManager::get().remove (this); }

void CardOverlay::close() { if (onClose) onClose(); }

void CardOverlay::showIn (juce::Component& parent, int width, int height)
{
    const int w = width > 0 ? width
                            : juce::jlimit (Defaults::cardMinWidth,
                                            parent.getWidth() - 40,
                                            Defaults::cardWidth);
    const int h = height > 0 ? height : 240;
    setBounds ((parent.getWidth() - w) / 2, (parent.getHeight() - h) / 2, w, h);
    setVisible (true);
    toFront (true);
}

void CardOverlay::applyTheme (const Theme& t)
{
    theme = t;
    repaint();
}

void CardOverlay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (0.5f);

    // The plate is fully opaque: panels and captions behind the card must not
    // show through it (that is exactly what read as "the logo shows through" —
    // the plate was showing through, not the logo).
    g.setColour (theme.panelHi);
    g.fillRoundedRectangle (b, Defaults::cardCorner);
    g.setColour (theme.stroke.brighter (0.25f));
    g.drawRoundedRectangle (b, Defaults::cardCorner, 1.0f);
    g.setColour (theme.metalHi.withAlpha (0.07f));
    g.drawRoundedRectangle (b.reduced (3.0f), Defaults::cardCorner - 2.0f, 1.0f);
    paintContent (g);
}

juce::Rectangle<int> CardOverlay::contentArea() const
{
    return getLocalBounds().reduced (Defaults::cardPaddingX, Defaults::cardPaddingY);
}

void CardOverlay::resized()
{
    layoutContent (contentArea());
    if (onResized) onResized (contentArea());
}

void CardOverlay::mouseUp (const juce::MouseEvent& e)
{
    if (handleClick (e.getPosition())) return;
    close();
}
} // namespace surge
