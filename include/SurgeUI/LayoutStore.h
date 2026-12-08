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
    juce::String name;
    juce::Rectangle<float> cells;   // x, y, w, h in grid cells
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

    void set (const juce::String& name, juce::Rectangle<int> pixels);
    juce::Rectangle<int> get (const juce::String& name, juce::Rectangle<int> fallback) const;
    bool has (const juce::String& name) const;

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
};
} // namespace surge
