#include <SurgeUI/Presets.h>

namespace surge
{
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state, juce::String id)
    : apvts (state), pluginId (std::move (id))
{
    rescan();
}

juce::File PresetManager::getUserDirectory() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("SurgeUI")
                   .getChildFile (pluginId)
                   .getChildFile ("presets");
    dir.createDirectory();
    return dir;
}

void PresetManager::setFactoryPresets (std::vector<PresetTemplate> list)
{
    factoryTemplates = std::move (list);
    rescan();
}

/** Applies a short list of denormalised values onto a copy of the default
    state. Anything not mentioned keeps its default, so a preset stays valid
    when the plugin grows a new parameter. */
juce::ValueTree PresetManager::buildFromTemplate (const PresetTemplate& t) const
{
    auto tree = apvts.copyState();

    // The value of a parameter lives in its own PARAM child, not on the root
    // of the tree. Writing <id, value> onto the root produced a preset that
    // looked right in the file and carried no values at all.
    for (const auto& [id, value] : t.values)
    {
        for (int i = 0; i < tree.getNumChildren(); ++i)
        {
            auto child = tree.getChild (i);
            if (child.hasType ("PARAM") && child.getProperty ("id").toString() == id)
            {
                child.setProperty ("value", (double) value, nullptr);
                break;
            }
        }
    }

    return tree.createCopy();
}

void PresetManager::rescan()
{
    presets.clearQuick();

    for (const auto& t : factoryTemplates)
    {
        Preset p;
        p.name = t.name;
        p.state = buildFromTemplate (t);
        p.factory = true;
        presets.add (p);
    }

    const auto dir = getUserDirectory();
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.SurgeUIpreset"))
    {
        const auto xml = juce::XmlDocument::parse (f);
        if (xml == nullptr) continue;

        Preset p;
        p.name = f.getFileNameWithoutExtension();
        p.state = juce::ValueTree::fromXml (*xml);
        p.factory = false;
        if (p.state.isValid())
            presets.add (p);
    }

    if (current >= presets.size()) current = presets.isEmpty() ? -1 : 0;
    if (onChange) onChange (current);
}

juce::String PresetManager::getName (int index) const
{
    return juce::isPositiveAndBelow (index, presets.size()) ? presets[index].name : juce::String();
}

bool PresetManager::isFactory (int index) const
{
    return juce::isPositiveAndBelow (index, presets.size()) && presets[index].factory;
}

bool PresetManager::load (int index)
{
    if (! juce::isPositiveAndBelow (index, presets.size())) return false;

    const auto& p = presets[index];
    if (! p.state.isValid()) return false;

    // replaceState() only swaps the tree. The parameter adapters keep the
    // atomics they were attached to, and a whole-tree assignment sends no
    // per-property notifications, so nothing reached the parameters: choosing
    // a preset changed the stored tree and left the sound exactly as it was.
    // Writing each value through the parameter is the documented path and it
    // also notifies the host, which the tree swap never did.
    for (int i = 0; i < p.state.getNumChildren(); ++i)
    {
        const auto child = p.state.getChild (i);
        if (! child.hasType ("PARAM")) continue;

        auto* param = apvts.getParameter (child.getProperty ("id").toString());
        if (param == nullptr) continue;   // parameter dropped since the preset

        const auto value = (float) (double) child.getProperty ("value", 0.0);
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (value));
        param->endChangeGesture();
    }

    current = index;

    // Presets may change which parameters exist in later versions; a value
    // the plugin no longer has is dropped, not applied.
    if (onChange) onChange (current);
    return true;
}

void PresetManager::next()    { if (! presets.isEmpty()) load ((current + 1) % presets.size()); }
void PresetManager::previous(){ if (! presets.isEmpty()) load ((current + presets.size() - 1) % presets.size()); }

int PresetManager::saveUser (const juce::String& name)
{
    auto clean = name.trim();
    if (clean.isEmpty()) clean = "Untitled";

    const auto file = getUserDirectory().getChildFile (clean + ".SurgeUIpreset");
    if (auto xml = apvts.copyState().createXml())
        xml->writeTo (file);

    rescan();

    for (int i = 0; i < presets.size(); ++i)
        if (presets[i].name == clean && ! presets[i].factory)
            return i;

    return -1;
}

bool PresetManager::exportVstPreset (int index, const juce::File& target,
                                     const juce::MemoryBlock& componentState,
                                     const std::array<char, 16>& uid) const
{
    if (! juce::isPositiveAndBelow (index, presets.size())) return false;
    if (componentState.getSize() == 0) return false;

    // VST3 preset container, as defined by the VST3 SDK:
    //   "VST3", version, 32 ASCII hex chars of the class id,
    //   int64 offset of the chunk list,
    //   chunk data, then "List", entry count, entries {id, offset, size},
    //   and a 4-byte zero terminator.
    juce::MemoryOutputStream out;

    out.write ("VST3", 4);
    out.writeInt (1);

    static const char* const hexDigits = "0123456789ABCDEF";
    char ascii[32];
    for (int i = 0; i < 16; ++i)
    {
        const auto b = (unsigned char) uid[(size_t) i];
        ascii[i * 2]     = hexDigits[b >> 4];
        ascii[i * 2 + 1] = hexDigits[(size_t) (b & 0x0f)];
    }
    out.write (ascii, 32);

    const auto dataOffset = (juce::int64) (4 + 4 + 32 + 8);   // 48
    const auto stateSize  = (juce::int64) componentState.getSize();
    out.writeInt64 (dataOffset + stateSize);                  // chunk list follows the data

    out.write (componentState.getData(), componentState.getSize());

    out.write ("List", 4);
    out.writeInt (1);
    out.write ("Comp", 4);
    out.writeInt64 (dataOffset);
    out.writeInt64 (stateSize);
    out.writeInt (0);                                         // terminator

    target.deleteFile();
    if (auto stream = target.createOutputStream())
    {
        stream->write (out.getData(), (size_t) out.getDataSize());
        stream->flush();
        return true;
    }
    return false;
}

bool PresetManager::deleteUser (int index)
{
    if (! juce::isPositiveAndBelow (index, presets.size())) return false;
    if (presets[index].factory) return false;

    getUserDirectory().getChildFile (presets[index].name + ".SurgeUIpreset").deleteFile();
    rescan();
    return true;
}
} // namespace surge
