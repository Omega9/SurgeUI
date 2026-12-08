#include <SurgeUI/StateStore.h>

namespace surge
{
void StateStore::setSectionOpen (int index, bool open)
{
    if (open) openSections.setBit (index); else openSections.clearBit (index);
}

bool StateStore::isSectionOpen (int index) const { return openSections[index]; }

juce::ValueTree StateStore::toValueTree() const
{
    juce::ValueTree v ("SurgeUIState");
    v.setProperty ("schema", schemaVersion, nullptr);
    v.setProperty ("theme", themeName, nullptr);
    v.setProperty ("winW", winW, nullptr);
    v.setProperty ("winH", winH, nullptr);
    v.setProperty ("sections", openSections.toMemoryBlock().toBase64Encoding(), nullptr);
    return v;
}

StateStore StateStore::fromValueTree (const juce::ValueTree& v)
{
    StateStore s;
    if (! v.isValid()) return s;
    const int schema = (int) v.getProperty ("schema", 0);
    // forward-compatible: unknown fields ignored, older schema read with defaults
    s.themeName = v.getProperty ("theme", s.themeName).toString();
    s.winW = (int) v.getProperty ("winW", s.winW);
    s.winH = (int) v.getProperty ("winH", s.winH);
    juce::MemoryBlock mb;
    if (mb.fromBase64Encoding (v.getProperty ("sections").toString()))
        s.openSections.loadFromMemoryBlock (mb);
    juce::ignoreUnused (schema);
    return s;
}
} // namespace surge
