#include "SurgeUI/Defaults.h"

namespace surge
{
juce::Font Defaults::titleFontFor (int blockHeight, const Theme& th)
{
    const auto size = juce::jlimit (titleMin, titleMax,
                                    (float) blockHeight * titleRatio);
    return th.font ("title", size, true);
}

juce::Font Defaults::titleFontFor (int blockHeight)
{
    return titleFontFor (blockHeight, ThemeManager::get().getTheme());
}

juce::Font Defaults::cardTitleFont (const Theme& th) { return th.font ("title", 20.0f, true); }
juce::Font Defaults::cardBodyFont  (const Theme& th) { return th.font ("body",  12.0f); }
juce::Font Defaults::cardLinkFont  (const Theme& th) { return th.font ("body",  13.0f); }

juce::Font Defaults::cardTitleFont() { return cardTitleFont (ThemeManager::get().getTheme()); }
juce::Font Defaults::cardBodyFont()  { return cardBodyFont  (ThemeManager::get().getTheme()); }
juce::Font Defaults::cardLinkFont()  { return cardLinkFont  (ThemeManager::get().getTheme()); }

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
