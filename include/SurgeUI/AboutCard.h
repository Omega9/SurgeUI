#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/CardOverlay.h"

namespace surge
{
/** The About plate every SurgeUI plugin gets for free.

    A plugin supplies its identity once and then forgets about it: the card
    lays out the name, the version, the framework and the author itself. The
    version and framework are read from the build (JucePlugin_VersionString,
    JUCE_MAJOR_VERSION), so they cannot drift from CMake the way hand-written
    strings do — that was one of three different About texts across plugins.

    Extension is built in, not bolted on:
      - addLine()      extra rows of text under the description;
      - addLink()      a clickable link row;
      - addAction()    a button row;
      - addCustom()    an arbitrary component, laid out by a callback.
    A plugin that needs none of these writes no code at all. */
class AboutCard final : public CardOverlay
{
public:
    /** Identity of the plugin. Filled by the library from sensible defaults,
        so a caller can set just the display name. */
    struct Info
    {
        juce::String name;
        juce::String tagline;      // one line under the name
        juce::String description;  // optional paragraph, may contain newlines
        juce::String author;
        /** Plugin version. Empty means JucePlugin_VersionString is used, but
            that macro is visible only to the plugin's own code, not to a static
            library, so the plugin passes the value explicitly (from the same
            CMake macro). */
        juce::String version;
        juce::String website;
        juce::String websiteLabel;

        /** The plugin's own mark. Empty falls back to the theme logo and then
            to the procedural sign, exactly as the header does — the header
            and the About plate must never show two different marks. */
        juce::Image logo;

        /** The plugin's own mark as a file: PNG/WebP with alpha, or SVG. It
            takes priority over `logo`, so a plugin can ship the vector original. */
        juce::File logoFile;

        /** Optional brand block: draws the mark and the name in one go.
            A plugin whose header is one custom routine hands the same routine
            here, so the card cannot approximate the header — it repeats it
            exactly, at the same size and with the same lettering. */
        std::function<void (juce::Graphics&, juce::Rectangle<float>)> brand;

        /** Defaults read from the build, so a plugin that sets only `name`
            still shows a correct version and framework. */
        Info();
    };

    explicit AboutCard (Info info = Info());
    ~AboutCard() override;

    /** Replace the identity; the card re-lays itself out. */
    void setInfo (Info newInfo);

    /** \name Extension points
        Rows are drawn in the order they were added, under the description. */
    //@{
    void addLine (juce::String text);
    void addLink (juce::String label, juce::String url);
    void addAction (juce::String buttonText, std::function<void()> onClick);
    void addCustom (std::unique_ptr<juce::Component> component,
                    int height,
                    std::function<void (juce::Component&, juce::Rectangle<int>)> place = {});
    //@}

    /** Height needed to show everything. Used when the card sizes itself. */
    int preferredHeight() const;

protected:
    void applyTheme (const Theme&) override;
    void layoutContent (juce::Rectangle<int> area) override;
    bool handleClick (const juce::Point<int>&) override;
    void paintContent (juce::Graphics&) override;

private:
    struct Row
    {
        enum class Kind { line, link, action, custom };
        Kind kind = Kind::line;
        juce::String text, url;
        int height = 0;
        std::function<void()> onClick;
        juce::Component* component = nullptr;            // owns nothing: see ownedCustom
        std::function<void (juce::Component&, juce::Rectangle<int>)> place;
        juce::Rectangle<int> bounds;
    };

    /** The same picture as the header's: one mark per plugin. */
    void setLogoImage (const juce::Image& img);

    void rebuildRows();
    juce::String versionLine() const;
    juce::String frameworkLine() const;

    Info info;
    juce::Label title, body;
    juce::Rectangle<int> logoArea;
    juce::Rectangle<float> brandArea;
    juce::Image logoImage;
    juce::StringArray extraLines;
    std::vector<Row> rows;
    std::vector<std::unique_ptr<juce::Component>> ownedCustom;
    std::vector<std::unique_ptr<juce::Button>> ownedButtons;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AboutCard)
};
} // namespace surge
