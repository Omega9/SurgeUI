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

        e.anchor = LayoutItem::anchorFromName (it.getProperty ("anchor", "top-left").toString());
        entries.push_back (e);
    }

    referenceWidth = (int) v.getProperty ("referenceWidth", 0);
    referenceHeight = (int) v.getProperty ("referenceHeight", 0);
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
        // x в файле всегда «от края, на который смотрит anchor»: при topLeft
        // это левый край, при topRight — правый. Так файл переживает окна
        // другой ширины без пересчёта при каждой загрузке.
        juce::Array<juce::var> c { e.cells.getX(), e.cells.getY(), e.cells.getWidth(), e.cells.getHeight() };
        obj->setProperty ("cells", c);
        obj->setProperty ("anchor", LayoutItem::anchorName (e.anchor));
        arr.add (juce::var (obj.get()));
    }

    juce::DynamicObject::Ptr root (new juce::DynamicObject());
    root->setProperty ("grid", Grid::cell);
    if (referenceWidth > 0)
        root->setProperty ("referenceWidth", referenceWidth);
    if (referenceHeight > 0)
        root->setProperty ("referenceHeight", referenceHeight);
    root->setProperty ("items", arr);
    (void) cells;

    return file.replaceWithText (juce::JSON::toString (juce::var (root.get()), false));
}

void LayoutStore::set (const juce::String& name, juce::Rectangle<int> pixels,
                       LayoutItem::Anchor anchor, int containerWidth, int containerHeight)
{
    float x = pixels.getX() / (float) Grid::cell;
    float y = pixels.getY() / (float) Grid::cell;

    // Для привязанных к правому/нижнему краю храним расстояние ОТ края до
    // одноимённого края элемента: переезд окна другой ширины не тянет за
    // собой ряд, а нижние блоки не уезжают в середину при растяжении.
    if (LayoutItem::isRight (anchor) && containerWidth > 0)
        x = (float) (containerWidth - pixels.getRight()) / (float) Grid::cell;

    if (LayoutItem::isBottom (anchor) && containerHeight > 0)
        y = (float) (containerHeight - pixels.getBottom()) / (float) Grid::cell;

    LayoutItem item { name,
                      { x, y,
                        pixels.getWidth() / (float) Grid::cell,
                        pixels.getHeight() / (float) Grid::cell },
                      anchor };

    for (auto& e : entries)
        if (e.name == name) { e = item; return; }

    entries.push_back (item);
}

juce::Rectangle<int> LayoutStore::get (const juce::String& name, juce::Rectangle<int> fallback,
                                        int windowWidth, int windowHeight) const
{
    for (const auto& e : entries)
    {
        if (e.name != name) continue;

        const int w = Grid::px (e.cells.getWidth());
        const int h = Grid::px (e.cells.getHeight());
        int x = Grid::px (e.cells.getX());
        int y = Grid::px (e.cells.getY());

        // Размер окна не задан — берём тот, под который файл писался.
        const int useW = windowWidth  > 0 ? windowWidth  : referenceWidth;
        const int useH = windowHeight > 0 ? windowHeight : referenceHeight;

        if (LayoutItem::isRight (e.anchor) && useW > 0)   x = useW - x - w;
        if (LayoutItem::isBottom (e.anchor) && useH > 0)  y = useH - y - h;

        return { x, y, w, h };
    }
    return fallback;
}

LayoutItem::Anchor LayoutStore::anchorOf (const juce::String& name) const
{
    for (const auto& e : entries)
        if (e.name == name) return e.anchor;
    return LayoutItem::Anchor::topLeft;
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
