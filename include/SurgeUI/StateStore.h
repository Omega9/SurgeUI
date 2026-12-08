#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_graphics/juce_graphics.h>

namespace surge
{
/** UI-only state (theme, window size, open sections) saved beside the preset
    data, with a schema version so old files migrate instead of crashing. */
class StateStore
{
public:
    static constexpr int schemaVersion = 1;

    void setThemeName (const juce::String& n) { themeName = n; }
    juce::String getThemeName() const { return themeName; }

    void setWindowSize (int w, int h) { winW = w; winH = h; }
    juce::Point<int> getWindowSize() const { return { winW, winH }; }

    void setSectionOpen (int index, bool open);
    bool isSectionOpen (int index) const;

    juce::ValueTree toValueTree() const;
    static StateStore fromValueTree (const juce::ValueTree&);

private:
    juce::String themeName = "A - Clinical";
    int winW = 1180, winH = 760;
    juce::BigInteger openSections;
};
} // namespace surge
