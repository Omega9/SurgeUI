#include "SurgeUI/AboutCard.h"
#include "SurgeUI/HIG.h"
#include "SurgeUI/Defaults.h"
#include "SurgeUI/Logo.h"
#include <cstdio>

namespace surge
{
// --------------------------------------------------------------------- Info
AboutCard::Info::Info()
{
    // Version and framework are not stored here: they are read from the build
    // at layout time (see versionLine/frameworkLine), so a plugin cannot ship
    // a stale number. Only the identity a person must type lives in Info.
}

// ------------------------------------------------------------------ helpers
// The name in About is THE SAME as in the header: the same call and the same
// block height, so the size matches by itself. There used to be a size of its
// own here (44) and the card looked smaller than the window title.
static juce::Font aboutTitleFont (const Theme& t)
{
    return Defaults::titleFontFor (HIG::titleHeight, t);
}

static juce::Font aboutBodyFont (const Theme& t)
{
    return t.font ("body", 13.5f);
}

juce::String AboutCard::versionLine() const
{
    // JucePlugin_VersionString is defined only in the plugin's own compile
    // units, so a static library never sees it. The plugin passes its version
    // in Info; the macro stays as a fallback for code compiled inside a plugin.
    if (info.version.isNotEmpty())
        return juce::String ("Version: ") + info.version;

   #ifdef JucePlugin_VersionString
    return juce::String ("Version: ") + JucePlugin_VersionString;
   #else
    return "Version: development build";
   #endif
}

juce::String AboutCard::frameworkLine() const
{
    return "Framework: JUCE "
         + juce::String (JUCE_MAJOR_VERSION) + "."
         + juce::String (JUCE_MINOR_VERSION) + "."
         + juce::String (JUCE_BUILDNUMBER) + " (C++17)";
}

// -------------------------------------------------------------- construction
AboutCard::AboutCard (Info in)
    : CardOverlay ("About"), info (std::move (in))
{
    // Text labels must not swallow clicks, or closing the card would need a
    // second press — the bug that made HelpCard stay open was the same class.
    title.setInterceptsMouseClicks (false, false);
    body.setInterceptsMouseClicks (false, false);
    body.setJustificationType (juce::Justification::topLeft);

    addAndMakeVisible (title);
    addAndMakeVisible (body);

    logoImage = info.logo;
    applyTheme (ThemeManager::get().getTheme());
    rebuildRows();
}

AboutCard::~AboutCard() = default;

void AboutCard::setInfo (Info newInfo)
{
    info = std::move (newInfo);
    logoImage = info.logo;
    rebuildRows();
    resized();
    repaint();
}

void AboutCard::addLine (juce::String text)
{
    extraLines.add (text);
    rebuildRows();
}

void AboutCard::addLink (juce::String label, juce::String url)
{
    Row r;
    r.kind = Row::Kind::link;
    r.text = label;
    r.url = url;
    r.height = 20;
    rows.push_back (std::move (r));
    resized();
}

void AboutCard::addAction (juce::String buttonText, std::function<void()> onClick)
{
    auto b = std::make_unique<juce::TextButton> (buttonText);
    b->onClick = std::move (onClick);
    addAndMakeVisible (*b);

    Row r;
    r.kind = Row::Kind::action;
    r.component = b.get();
    r.height = 28;
    rows.push_back (std::move (r));

    ownedButtons.push_back (std::move (b));
    resized();
}

void AboutCard::addCustom (std::unique_ptr<juce::Component> component, int height,
                           std::function<void (juce::Component&, juce::Rectangle<int>)> place)
{
    if (component == nullptr) return;

    component->setInterceptsMouseClicks (false, true);
    addAndMakeVisible (*component);

    Row r;
    r.kind = Row::Kind::custom;
    r.component = component.get();
    r.place = std::move (place);
    r.height = juce::jmax (1, height);
    rows.push_back (std::move (r));

    ownedCustom.push_back (std::move (component));
    resized();
}

// ------------------------------------------------------------------- layout
void AboutCard::setLogoImage (const juce::Image& img)
{
    logoImage = img;
    repaint();
}

void AboutCard::rebuildRows()
{
    title.setText (info.name.isNotEmpty() ? info.name : "About", juce::dontSendNotification);
    // The name uses THE SAME font and size as the header: it is the same plugin
    // title, and a second size is not needed.
    title.setFont (aboutTitleFont (theme));
    title.setColour (juce::Label::textColourId, theme.text);

    juce::StringArray lines;
    if (info.tagline.isNotEmpty())    lines.add (info.tagline);
    if (info.description.isNotEmpty()) { lines.add (""); lines.add (info.description); }
    lines.add ("");
    lines.add (versionLine());
    lines.add (frameworkLine());
    if (info.author.isNotEmpty()) lines.add ("Author: " + info.author);
    for (const auto& extra : extraLines) { lines.add (""); lines.add (extra); }

    body.setText (lines.joinIntoString ("\n"), juce::dontSendNotification);
    body.setFont (aboutBodyFont (theme));
    body.setColour (juce::Label::textColourId, theme.textDim);
    body.setJustificationType (juce::Justification::topLeft);

    resized();
}

void AboutCard::applyTheme (const Theme& t)
{
    CardOverlay::applyTheme (t);
    title.setColour (juce::Label::textColourId, t.text);
    body.setColour (juce::Label::textColourId, t.textDim);
    title.setFont (aboutTitleFont (t));
    body.setFont (aboutBodyFont (t));
    repaint();
}

int AboutCard::preferredHeight() const
{
    const int textH = title.getFont().getHeight() + 12 + body.getFont().getHeight() * 10;
    int extra = 0;
    for (const auto& r : rows) extra += r.height + 6;
    return Defaults::cardPaddingY * 2 + juce::jlimit (140, 520, textH + extra);
}

void AboutCard::layoutContent (juce::Rectangle<int> area)
{
    // Logo and name on one line (ideas/0017): the mark on the left, the big
    // name on the right. The row height is set by the logo, not by the font.
    if (info.brand)
    {
        // The header's own block, at the header's height: one routine, one
        // result. The label underneath would only be a second approximation.
        const int headH = juce::jmax (76, (int) title.getFont().getHeight() + 18);
        brandArea = area.removeFromTop (headH).toFloat();
        logoArea = {};
        title.setVisible (false);
        area.removeFromTop (10);
    }
    else
    {
        const int headH = juce::jmax (84, (int) title.getFont().getHeight() + 18);
        auto head = area.removeFromTop (headH);

        // The mark is the same size as in the header, not the height of the
        // row: a 84 px plate next to a 46 px one in the title bar read as a
        // different logo. One formula, taken from SurgeHeader.
        const int side = juce::jlimit (28, 48,
                                       juce::roundToInt (HIG::titleHeight * 0.52f));
        logoArea = head.removeFromLeft (side).withSizeKeepingCentre (side, side);
        head.removeFromLeft (6);
        title.setVisible (true);
        title.setBounds (head);
        area.removeFromTop (10);
    }

    // Text grows with, but never eats, the room the added rows need.
    int wanted = 0;
    for (const auto& r : rows) wanted += r.height + 6;

    if (area.getHeight() > wanted + 40)
        body.setBounds (area.removeFromTop (area.getHeight() - wanted));
    else
        body.setBounds (area.removeFromTop (area.getHeight() / 2));

    area.removeFromTop (8);

    for (auto& r : rows)
    {
        auto line = area.removeFromTop (r.height);
        r.bounds = line;

        if (r.component != nullptr)
        {
            if (r.place) r.place (*r.component, line);
            else         r.component->setBounds (line);
        }

        area.removeFromTop (6);
    }
}

bool AboutCard::handleClick (const juce::Point<int>& p)
{
    for (const auto& r : rows)
    {
        if (r.kind != Row::Kind::link || ! r.bounds.contains (p)) continue;
        if (r.url.isNotEmpty())
            juce::URL (r.url).launchInDefaultBrowser();
        return true;    // a link press does not close the card
    }
    return false;
}

void AboutCard::paintContent (juce::Graphics& g)
{
    // A foreign graphics state must not reach the mark: if a previous paint
    // left setOpacity behind, the logo came out pale.
    juce::Graphics::ScopedSaveState save (g);

    // The same mark as the header's: either its own block or the theme's sign.
    if (info.brand)
    {
        if (! brandArea.isEmpty())
            info.brand (g, brandArea);
    }
    else if (! logoArea.isEmpty())
    {
        if (info.logoFile.existsAsFile())
            Logo::drawFile (g, logoArea.toFloat(), info.logoFile);
        else
            Logo::draw (g, logoArea.toFloat(), theme, logoImage);
    }

    // Links are drawn here: a Label would take the click that the card needs
    // to decide between "open link" and "close card".
    for (const auto& r : rows)
    {
        if (r.kind != Row::Kind::link) continue;
        g.setColour (theme.trem);
        g.setFont (Defaults::cardLinkFont (theme));
        g.drawText (r.text, r.bounds, juce::Justification::centredLeft, true);
    }
}
} // namespace surge
