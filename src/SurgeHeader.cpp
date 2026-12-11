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

juce::Rectangle<float> SurgeHeader::logoArea (juce::Rectangle<float> block)
{
    // As in AboutCard: the mark is no taller than the line, on the left, centred vertically.
    const float side = juce::jlimit (28.0f, 48.0f, block.getHeight() * 0.52f);
    return { block.getX() + 2.0f, block.getCentreY() - side * 0.5f, side, side };
}

void SurgeHeader::setTitle (const juce::String& text)    { titleText = text; repaint(); }
void SurgeHeader::setSubtitle (const juce::String& text) { subtitleText = text; repaint(); }

void SurgeHeader::setLogoFile (const juce::File& file)
{
    logoFile = file;
    repaint();
}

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

    // The logo is always there: the theme's picture or the procedural mark. One
    // geometry for painting and for titleRight(), otherwise the settings row
    // runs over it again.
    const auto glyph = logoArea (block);
    x = glyph.getRight() + logoGap;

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
    drawChrome (g, getLocalBounds(), theme, titleText, subtitleText, logoImage, logoFile);
}

void SurgeHeader::mouseUp (const juce::MouseEvent& e)
{
    if (HIG::titleArea().contains (e.getPosition()) && onTitleClick)
        onTitleClick();
}

void SurgeHeader::drawChrome (juce::Graphics& g, juce::Rectangle<int> area,
                              const Theme& theme, const juce::String& title,
                              const juce::String& subtitle, const juce::Image& logo,
                              const juce::File& drawLogoFile)
{
    if (area.isEmpty()) return;

    juce::ColourGradient hg (theme.panelHi.brighter (0.06f), (float) area.getX(), (float) area.getY(),
                             theme.panel.darker (0.1f), (float) area.getX(), (float) area.getBottom(),
                             false);
    g.setGradientFill (hg);
    g.fillRect (area);
    g.setColour (theme.stroke);
    g.drawHorizontalLine (area.getBottom() - 1, (float) area.getX(), (float) area.getRight());

    // The title: the same jlimit (30, 50, height * 0.72) as in TrePan.
    {
        auto block = HIG::titleArea().toFloat();
        g.setColour (theme.text);
        g.setFont (titleFontFor ((int) block.getHeight()));

        // The logo beside the name is a rule (ideas/0016): a square about half
        // the title block tall, left of the text, with a constant gap. When the
        // theme gives no picture, a procedural mark is drawn, so the demo and a
        // plugin without artwork look the same.
        const auto glyph = logoArea (block);

        // One function for the header and About (like paintLogoBlock in TrePan):
        // the plugin's picture → the theme's picture → the procedural mark.
        if (drawLogoFile.existsAsFile())
            Logo::drawFile (g, glyph, drawLogoFile);
        else
            Logo::draw (g, glyph, theme, logo);

        // A name longer than the title block was clipped mid-letter: the
        // block is a fixed width, the word is not. Fit the word to the room
        // the mark leaves instead of cutting it, and never go below the HIG
        // minimum so a long name does not turn into a caption.
        auto titleFont = titleFontFor ((int) block.getHeight());
        const auto textArea = block.withTrimmedLeft (glyph.getRight() - block.getX() + logoGap);
        // Two pixels short of the block: a word that ends exactly on the
        // border still reads as cut, so the fit always leaves an optical gap.
        const auto room = juce::jmax (1.0f, textArea.getWidth() - 2.0f);
        const auto ink  = (float) juce::GlyphArrangement::getStringWidthInt (titleFont, title);

        if (ink > room && ink > 0.0f && room > 0.0f)
            titleFont = titleFont.withHeight (juce::jmax (HIG::titleMin,
                                                          titleFont.getHeight() * room / ink));

        g.setColour (theme.text);
        g.setFont (titleFont);
        g.drawText (title, textArea, juce::Justification::centredLeft, false);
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
