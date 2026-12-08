#include "SurgeUI/LayoutStore.h"

namespace surge
{
LayoutStore::LayoutStore (juce::String fileName) : file (std::move (fileName))
{
}

bool LayoutStore::load()
{
    loaded = false;
    entries.clear();

    if (! file.existsAsFile()) return false;
    auto text = file.loadFileAsString();
    auto v = juce::JSON::parse (text);
    if (! v.isObject()) return false;

    auto items = v.getProperty ("items", {});
    auto* arr = items.getArray();
    if (arr == nullptr) return false;

    const int gc = (int) v.getProperty ("grid", (double) Grid::cell);

    for (auto& it : *arr)
    {
        if (! it.isObject()) continue;
        LayoutItem e;
        e.name = it.getProperty ("name", juce::var()).toString();
        if (e.name.isEmpty()) continue;

        // Принимаем либо пиксели (px), либо ячейки (cells). Пиксели
        // переводятся обратно в ячейки, чтобы файл всегда был про сетку.
        if (it.hasProperty ("cells"))
        {
            auto c = it.getProperty ("cells", juce::var());
            if (auto* a = c.getArray(); a != nullptr && a->size() == 4)
                e.cells = juce::Rectangle<float> ((float) (double) (*a)[0], (float) (double) (*a)[1],
                                                  (float) (double) (*a)[2], (float) (double) (*a)[3]);
            else
                continue;
        }
        else if (it.hasProperty ("px"))
        {
            auto p = it.getProperty ("px", juce::var());
            if (auto* a = p.getArray(); a != nullptr && a->size() == 4)
            {
                auto toCells = [gc] (double v) { return (float) (v / (double) gc); };
                e.cells = juce::Rectangle<float> (toCells ((double) (*a)[0]), toCells ((double) (*a)[1]),
                                                  toCells ((double) (*a)[2]), toCells ((double) (*a)[3]));
            }
            else
                continue;
        }
        else
        {
            continue;
        }

        entries.push_back (e);
    }

    loaded = ! entries.empty();
    juce::ignoreUnused (gc);
    return loaded;
}

// ------------------------------------------------------------------ locate
juce::File LayoutStore::findExisting (const juce::String& fileName)
{
    for (const auto& dir : {
             juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory(),
             juce::File::getCurrentWorkingDirectory(),
             juce::File::getSpecialLocation (juce::File::currentApplicationFile).getParentDirectory() })
    {
        if (dir == juce::File()) continue;
        const auto f = dir.getChildFile (fileName);
        if (f.existsAsFile()) return f;
    }
    return {};
}

juce::File LayoutStore::findOrCreatePath (const juce::String& fileName)
{
    // Only an existing file is picked up on start; this helper is used when
    // the file is about to be written (Export) and nothing exists yet.
    auto exeDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    if (exeDir == juce::File() || ! exeDir.isDirectory())
        exeDir = juce::File::getSpecialLocation (juce::File::currentApplicationFile).getParentDirectory();

    if (exeDir.isDirectory() && exeDir.hasWriteAccess())
        return exeDir.getChildFile (fileName);

    return juce::File::getCurrentWorkingDirectory().getChildFile (fileName);
}

bool LayoutStore::save() const
{
    juce::Array<juce::var> arr;
    juce::Array<juce::var> cells;

    for (auto& e : entries)
    {
        juce::DynamicObject::Ptr obj (new juce::DynamicObject());
        obj->setProperty ("name", e.name);
        juce::Array<juce::var> c { e.cells.getX(), e.cells.getY(), e.cells.getWidth(), e.cells.getHeight() };
        obj->setProperty ("cells", c);
        arr.add (juce::var (obj.get()));
    }

    juce::DynamicObject::Ptr root (new juce::DynamicObject());
    root->setProperty ("grid", Grid::cell);
    root->setProperty ("items", arr);
    (void) cells;

    return file.replaceWithText (juce::JSON::toString (juce::var (root.get()), false));
}

void LayoutStore::set (const juce::String& name, juce::Rectangle<int> pixels)
{
    LayoutItem item { name,
                      { pixels.getX() / (float) Grid::cell,
                        pixels.getY() / (float) Grid::cell,
                        pixels.getWidth() / (float) Grid::cell,
                        pixels.getHeight() / (float) Grid::cell } };

    for (auto& e : entries)
        if (e.name == name) { e = item; return; }

    entries.push_back (item);
}

juce::Rectangle<int> LayoutStore::get (const juce::String& name, juce::Rectangle<int> fallback) const
{
    for (auto& e : entries)
        if (e.name == name)
            return { Grid::px (e.cells.getX()), Grid::px (e.cells.getY()),
                     Grid::px (e.cells.getWidth()), Grid::px (e.cells.getHeight()) };
    return fallback;
}

bool LayoutStore::has (const juce::String& name) const
{
    for (auto& e : entries) if (e.name == name) return true;
    return false;
}

bool LayoutStore::allOnGrid() const
{
    for (auto& e : entries)
    {
        auto r = juce::Rectangle<int> (Grid::px (e.cells.getX()), Grid::px (e.cells.getY()),
                                       Grid::px (e.cells.getWidth()), Grid::px (e.cells.getHeight()));
        if (! Grid::onGrid (r)) return false;
    }
    return true;
}

juce::StringArray LayoutStore::offGridItems() const
{
    juce::StringArray out;
    for (auto& e : entries)
    {
        auto r = juce::Rectangle<int> (Grid::px (e.cells.getX()), Grid::px (e.cells.getY()),
                                       Grid::px (e.cells.getWidth()), Grid::px (e.cells.getHeight()));
        if (! Grid::onGrid (r)) out.add (e.name);
    }
    return out;
}
} // namespace surge
