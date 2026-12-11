#pragma once

#include <SurgeUI/HIG.h>
#include <SurgeUI/Theme.h>

#include <vector>

namespace surge
{
/** The header strip every SurgeUI plugin shares.

    A plugin supplies a title, a subtitle and a list of actions; geometry and
    painting come from HIG, so two different plugins are recognisably the same
    family. The component owns no buttons: it places the components the plugin
    registers, keeping their callbacks with the plugin.

    Painting is also available statically (`drawChrome`) for hosts that keep
    their own component tree — the demo does, because its header takes part in
    the layout editor. Either way the pixels come from one place. */
class SurgeHeader : public juce::Component, public ThemeAware
{
public:
    SurgeHeader();
    ~SurgeHeader() override;

    void setTitle (const juce::String& text);
    void setSubtitle (const juce::String& text);

    /** A mark drawn just left of the title, the way TrePan shows its drill:
        one cap height wide, a small gap, and the title shifts right to make
        room. An empty image leaves the title where it was. */
    void setLogoImage (const juce::Image& image);

    /** The mark as a file: SVG stays vector, PNG/WebP keep their alpha.
        One file for the header and About — no second image is needed. */
    void setLogoFile (const juce::File& file);
    const juce::String& getTitle() const noexcept { return titleText; }
    const juce::String& getSubtitle() const noexcept { return subtitleText; }

    /** Registers a button for the next free slot, counted from the right.
        The header does not take ownership and does not delete the button. */
    void addAction (HIG::Action action, juce::Component& button);

    /** Registers a button in an explicit slot; use it for a gap in the run
        (the A/B pair and the undo/redo pair sit in their own groups). */
    void addAction (HIG::Action action, juce::Component& button, int slotIndex);

    /** Bounds of the title block, in this component's coordinates. */
    juce::Rectangle<int> titleBounds() const;

    /** Right edge of what the title block actually draws (logo plus the
        word), in this component's coordinates. An editor that places a strip
        next to the name uses this instead of guessing a width: the guess is
        what let the preset bar draw over the title. */
    int titleRight() const;

    void applyTheme (const Theme&) override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

    /** Called when the title itself is clicked (About in every plugin). */
    std::function<void()> onTitleClick;

    /** Strip, rule, title and subtitle. `area` is the header rect; the method
        draws only inside it and never touches the rest of the window. */
    static void drawChrome (juce::Graphics&, juce::Rectangle<int> area,
                            const Theme&, const juce::String& title,
                            const juce::String& subtitle,
                            const juce::Image& logo = {},
                            const juce::File& logoFile = {});

    /** Font of the title for a given strip height — the same rule TrePan
        uses, so the title keeps its weight when the window is short. */
    static juce::Font titleFontFor (int blockHeight);

private:
    struct Entry
    {
        HIG::Action action;
        juce::Component* button = nullptr;
        int slot = 0;
    };

    std::vector<Entry> entries;
    juce::String titleText, subtitleText;
    juce::Image logoImage;
    juce::File logoFile;

    /** Mark geometry, one formula for painting and for titleRight(): a mark
        drawn one way and measured another is what put the preset strip on
        top of the name. */
    static juce::Rectangle<float> logoArea (juce::Rectangle<float> block);
    /** Space between the mark and the word. Measured ink, not boxes: at 6 px
        the ring's edge and the apex of a serif capital still read as a hole,
        so the mark sits almost against the name. */
    static constexpr float logoGap = 3.0f;
    Theme theme;
    int nextSlot = 0;
};
} // namespace surge
