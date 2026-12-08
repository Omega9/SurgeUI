#include "SurgeUI/Defaults.h"

namespace surge
{
juce::Font Defaults::titleFontFor (int blockHeight)
{
    const auto size = juce::jlimit (titleMin, titleMax,
                                    (float) blockHeight * titleRatio);
    return juce::Font (juce::FontOptions (titleFont, size, juce::Font::bold));
}

juce::Font Defaults::cardTitleFont()
{
    return juce::Font (juce::FontOptions ("DejaVu Serif", 20.0f, juce::Font::bold));
}

juce::Font Defaults::cardBodyFont()
{
    return juce::Font (juce::FontOptions().withName ("DejaVu Sans").withHeight (12.0f));
}

juce::Font Defaults::cardLinkFont()
{
    return juce::Font (juce::FontOptions().withName ("DejaVu Sans").withHeight (13.0f));
}

juce::Rectangle<int> Defaults::titleArea()
{
    return { titleX, titleY, titleWidth, titleHeight };
}

juce::Rectangle<int> Defaults::headerSlot (int windowWidth, int indexFromRight)
{
    const int right = windowWidth - headerPadding - buttonSize;
    const int x = right - indexFromRight * (buttonSize + buttonGap);
    return { x, buttonInsetY, buttonSize, buttonSize };
}
} // namespace surge
