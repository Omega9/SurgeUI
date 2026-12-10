#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <map>
#include <vector>

namespace surge
{
/** One preset: a name and the full parameter tree it restores. */
struct Preset
{
    juce::String name;
    juce::ValueTree state;
    bool factory = false;
};

/** A factory preset declared by the plugin as parameter overrides.

    Only the values it mentions are changed; everything else keeps whatever
    the plugin's defaults are. That keeps preset definitions short and lets a
    new parameter appear later without rewriting every preset. */
struct PresetTemplate
{
    juce::String name;
    std::map<juce::String, float> values;
};

/** Preset storage for any SurgeUI plugin.

    Two layers:
      * factory presets, declared in code by the plugin (always present);
      * user presets, saved as XML in <app data>/<pluginId>/presets.
    The manager owns only the list and the files; the host state stays in
    AudioProcessorValueTreeState, so the host's own preset system keeps
    working and nothing is duplicated in a second format. */
class PresetManager
{
public:
    PresetManager (juce::AudioProcessorValueTreeState& state, juce::String pluginId);

    /** Declares the factory bank. Called once, from the plugin constructor. */
    void setFactoryPresets (std::vector<PresetTemplate>);

    /** Re-reads the user folder and rebuilds the list. */
    void rescan();

    int getNumPresets() const noexcept        { return presets.size(); }
    juce::String getName (int index) const;
    bool isFactory (int index) const;
    int getCurrent() const noexcept           { return current; }

    /** Restores a preset. Returns false when the index is out of range. */
    bool load (int index);
    void next();
    void previous();

    /** Saves the current state under a name; returns the new index. */
    int saveUser (const juce::String& name);

    /** Writes a .vstpreset that any VST3 host can load from its own preset
        browser. Needs the plugin's VST3 identity: component class id (the
        FUID JUCE builds from manufacturer + plugin code), and the state
        blob from getStateInformation. Returns false if the file could not
        be written. */
    bool exportVstPreset (int index, const juce::File& target,
                          const juce::MemoryBlock& componentState,
                          const std::array<char, 16>& vst3ClassId) const;

    /** Deletes a user preset; factory entries are refused. */
    bool deleteUser (int index);

    juce::File getUserDirectory() const;

    /** Called after a load, a save or a rescan so the UI can follow. */
    std::function<void (int)> onChange;

private:
    juce::ValueTree buildFromTemplate (const PresetTemplate&) const;
    void rebuild();

    juce::AudioProcessorValueTreeState& apvts;
    juce::String pluginId;
    std::vector<PresetTemplate> factoryTemplates;
    juce::Array<Preset> presets;
    int current = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
} // namespace surge
