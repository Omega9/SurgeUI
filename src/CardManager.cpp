#include "SurgeUI/CardManager.h"

namespace surge
{
CardOverlay& CardManager::add (CardOverlay& card)
{
    if (std::find (cards.begin(), cards.end(), &card) == cards.end())
        cards.push_back (&card);

    // The card reports "close me" through onClose; the manager is the one
    // place that decides what that means.
    card.onClose = [this, &card] { hide (card); };
    card.setVisible (false);
    return card;
}

void CardManager::addOpener (const juce::Component& opener)
{
    openers.push_back (&opener);
}

void CardManager::show (CardOverlay& card, juce::Component& parent, int width, int height)
{
    // One card at a time: a second card on top of the first made the editor
    // look stuck, because the hidden one still swallowed clicks.
    for (auto* c : cards)
        if (c != &card) c->setVisible (false);

    card.showIn (parent, width, height);
    notifyChanged();
}

void CardManager::hide (CardOverlay& card)
{
    card.setVisible (false);
    notifyChanged();
}

void CardManager::closeAll()
{
    for (auto* c : cards) c->setVisible (false);
    notifyChanged();
}

void CardManager::notifyChanged()
{
    // Один колбэк на все действия менеджера: редактор в одном месте
    // сбрасывает подсветку кнопок-открывателей (шестерёнка светится, пока
    // её плашка открыта). Раньше каждый плагин помнил об этом сам, и
    // на Autophony шестерёнка оставалась светящейся после Esc.
    if (onVisibilityChanged) onVisibilityChanged (isAnyOpen());
}

bool CardManager::isAnyOpen() const
{
    for (auto* c : cards)
        if (c->isVisible()) return true;
    return false;
}

bool CardManager::isOpen (const CardOverlay& card) const
{
    return card.isVisible();
}

bool CardManager::isOpenerOrInside (juce::Component* c) const
{
    for (auto* p = c; p != nullptr; p = p->getParentComponent())
    {
        for (auto* card : cards)
            if (p == card) return true;          // inside a card: its business
        for (auto* opener : openers)
            if (p == opener) return true;        // opens its own card
    }
    return false;
}

bool CardManager::handlePress (const juce::MouseEvent& e)
{
    if (! isAnyOpen()) return false;

    // A press inside a card is handled by the card (CardOverlay::mouseUp
    // calls close() itself), and a press on an opener must reach that
    // control, otherwise the gear would close the card and reopen it in the
    // same click.
    if (isOpenerOrInside (e.eventComponent)) return false;

    closeAll();
    return true;
}

bool CardManager::handleKey (const juce::KeyPress& k)
{
    if (k != juce::KeyPress::escapeKey || ! isAnyOpen()) return false;
    closeAll();
    return true;
}
} // namespace surge
