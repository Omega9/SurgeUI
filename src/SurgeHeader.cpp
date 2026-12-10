#include <SurgeUI/Defaults.h>
#include <SurgeUI/HIG.h>
#include <SurgeUI/SurgeHeader.h>

namespace surge
{
const char* HIG::actionName (HIG::Action a)
{
    switch (a)
    {
        case Action::settings: return "header.settings";
        case Action::help:     return "header.help";
        case Action::dice:     return "header.dice";
        case Action::undo:     return "header.undo";
        case Action::redo:     return "header.redo";
        case Action::ab:       return "header.ab";
        case Action::reset:    return "header.reset";
    }
    return "";
}

juce::Rectangle<int> HIG::titleArea()
{
    return { titleX, titleY, titleWidth, titleHeight };
}

juce::Rectangle<int> HIG::subtitleArea()
{
    return { titleX, headerHeight - subtitleBottomGap, 460, subtitleHeight };
}

juce::Rectangle<int> HIG::slot (int windowWidth, int indexFromRight)
{
    const int right = windowWidth - headerPadding - buttonSize;
    const int x = right - indexFromRight * (buttonSize + buttonGap);
    return { x, buttonInsetY, buttonSize, buttonSize };
}

// ---------------------------------------------------------------------------
SurgeHeader::SurgeHeader()
{
    theme = ThemeManager::get().getTheme();
    ThemeManager::get().add (this);

    // The strip must receive clicks for the title itself (it opens About in
    // every plugin), and its registered buttons must receive them too. With
    // (false, ...) the header's own mouseUp never ran, so the title was dead.
    setInterceptsMouseClicks (true, true);
}

SurgeHeader::~SurgeHeader() { ThemeManager::get().remove (this); }

void SurgeHeader::setTitle (const juce::String& text)    { titleText = text; repaint(); }
void SurgeHeader::setSubtitle (const juce::String& text) { subtitleText = text; repaint(); }

void SurgeHeader::addAction (HIG::Action action, juce::Component& button)
{
    addAction (action, button, nextSlot);
}

void SurgeHeader::addAction (HIG::Action action, juce::Component& button, int slotIndex)
{
    entries.push_back ({ action, &button, slotIndex });
    nextSlot = juce::jmax (nextSlot, slotIndex + 1);

    // A button may already belong to a parent when it is registered (the
    // plugin adds it to itself first); reparent it into the strip so it is
    // painted and hit-tested in the same place it is drawn.
    if (button.getParentComponent() != this)
        addAndMakeVisible (button);
    else
        button.toFront (false);

    resized();
}

juce::Rectangle<int> SurgeHeader::titleBounds() const { return HIG::titleArea(); }

void SurgeHeader::applyTheme (const Theme& t)
{
    theme = t;
    repaint();
}

void SurgeHeader::resized()
{
    for (const auto& e : entries)
        if (e.button != nullptr)
            e.button->setBounds (HIG::slot (getWidth(), e.slot));
}

juce::Font SurgeHeader::titleFontFor (int blockHeight)
{
    return Defaults::titleFontFor (blockHeight);
}

void SurgeHeader::paint (juce::Graphics& g)
{
    drawChrome (g, getLocalBounds(), theme, titleText, subtitleText);
}

void SurgeHeader::mouseUp (const juce::MouseEvent& e)
{
    if (HIG::titleArea().contains (e.getPosition()) && onTitleClick)
        onTitleClick();
}

void SurgeHeader::drawChrome (juce::Graphics& g, juce::Rectangle<int> area,
                              const Theme& theme, const juce::String& title,
                              const juce::String& subtitle)
{
    if (area.isEmpty()) return;

    juce::ColourGradient hg (theme.panelHi.brighter (0.06f), (float) area.getX(), (float) area.getY(),
                             theme.panel.darker (0.1f), (float) area.getX(), (float) area.getBottom(),
                             false);
    g.setGradientFill (hg);
    g.fillRect (area);
    g.setColour (theme.stroke);
    g.drawHorizontalLine (area.getBottom() - 1, (float) area.getX(), (float) area.getRight());

    // Заголовок: тот же jlimit (30, 50, высота * 0.72), что в TrePan.
    {
        auto block = HIG::titleArea().toFloat();
        g.setColour (theme.text);
        g.setFont (titleFontFor ((int) block.getHeight()));
        g.drawText (title, block, juce::Justification::centredLeft, false);
    }

    if (subtitle.isNotEmpty())
    {
        auto sub = HIG::subtitleArea().toFloat();
        g.setColour (theme.textDim);
        g.setFont (theme.font ("body", 12.0f));
        g.drawText (subtitle, sub, juce::Justification::centredLeft, false);
    }
}
} // namespace surge
