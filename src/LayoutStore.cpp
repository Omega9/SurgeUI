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

    // The design page writes a different shape: {"plugin":{w,h},
    // "elements":{name:{x,y,w,h,text}}}. It is a first-class format here, so a
    // saved page loads without hand-editing. A file may hold both.
    const bool pageFormat = (arr == nullptr) && v.hasProperty ("elements");

    if (arr == nullptr && ! pageFormat) return false;

    const int gc = (int) v.getProperty ("grid", (double) Grid::cell);

    for (auto& it : arr != nullptr ? *arr : juce::Array<juce::var>{})
    {
        if (! it.isObject()) continue;
        LayoutItem e;
        e.name = it.getProperty ("name", juce::var()).toString();
        if (e.name.isEmpty()) continue;

        // Either pixels (px) or cells are accepted. Pixels are converted back
        // into cells so the file always speaks in grid units.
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

    if (pageFormat)
    {
        texts.clear();
        const auto elements = v.getProperty ("elements", {});
        auto* o = elements.getDynamicObject();
        if (o != nullptr)
            for (const auto& p : o->getProperties())
            {
                const auto name = p.name.toString();
                if (name.isEmpty() || ! p.value.isObject()) continue;

                const int x = (int) juce::roundToInt ((double) p.value.getProperty ("x", 0));
                const int y = (int) juce::roundToInt ((double) p.value.getProperty ("y", 0));
                const int w = juce::jmax (Grid::cell, (int) juce::roundToInt ((double) p.value.getProperty ("w", 0)));
                const int h = juce::jmax (Grid::cell, (int) juce::roundToInt ((double) p.value.getProperty ("h", 0)));
                if (w <= 0 || h <= 0) continue;

                entries.push_back ({ name,
                                     { x / (float) Grid::cell, y / (float) Grid::cell,
                                       w / (float) Grid::cell, h / (float) Grid::cell },
                                     LayoutItem::Anchor::topLeft });

                const auto t = p.value.getProperty ("text", "").toString();
                if (t.isNotEmpty()) texts[name] = t;
            }

        const auto pluginVar = v.getProperty ("plugin", {});
        if (pluginVar.isObject())
        {
            referenceWidth  = (int) juce::roundToInt ((double) pluginVar.getProperty ("w", 0));
            referenceHeight = (int) juce::roundToInt ((double) pluginVar.getProperty ("h", 0));
        }

        loaded = ! entries.empty();
        return loaded;
    }

    // Texts: the page lets a designer retype a title or a caption, and the
    // plugin reads it back from here.
    texts.clear();
    const auto textsVar = v.getProperty ("texts", {});
    if (textsVar.isObject())
        if (auto* o = textsVar.getDynamicObject())
            for (const auto& p : o->getProperties())
                texts[p.name.toString()] = p.value.toString();

    referenceWidth = (int) v.getProperty ("referenceWidth", 0);
    referenceHeight = (int) v.getProperty ("referenceHeight", 0);
    loaded = ! entries.empty();
    juce::ignoreUnused (gc);
    return loaded;
}

// ------------------------------------------------------------------ locate
juce::File LayoutStore::userDataDir (const juce::String& appName)
{
    // One vendor folder for every SurgeUI product: a user folder is a list of
    // names a person reads, and "Omega9" keeps that list short. The product
    // name inside it separates the files of each plugin.
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                    .getChildFile ("Omega9");

    if (appName.isNotEmpty())
        base = base.getChildFile (appName);

    base.createDirectory();
    return base;
}

juce::File LayoutStore::findExisting (const juce::String& fileName, const juce::String& appName)
{
    // The user folder is tried first: it is the one location that survives a
    // reinstall, exists in every host, and is writable.
    if (appName.isNotEmpty())
    {
        const auto userFile = userDataDir (appName).getChildFile (fileName);
        if (userFile.existsAsFile()) return userFile;
    }

    // Legacy search, kept so a design saved next to the binary before this
    // change is still found instead of silently disappearing.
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

juce::File LayoutStore::findOrCreatePath (const juce::String& fileName, const juce::String& appName)
{
    // Writing always goes to the user folder when the product is known: a
    // path next to a VST3 lands inside the host's folder and is lost on the
    // next host update, which is exactly what the user folder avoids.
    if (appName.isNotEmpty())
        return userDataDir (appName).getChildFile (fileName);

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
        // In the file x is always "from the edge the anchor looks at": left edge
        // for topLeft, right edge for topRight. That way the file survives
        // windows of another width without a recount on every load.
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

    if (! texts.empty())
    {
        juce::DynamicObject::Ptr tx (new juce::DynamicObject());
        for (const auto& [k, v2] : texts)
            tx->setProperty (k, v2);
        root->setProperty ("texts", juce::var (tx.get()));
    }
    (void) cells;

    return file.replaceWithText (juce::JSON::toString (juce::var (root.get()), false));
}

void LayoutStore::set (const juce::String& name, juce::Rectangle<int> pixels,
                       LayoutItem::Anchor anchor, int containerWidth, int containerHeight)
{
    float x = pixels.getX() / (float) Grid::cell;
    float y = pixels.getY() / (float) Grid::cell;

    // For entries anchored right or bottom we store the distance FROM that edge
    // to the same edge of the element: a window of another width does not drag
    // the row along, and bottom blocks do not slide into the middle when
    // stretched.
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

        // The window size is not given — use the one the file was written for.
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

juce::String LayoutStore::getText (const juce::String& name) const
{
    if (const auto it = texts.find (name); it != texts.end()) return it->second;
    return {};
}

void LayoutStore::setText (const juce::String& name, const juce::String& text)
{
    if (name.isEmpty()) return;
    if (text.isEmpty()) texts.erase (name);
    else texts[name] = text;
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
