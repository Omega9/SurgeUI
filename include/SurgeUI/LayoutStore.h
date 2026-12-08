#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SurgeUI/Grid.h"

namespace surge
{
/** One named rectangle in cells. The editor owns the components; the store
    owns only where they sit, so the same file works for the demo, for a
    plugin and for a layout test. */
struct LayoutItem
{
    /** Which edge the cell coordinates are measured from.

        A header button row is authored against the right edge, so a wider
        window moves the whole row and keeps its rhythm. Footer blocks
        (bottom bar, keyboard) belong to the bottom edge and must not drift
        to the middle when the window grows. Everything else (title, stage,
        panels) grows from the left/top, which is what absolute cell
        coordinates already did.

        Old files have no "anchor" key and load as topLeft, so nothing has to
        be migrated. Both axes are independent: a block may be anchored to
        the right edge horizontally and to the bottom edge vertically. */
    enum class Anchor { topLeft, topRight, bottomLeft, bottomRight };

    juce::String name;
    juce::Rectangle<float> cells;   // x, y, w, h in grid cells, measured from `anchor`
    Anchor anchor = Anchor::topLeft;

    /** True when x is a distance from the right edge. */
    static bool isRight (Anchor a) noexcept
    {
        return a == Anchor::topRight || a == Anchor::bottomRight;
    }

    /** True when y is a distance from the bottom edge. */
    static bool isBottom (Anchor a) noexcept
    {
        return a == Anchor::bottomLeft || a == Anchor::bottomRight;
    }

    static const char* anchorName (Anchor a) noexcept
    {
        switch (a)
        {
            case Anchor::topRight:    return "top-right";
            case Anchor::bottomLeft:  return "bottom-left";
            case Anchor::bottomRight: return "bottom-right";
            default:                  return "top-left";
        }
    }

    static Anchor anchorFromName (const juce::String& s) noexcept
    {
        if (s == "top-right")    return Anchor::topRight;
        if (s == "bottom-left")  return Anchor::bottomLeft;
        if (s == "bottom-right") return Anchor::bottomRight;
        return Anchor::topLeft;
    }
};

/** Reads and writes layout.json.

    The file is the source of truth for resized() when it exists; without it
    every caller falls back to the compiled defaults (LayoutDefaults).
    Coordinates are in cells (Grid::cell px each) so a window at any DPI keeps
    the same rhythm. */
class LayoutStore
{
public:
    explicit LayoutStore (juce::String fileName = "layout.json");

    bool load();
    bool save() const;

    /** True once a file was read successfully. */
    bool isLoaded() const noexcept { return loaded; }

    /** `containerWidth`/`containerHeight` are the size the edges were
        authored against. Used only for entries anchored to the right or the
        bottom: those store a distance from that edge and re-resolve it for
        whatever size the window has now. */
    void set (const juce::String& name, juce::Rectangle<int> pixels,
              LayoutItem::Anchor anchor = LayoutItem::Anchor::topLeft,
              int containerWidth = 0, int containerHeight = 0);

    /** Resolves stored cells to pixels. `windowWidth`/`windowHeight` are the
        current size; for right/bottom anchored entries the margin is
        recomputed from it, so the block keeps its distance to the edge. */
    juce::Rectangle<int> get (const juce::String& name, juce::Rectangle<int> fallback,
                              int windowWidth = 0, int windowHeight = 0) const;
    bool has (const juce::String& name) const;

    /** Width the file was authored against, used when a caller cannot supply
        the live window width (compiled defaults use the same base). */
    int getReferenceWidth() const noexcept { return referenceWidth; }
    int getReferenceHeight() const noexcept { return referenceHeight; }
    void setReferenceWidth (int w) noexcept { referenceWidth = juce::jmax (0, w); }
    void setReferenceHeight (int h) noexcept { referenceHeight = juce::jmax (0, h); }

    LayoutItem::Anchor anchorOf (const juce::String& name) const;

    const std::vector<LayoutItem>& items() const noexcept { return entries; }

    /** All entries on the raster? Used before export and in tests. */
    bool allOnGrid() const;
    juce::StringArray offGridItems() const;

    juce::File getFile() const { return file; }
    void setFile (juce::File f) { file = std::move (f); }

    /** Where layout.json lives for a running program.

        Order: the folder of the executable (standalone next to SurgeUIDemo),
        then the current working directory, then the plugin bundle folder
        (VST3: .../Contents/x86_64-linux). The first existing file wins and is
        kept in `file` so Export writes back to the same place. */
    static juce::File findExisting (const juce::String& fileName = "layout.json");

    /** Same search, but always returns a writable path when no file exists:
        the executable folder if it is writable, otherwise the working
        directory. */
    static juce::File findOrCreatePath (const juce::String& fileName = "layout.json");

private:
    juce::File file;
    std::vector<LayoutItem> entries;
    bool loaded = false;
    int referenceWidth = 0;
    int referenceHeight = 0;
};
} // namespace surge
