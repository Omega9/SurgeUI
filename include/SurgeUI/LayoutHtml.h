#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/LayoutStore.h"
#include "SurgeUI/Theme.h"

namespace surge
{
/** One element of the design page.

    `kind` picks how it is drawn and what the designer can do with it:
      - block    : plain frame, the tool for non-functional areas (padding,
                   separators, groups) and for real panels;
      - knob     : circle with its caption underneath, both movable;
      - label    : a free text line, movable, the text is editable on the page;
      - tab      : a tab strip, draws tab titles as text;
      - panel    : frame that sizes its contents, used for cards;
      - window   : the editor itself. Only one, always first.

    Every element can be moved and resized. Text is a property of the element,
    so what is typed on the page is what the plugin reads back. */
struct LayoutHtmlItem
{
    juce::String name;            // layout.json key, e.g. "scale", "knob.MIX"
    juce::String caption;         // shown text; empty = name
    juce::String kind = "block";  // block | knob | label | tab | panel
    juce::String text;            // current text for label/tab, else empty
    float fontSize = 0.0f;        // 0 = derived from kind
    juce::Rectangle<int> fallback; // size when the store has no entry
    bool resizable = true;
};

/** What the page hands back, after the designer has edited it. */
struct LayoutHtmlResult
{
    /** Rendered size of the editor in CSS pixels (the window can be resized
        on the page; this is the size the designer settled on). */
    juce::Rectangle<int> window;

    /** Every element the page knows about, in pixels from the editor origin. */
    std::vector<LayoutHtmlItem> items;
};

/** Builds the design page for a SurgeUI layout and reads it back.

    This is the standard way to design a SurgeUI interface:

      1. the editor calls build()/writeFile() with the elements it draws;
      2. the page opens in a browser: drag, resize, retype any text;
         the window itself can be resized and every coordinate follows;
      3. the page's JSON is applied with apply() — the editor reads the
         geometry and the texts from it, so what was arranged on the page is
         what the compiled plugin draws.

    The page is self-contained HTML/CSS/JS. Nothing has to be installed, and
    it never needs the plugin to be running.

    Elements are addressed by `name`; the page never invents names, so a
    partial JSON only moves the elements it mentions. */
/** Collects the design page from a live editor.

    The point of this class is that the page cannot drift from the plugin:
    every element is registered with the component that draws it, and the
    page is built from the component's real bounds at export time. A layout
    written by hand in GenPage (a separate list of names and rectangles) was
    what let "presets" and the pedal disappear from the page while the plugin
    still drew them.

    Usage in an editor:

        designer.add ("knob." + k.label.getText(), "knob", k.label.getText(), &k.knob);
        designer.add ("presets", "bar", "presets", presetBar.get());
        ...
        designer.exportPage (pagePath, layoutStore, getWidth(), getHeight());

    Components that are painted by the editor rather than by a child (the
    pedal artwork) are added with a rectangle instead of a component. */
class LayoutDesigner
{
public:
    /** Register a component. The pointer may be null; the element is then
        skipped at export instead of producing a zero-sized rectangle. */
    void add (const juce::String& name, const juce::String& kind,
              const juce::String& caption, const juce::Component* component,
              float fontSize = 0.0f);

    /** Register a painted area (no child component). */
    void add (const juce::String& name, const juce::String& kind,
              const juce::String& caption, juce::Rectangle<int> bounds,
              float fontSize = 0.0f);

    /** Register a card together with everything inside it.

        A card is not one element but a frame with controls in it, and those
        controls sit at card-local coordinates. Registering the frame alone
        left the designer editing a rectangle while the theme box and the
        switch inside it stayed wherever the code put them.

        The card goes in as kind "card" under `name`; each visible child
        becomes "card.<name>.<child>" with its bounds translated to editor
        coordinates. Children are read at export time, not at registration,
        so a card that was never shown still exports its real layout (they
        are laid out in the card's own resized()). */
    void addCard (const juce::String& name, const juce::String& caption,
                  const juce::Component& card);

    /** Register an extra text override; empty removes the entry. */
    void setText (const juce::String& name, const juce::String& text);

    /** Items in registration order, with current bounds. Elements whose
        component is gone are skipped. */
    std::vector<LayoutHtmlItem> items() const;

    /** True when at least one element is registered. */
    bool isEmpty() const noexcept { return entries.empty(); }

    /** Writes the page and the same geometry into `layoutStore`.
        Returns the path the page was written to, or an empty file on failure. */
    juce::File exportPage (const juce::String& pagePath, LayoutStore& layoutStore,
                           int windowWidth, int windowHeight,
                           const Theme& theme = Theme::defaultTheme(),
                           const juce::String& title = "Layout") const;

private:
    struct Entry
    {
        juce::String name, kind, caption, text;
        const juce::Component* component = nullptr;
        juce::Rectangle<int> bounds;   // used when `component` is null
        const juce::Component* card = nullptr;   // set for card children
        float fontSize = 0.0f;
    };

    /** Items of one registered card, in editor coordinates. */
    void collectCardItems (const Entry& cardEntry, std::vector<LayoutHtmlItem>& out) const;

    std::vector<Entry> entries;
};

class LayoutHtml
{
public:
    /** Builds the page. `window` is the initial editor size. */
    static juce::String build (const std::vector<LayoutHtmlItem>& items,
                               juce::Rectangle<int> window,
                               const Theme& theme = Theme::defaultTheme(),
                               const juce::String& title = "Layout");

    /** Writes the page to `path`. Creates parent directories. */
    static bool writeFile (const juce::String& path,
                           const std::vector<LayoutHtmlItem>& items,
                           juce::Rectangle<int> window,
                           const Theme& theme = Theme::defaultTheme(),
                           const juce::String& title = "Layout");

    /** Reads the page's own JSON. On a parse error returns false and leaves
        `result` untouched. Geometry is snapped to the 8 px grid; the window is
        clamped to a sane minimum so the page cannot shrink the editor to
        nothing. */
    static bool parse (const juce::String& json, LayoutHtmlResult& result);

    /** Convenience: parse and write geometry into a LayoutStore, using the
        window size from the JSON. Returns the number of entries applied. */
    static int apply (const juce::String& json, LayoutStore& store);

    /** Names mentioned by the JSON, for a log line. */
    static juce::StringArray namesIn (const juce::String& json);

    /** Where a fresh page goes: the user folder of the product
        (<userApplicationDataDirectory>/Omega9/<appName>/) when `appName` is
        given, otherwise the folder of the running program when writable,
        then the working directory. */
    static juce::File findOrCreatePath (const juce::String& fileName = "layout-mockup.html",
                                        const juce::String& appName = {});

    /** Builds the page for a live editor: geometry comes from the components
        the editor actually owns, so the page can never drift from what is
        drawn. `items` is supplied by the caller (see LayoutHtml::collect in
        LayoutDesigner); this overload only writes the files.

        `layoutStore` receives the same geometry and texts, so pressing Apply
        on the page and reopening the plugin draws what was arranged. */
    static bool writeDesign (const juce::String& pagePath,
                             const std::vector<LayoutHtmlItem>& items,
                             juce::Rectangle<int> window,
                             const Theme& theme,
                             const juce::String& title,
                             LayoutStore& layoutStore);

    /** Text of a named element in a result, or an empty string. */
    static juce::String textOf (const LayoutHtmlResult& r, const juce::String& name);
};
} // namespace surge
