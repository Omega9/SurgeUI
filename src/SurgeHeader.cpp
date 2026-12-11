#include <SurgeUI/Defaults.h>
#include <SurgeUI/HIG.h>
#include <SurgeUI/SurgeHeader.h>
#include <SurgeUI/Logo.h>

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

void SurgeHeader::setLogoImage (const juce::Image& image)
{
    logoImage = image;
    repaint();
}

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

int SurgeHeader::titleRight() const
{
    auto block = HIG::titleArea().toFloat();
    float x = block.getX() + 2.0f;

    // Логотип есть всегда: картинка темы или процедурный знак.
    const float glyphH = juce::jlimit (28.0f, 48.0f, block.getHeight() * 0.52f);
    const float aspect = logoImage.isValid()
        ? (float) logoImage.getWidth() / (float) juce::jmax (1, logoImage.getHeight())
        : 1.0f;
    x += glyphH * juce::jmax (1.0f, aspect) + glyphH * 0.22f;

    const auto font = titleFontFor ((int) block.getHeight());
    const float textW = (float) juce::GlyphArrangement::getStringWidthInt (font, titleText);
    return juce::roundToInt (x + textW) + 2;
}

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
    drawChrome (g, getLocalBounds(), theme, titleText, subtitleText, logoImage);
}

void SurgeHeader::mouseUp (const juce::MouseEvent& e)
{
    if (HIG::titleArea().contains (e.getPosition()) && onTitleClick)
        onTitleClick();
}

void SurgeHeader::drawChrome (juce::Graphics& g, juce::Rectangle<int> area,
                              const Theme& theme, const juce::String& title,
                              const juce::String& subtitle, const juce::Image& logo)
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

        // Логотип у названия — регламент (ideas/0016): квадрат высотой
        // около половины title-блока, слева от текста, с постоянным
        // зазором. Если тема не дала картинку, рисуется процедурный знак,
        // поэтому демо и плагин без графики выглядят одинаково.
        const float glyphH = juce::jlimit (28.0f, 48.0f, block.getHeight() * 0.52f);
        const float gap    = glyphH * 0.22f;

        juce::Rectangle<float> glyph (block.getX() + 2.0f,
                                      block.getCentreY() - glyphH * 0.5f,
                                      glyphH, glyphH);

        // Одна функция на шапку и About (как paintLogoBlock в TrePan):
        // картинка плагина → картинка темы → процедурный знак.
        Logo::draw (g, glyph, theme, logo);

        g.setColour (theme.text);
        g.setFont (titleFontFor ((int) block.getHeight()));
        g.drawText (title,
                    block.withTrimmedLeft (glyphH + gap),
                    juce::Justification::centredLeft, false);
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
