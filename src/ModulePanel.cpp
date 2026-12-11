#include <SurgeUI/ModulePanel.h>

namespace surge
{
ModulePanel::ModulePanel (const juce::String& t, juce::Colour c)
    : title (t), accent (c)
{
    ThemeManager::get().add (this);

    toggle.setTooltip ("Enable this module");
    toggle.setButtonText ("");
    toggle.onClick = [this]
    {
        enabled = toggle.getToggleState();
        if (onEnabledChanged) onEnabledChanged (enabled);
        repaint();
    };
    addAndMakeVisible (toggle);

    applyTheme (ThemeManager::get().getTheme());
    toggle.setToggleState (true, juce::dontSendNotification);
}

ModulePanel::~ModulePanel() { ThemeManager::get().remove (this); }

void ModulePanel::applyTheme (const Theme& t)
{
    theme = t;

    // Sample lists inside the panel set their background once at construction
    // and stayed dark after a theme change (white text on black).
    for (auto* child : getChildren())
        if (auto* lb = dynamic_cast<juce::ListBox*> (child))
        {
            lb->setColour (juce::ListBox::backgroundColourId, t.glass);
            lb->setColour (juce::ListBox::outlineColourId, t.stroke);
            lb->setColour (juce::ListBox::textColourId, t.text);
        }

    repaint();
}

void ModulePanel::setEnabled (bool on)
{
    enabled = on;
    toggle.setToggleState (on, juce::dontSendNotification);
    repaint();
}

juce::Rectangle<int> ModulePanel::getContentArea() const
{
    return getLocalBounds().reduced (14, 10).withTrimmedTop (28);
}

void ModulePanel::resized()
{
    auto top = getLocalBounds().reduced (14, 10).withHeight (22);
    toggle.setBounds (top.removeFromRight (44));
}

void ModulePanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    juce::ColourGradient gr (theme.panel.brighter (0.05f), r.getX(), r.getY(),
                             theme.panel.darker (0.12f), r.getX(), r.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r, 9.0f);

    theme.drawGrain (g, r, 9.0f);
    g.setColour (theme.stroke.withAlpha (0.9f));
    g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.0f);
    g.setColour (theme.metalHi.withAlpha (0.06f));
    g.drawRoundedRectangle (r.reduced (1.5f), 8.0f, 1.0f);

    // Accent strip along the top — the enable indicator (TrePan behaviour).
    auto strip = r.removeFromTop (4.0f);
    g.setColour (enabled ? accent
                         : accent.withSaturation (0.10f).withBrightness (0.26f));
    g.fillRoundedRectangle (strip, 2.0f);
    if (! enabled)
    {
        g.setColour (theme.panel.withAlpha (0.55f));
        g.fillRoundedRectangle (strip, 2.0f);
    }

    g.setColour (enabled ? accent.brighter (0.15f) : theme.textDim);
    g.setFont (theme.font ("body", 13.0f, true));
    g.drawText (title, getLocalBounds().reduced (14, 10).withHeight (22)
                              .withTrimmedRight (52),
                juce::Justification::centredLeft, false);
}
} // namespace surge
