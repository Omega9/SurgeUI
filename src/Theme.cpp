#include <SurgeUI/Theme.h>

namespace surge
{
static juce::Colour c (uint32_t rgb) { return juce::Colour (0xff000000u | rgb); }

// ---------------------------------------------------------------------------
// Токены
// ---------------------------------------------------------------------------
static const char* kExtensions[] = { "svg", "png", "webp" };

const juce::Array<Theme::Token>& Theme::tokens()
{
    static const std::vector<Token> table
    {
        { "bg",          &Theme::bg },
        { "panel",       &Theme::panel },
        { "panelHi",     &Theme::panelHi },
        { "stroke",      &Theme::stroke },
        { "divider",     &Theme::divider },
        { "text",        &Theme::text },
        { "textDim",     &Theme::textDim },
        { "metalHi",     &Theme::metalHi },
        { "metalLo",     &Theme::metalLo },
        { "track",       &Theme::track },
        { "fill",        &Theme::fill },
        { "grip",        &Theme::grip },
        { "btn",         &Theme::btn },
        { "btnHi",       &Theme::btnHi },
        { "glass",       &Theme::glass },
        { "trem",        &Theme::trem },
        { "pan",         &Theme::pan },
        { "dop",         &Theme::dop },
        { "warn",        &Theme::warn },
        { "ok",          &Theme::ok },
        { "info",        &Theme::info },
        { "active",      &Theme::active },
        { "ledOff",      &Theme::ledOff },
        { "ledOn",       &Theme::ledOn },
        { "glow",        &Theme::glow },
        { "hot",         &Theme::hot },
        { "keyWhite",    &Theme::keyWhite },
        { "keyBlack",    &Theme::keyBlack },
        { "selection",   &Theme::selection },
        { "scrollThumb", &Theme::scrollThumb },
        { "menuHighlight", &Theme::menuHighlight },
    };

    static const juce::Array<Token> list (table.data(), (int) table.size());
    return list;
}

juce::Colour Theme::accentFor (int moduleIndex) const
{
    switch (moduleIndex)
    {
        case 0:  return trem;
        case 1:  return pan;
        default: return dop;
    }
}

// ---------------------------------------------------------------------------
// Шрифты
// ---------------------------------------------------------------------------
juce::Font Theme::font (const juce::String& role, float height, bool bold) const
{
    const bool isTitle = role.equalsIgnoreCase ("title")
                      || role.equalsIgnoreCase ("heading");
    const auto& family = isTitle ? fontTitle : fontBody;
    const auto scale   = isTitle ? fontScaleTitle : fontScaleBody;

    // Кегль не опускается ниже 1 px и не масштабируется выше 3x: множитель
    // из JSON — удобная настройка, а не способ сделать интерфейс нечитаемым.
    const auto size = juce::jlimit (1.0f, height * 3.0f,
                                    juce::jmax (1.0f, height * juce::jlimit (0.5f, 3.0f, scale)));

    auto opts = juce::FontOptions().withName (family).withHeight (size);
    if (bold) opts = opts.withStyle ("Bold");
    return juce::Font (opts);
}

// ---------------------------------------------------------------------------
// Встроенная тема по умолчанию
// ---------------------------------------------------------------------------
Theme Theme::defaultTheme()
{
    Theme t;
    t.name = "Default";
    t.bg       = c (0x111110);
    t.panel    = c (0x1a1917);
    t.panelHi  = c (0x242220);
    t.stroke   = c (0x35322e);
    t.divider  = c (0x2e2b27);
    t.text     = c (0xd9d2c5);
    t.textDim  = c (0x8d867a);
    t.metalHi  = c (0xb6afa2);
    t.metalLo  = c (0x0d0c0b);
    t.track    = c (0x0f0e0d);
    t.fill     = c (0x8c8f8a);
    t.grip     = c (0xa8a296);
    t.btn      = c (0x2a2824);
    t.btnHi    = c (0x3a3730);
    t.glass    = c (0x0b0b0a);
    t.trem     = c (0xb9a06a);
    t.pan      = c (0x8d9899);
    t.dop      = c (0x9a705c);
    t.warn     = c (0xa8493a);
    t.ok       = c (0x5f7f6a);
    t.info     = c (0x6a7f8f);
    t.active   = c (0xc2a26e);
    t.ledOff   = c (0x3a3730);
    t.ledOn    = c (0x8aa17f);
    // Выводятся из ledOn и active, а не задаются отдельно: тема, не знающая
    // о glow/hot, получает осмысленное свечение того же оттенка, что её
    // собственная подсветка, без правки JSON.
    t.glow     = t.ledOn.brighter (0.45f);
    t.hot      = t.active.brighter (0.35f);
    t.keyWhite = c (0xc9c1ae);
    t.keyBlack = c (0x1a1917);
    t.selection = c (0x3a3730);
    t.scrollThumb = c (0x5a554c);
    t.menuHighlight = c (0x3a3730);
    t.fontTitle = "DejaVu Serif";
    t.fontBody  = "DejaVu Sans";
    t.fontScaleTitle = 1.0f;
    t.fontScaleBody  = 1.0f;
    return t;
}

Theme Theme::originalTheme()
{
    Theme t = defaultTheme();
    t.name     = "Original";
    t.bg       = c (0x14161a);
    t.panel    = c (0x1b1e24);
    t.panelHi  = c (0x23272f);
    t.stroke   = c (0x2e343e);
    t.divider  = c (0x252a33);
    t.text     = c (0xe6eaf2);
    t.textDim  = c (0x8b95a7);
    t.metalHi  = c (0xe6eaf2);
    t.metalLo  = c (0x101216);
    t.track    = c (0x14161a);
    t.fill     = c (0x8b95a7);
    t.grip     = c (0xb9c2d1);
    t.btn      = c (0x23272f);
    t.btnHi    = c (0x2e343e);
    t.glass    = c (0x101216);
    t.trem     = c (0x4fe08a);
    t.pan      = c (0x4fb8f0);
    t.dop      = c (0xe0a24a);
    t.warn     = c (0xe85555);
    t.ok       = c (0x5f9f7a);
    t.info     = c (0x4fb8f0);
    t.active   = c (0x4fb8f0);
    return t;
}

// ---------------------------------------------------------------------------
// JSON
// ---------------------------------------------------------------------------
juce::var Theme::toVar() const
{
    auto* o = new juce::DynamicObject();
    for (const auto& tk : tokens())
        o->setProperty (tk.key, (this->*tk.member).toDisplayString (true));

    o->setProperty ("fontTitle", fontTitle);
    o->setProperty ("fontBody",  fontBody);
    if (! juce::approximatelyEqual (fontScaleTitle, 1.0f))
        o->setProperty ("fontTitleScale", (double) fontScaleTitle);
    if (! juce::approximatelyEqual (fontScaleBody, 1.0f))
        o->setProperty ("fontBodyScale", (double) fontScaleBody);

    return juce::var (o);
}

/** Разбор цвета из JSON.

    juce::Colour::fromString() в JUCE 9 идёт по символам и берёт только
    hex-цифры, пропуская всё прочее. Строка "#e9eef0" превращалась в
    0x00e9eef0 — цвет с нулевой альфой, то есть «прозрачный», и тема
    молча оставалась вся от default. Поэтому решётку снимаем сами и
    дописываем непрозрачную альфу, если её не задали.

    Формы: #rgb, #rrggbb, #aarrggbb (и те же без решётки). */
static bool parseThemeColour (const juce::String& text, juce::Colour& out)
{
    auto s = text.trim().removeCharacters ("#");
    if (s.isEmpty()) return false;

    if (s.length() == 3)   // #rgb -> #rrggbb
    {
        juce::String expanded;
        for (auto ch : s)
            expanded << ch << ch;
        s = expanded;
    }

    const auto isValidHex = [] (const juce::String& h)
    {
        if (h.isEmpty()) return false;
        for (auto ch : h)
            if (juce::CharacterFunctions::getHexDigitValue (ch) < 0)
                return false;
        return true;
    };

    if (! (s.length() == 6 || s.length() == 8) || ! isValidHex (s))
        return false;

    if (s.length() == 6)
        s = "FF" + s;

    // Alpha стоит первой (ARGB), как у Colour::toString().
    out = juce::Colour::fromString (s);
    return true;
}

void Theme::applyVar (const juce::var& v)
{
    auto* o = v.getDynamicObject();
    if (o == nullptr) return;

    for (const auto& tk : tokens())
    {
        const auto val = o->getProperty (tk.key);
        if (val.isVoid() || val.toString().isEmpty()) continue;

        juce::Colour col;
        if (parseThemeColour (val.toString(), col))
            this->*tk.member = col;
    }

    // Шрифты: то же дерево, отдельные ключи. Пустые строки игнорируются,
    // чтобы тема могла указать только семейство, только множитель или оба.
    const auto applyFont = [o, &v] (const juce::String& key,
                                    juce::String& family, float& scale)
    {
        const auto f = o->getProperty (key);
        if (f.isVoid()) return;

        if (const auto* arr = f.getArray())
        {
            if (arr->size() > 0)
                if (auto n = arr->getFirst().toString(); n.isNotEmpty())
                    family = n;
            if (arr->size() > 1)
                scale = (float) (double) arr->getReference (1);
            return;
        }

        const auto str = f.toString();
        if (str.isEmpty()) return;

        // Строка из одного числа — это множитель, иначе имя семейства.
        if (str.containsOnly ("0123456789.-") && str != "-" && str != ".")
            scale = (float) str.getDoubleValue();
        else
            family = str;
    };

    applyFont ("fontTitle", fontTitle, fontScaleTitle);
    applyFont ("fontBody",  fontBody,  fontScaleBody);
    juce::ignoreUnused (v);
}

Theme Theme::loadFromDirectory (const juce::File& dir, const Theme& fallback)
{
    Theme t = fallback;
    t.sourceDir = dir;
    t.name = dir.getFileName();

    const auto f = dir.getChildFile ("theme.json");
    if (f.existsAsFile())
    {
        if (auto parsed = juce::JSON::parse (f.loadFileAsString()); ! parsed.isVoid())
        {
            // Разрешаем верхнеуровневый объект с "name" и "colours".
            if (auto* o = parsed.getDynamicObject())
            {
                if (auto n = o->getProperty ("name"); n.toString().isNotEmpty())
                    t.name = n.toString();

                // Цвета лежат в объекте "colours", а шрифты — на верхнем
                // уровне файла. Раньше applyVar получал только colours, и
                // "fontTitle"/"fontBody" из темы никогда не читались.
                const auto colours = o->getProperty ("colours");
                t.applyVar (colours.isVoid() ? parsed : colours);

                // Зерно: необязательный параметр, в цветах ему места нет.
                const auto g = o->getProperty ("grain");
                if (! g.isVoid())
                    t.grain = juce::jlimit (0.0f, 1.0f, (float) (double) g);

                // var владеет DynamicObject и удаляет его сам, поэтому
                // объект создаётся в куче. Стековый давал двойное
                // освобождение при разрушении var.
                auto* fonts = new juce::DynamicObject();

                // Шрифты принимаются в двух формах: на верхнем уровне
                // ("fontTitle": ["DejaVu Serif", 1.08]) и вложенным объектом
                // ("fonts": {"title": ["...", 1.08]}). Вторую писал генератор тем.
                for (const auto* key : { "fontTitle", "fontTitleScale",
                                         "fontBody",  "fontBodyScale" })
                    if (const auto v = o->getProperty (key); ! v.isVoid())
                        fonts->setProperty (key, v);

                if (auto* fobj = o->getProperty ("fonts").getDynamicObject())
                {
                    // Внутри "fonts" принимаем оба написания ключей:
                    // "fontTitle" (как пишет toVar) и "title" (как пишут руками).
                    auto take = [fobj, fonts] (const juce::Identifier& from,
                                               const juce::Identifier& to)
                    {
                        if (const auto v = fobj->getProperty (from); ! v.isVoid())
                            fonts->setProperty (to, v);
                    };
                    take ("title", "fontTitle");
                    take ("fontTitle", "fontTitle");
                    take ("titleScale", "fontTitleScale");
                    take ("fontTitleScale", "fontTitleScale");
                    take ("body", "fontBody");
                    take ("fontBody", "fontBody");
                    take ("bodyScale", "fontBodyScale");
                    take ("fontBodyScale", "fontBodyScale");
                }

                t.applyVar (juce::var (fonts));

                // Привязка картинок: {"images": {"knob": "icons/knob.png"}}.
                if (auto* imgs = o->getProperty ("images").getDynamicObject())
                {
                    t.imagePaths.clear();
                    for (const auto& prop : imgs->getProperties())
                        t.imagePaths[prop.name.toString()] = prop.value.toString();
                }
            }
        }
    }
    return t;
}

bool Theme::saveToDirectory (const juce::File& dir) const
{
    if (! dir.createDirectory().wasOk()) return false;
    const auto f = dir.getChildFile ("theme.json");
    return f.replaceWithText (juce::JSON::toString (toVar(), true));
}

namespace
{
/** Одна плитка зерна на всю программу: 128x128, светлые и тёмные
    вкрапления с малой альфой. */
const juce::Image& grainTile()
{
    static const juce::Image img = []
    {
        const int n = 128;
        juce::Image i (juce::Image::ARGB, n, n, true);
        juce::Image::BitmapData d (i, juce::Image::BitmapData::writeOnly);
        juce::Random rng (0x5eed1234);

        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x)
            {
                const bool light = rng.nextBool();
                const auto a = (juce::uint8) (4 + rng.nextInt (22));
                d.setPixelColour (x, y,
                                  light ? juce::Colour ((juce::uint8) 255, (juce::uint8) 250,
                                                        (juce::uint8) 240, a)
                                        : juce::Colour ((juce::uint8) 0, (juce::uint8) 0,
                                                        (juce::uint8) 0, a));
            }
        return i;
    }();
    return img;
}
} // namespace

void Theme::drawGrain (juce::Graphics& g, juce::Rectangle<float> area, float radius) const
{
    if (grain <= 0.001f || area.getWidth() < 2.0f || area.getHeight() < 2.0f)
        return;

    const auto& tile = grainTile();

    juce::Graphics::ScopedSaveState save (g);

    juce::Path clip;
    clip.addRoundedRectangle (area, radius);
    g.reduceClipRegion (clip, {});

    g.setOpacity (juce::jlimit (0.0f, 1.0f, grain * 0.5f));

    for (float y = area.getY(); y < area.getBottom(); y += (float) tile.getHeight())
        for (float x = area.getX(); x < area.getRight(); x += (float) tile.getWidth())
            g.drawImageAt (tile, juce::roundToInt (x), juce::roundToInt (y));
}

juce::File Theme::imageFor (const juce::String& element) const
{
    // 1) Явная привязка из theme.json: "images": {"knob": "icons/knob.png"}.
    if (auto it = imagePaths.find (element); it != imagePaths.end())
    {
        auto f = sourceDir.getChildFile (it->second);
        if (f.existsAsFile()) return f;
    }

    // 2) Условное соглашение: <sourceDir>/icons/<element>.(svg|png|webp).
    if (sourceDir.isDirectory())
        for (const char* ext : kExtensions)
        {
            auto f = sourceDir.getChildFile ("icons").getChildFile (element + "." + ext);
            if (f.existsAsFile()) return f;
        }

    // 3) Недостающее берём из default — как и цвета.
    if (auto it = fallbackImagePaths.find (element); it != fallbackImagePaths.end())
    {
        auto f = fallbackDir.getChildFile (it->second);
        if (f.existsAsFile()) return f;
    }

    if (fallbackDir.isDirectory())
        for (const char* ext : kExtensions)
        {
            auto f = fallbackDir.getChildFile ("icons").getChildFile (element + "." + ext);
            if (f.existsAsFile()) return f;
        }

    return {};
}

bool Theme::hasImage (const juce::String& element) const
{
    return imageFor (element).existsAsFile();
}

// ---------------------------------------------------------------- manager
ThemeManager& ThemeManager::get()
{
    static ThemeManager instance;
    return instance;
}

juce::File ThemeManager::themesRoot()
{
    if (auto* fromEnv = std::getenv ("SURGEUI_THEMES"))
        return juce::File (juce::String::fromUTF8 (fromEnv));

    // Build-time theme folder. A plugin binary has no themes next to it, and
    // an installed plugin would otherwise offer a single built-in theme.
   #ifdef SURGEUI_THEMES_DIR
    {
        juce::File built (SURGEUI_THEMES_DIR);
        if (built.isDirectory())
            return built;
    }
   #endif

    // Рядом с приложением: <exe>/themes.
    // currentExecutableFile в некоторых сборках указывает не туда, поэтому
    // проверяем несколько кандидатов и берём первый реально существующий:
    // пустой список тем в выпадающем меню — цена ошибки в одном пути.
    juce::Array<juce::File> candidates;
    candidates.add (juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                        .getParentDirectory());
    candidates.add (juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                        .getParentDirectory());
    candidates.add (juce::File::getSpecialLocation (juce::File::currentApplicationFile));
    candidates.add (juce::File::getCurrentWorkingDirectory());

    for (const auto& base : candidates)
    {
        auto dir = base.getChildFile ("themes");
        if (dir.isDirectory())
            return dir;
    }

    // Запуск из файлового менеджера: рабочий каталог может быть где угодно
    // (обычно home), а демо лежит в build/.../Release. Поднимаемся вверх от
    // папки исполняемого файла — так дерево исходников находится всегда.
    {
        auto dir = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                       .getParentDirectory();
        for (int up = 0; up < 5 && dir.isDirectory(); ++up)
        {
            if (auto t = dir.getChildFile ("themes"); t.isDirectory())
                return t;
            dir = dir.getParentDirectory();
        }
    }

    // Ничего не нашли — возвращаем ожидаемый путь, чтобы ошибка была предсказуемой.
    return candidates[0].getChildFile ("themes");
}

ThemeManager::ThemeManager()
{
    theme = Theme::defaultTheme();
    rescan();
}

void ThemeManager::rescan()
{
    themes.clearQuick();
    themes.add (Theme::defaultTheme());

    // Themes the library carries itself. A plugin ships no themes folder, so
    // without these the settings plate would offer a single entry.
    {
        auto builtIn = Theme::originalTheme();
        bool duplicate = false;
        for (const auto& t : themes)
            if (t.name.equalsIgnoreCase (builtIn.name)) { duplicate = true; break; }
        if (! duplicate) themes.add (builtIn);
    }

    auto root = themesRoot();
    juce::Logger::writeToLog ("themes root: " + root.getFullPathName()
                              + (root.isDirectory() ? " (ok)" : " (MISSING)"));

    // Встроенная тема Default не загружается из каталога, поэтому у неё не было
    // sourceDir — и `icons/logo.svg` из themes/default не находился: шапка и
    // About рисовали процедурный знак вместо настоящего логотипа.
    if (root.isDirectory())
    {
        const auto builtDir = root.getChildFile ("default");
        if (builtDir.isDirectory())
            for (auto& t : themes)
                if (t.sourceDir == juce::File() && t.name.equalsIgnoreCase ("Default"))
                {
                    t.sourceDir = builtDir;
                    t.fallbackDir = builtDir;
                }
    }
    if (root.isDirectory())
    {
        // Каталог default: из него берутся недостающие цвета и картинки.
        const auto defaultDir = root.getChildFile ("default");

        for (const auto& entry : juce::RangedDirectoryIterator (
                 root, false, "*", juce::File::findDirectories))
        {
            const auto dir = entry.getFile();
            // Папка default встроенная и отдельно не грузится.
            if (dir.getFileName().equalsIgnoreCase ("default")) continue;

            // Шаблон наследования: "extends": "vector" или "raster" делает
            // тему вариантом шаблона, а не копией. Недостающие ключи берутся
            // из родителя, поэтому альтернативная палитра — это 10 строк
            // цвета поверх шаблона, а не полный файл.
            juce::String parentName = "default";
            if (auto* o = juce::JSON::parse (dir.getChildFile ("theme.json")
                                                 .loadFileAsString()).getDynamicObject())
                if (auto e = o->getProperty ("extends"); e.toString().isNotEmpty())
                    parentName = e.toString();

            Theme parent = Theme::defaultTheme();
            if (! parentName.equalsIgnoreCase ("default"))
                for (const auto& existing : themes)
                    if (existing.name.equalsIgnoreCase (parentName)) { parent = existing; break; }

            auto t = Theme::loadFromDirectory (dir, parent);
            t.fallbackDir = parentName.equalsIgnoreCase ("default")
                                ? defaultDir : root.getChildFile (parentName);
            t.parentName = parentName;
            juce::Logger::writeToLog ("loaded " + dir.getFileName() + " -> name=" + t.name
                                      + " extends=" + t.parentName
                                      + " bg=" + t.bg.toDisplayString (true)
                                      + " fontTitle=" + t.fontTitle
                                      + " x" + juce::String (t.fontScaleTitle, 2)
                                      + " fontBody=" + t.fontBody
                                      + " x" + juce::String (t.fontScaleBody, 2));
            if (! t.sourceDir.isDirectory())
                juce::Logger::writeToLog ("  ! sourceDir bad for " + dir.getFileName());

            // Недостающие картинки берём из default, если там они есть.
            if (defaultDir.isDirectory())
                if (auto d = juce::JSON::parse (defaultDir.getChildFile ("theme.json")
                                                    .loadFileAsString());
                    ! d.isVoid())
                    if (auto* o = d.getDynamicObject())
                        if (auto* imgs = o->getProperty ("images").getDynamicObject())
                            for (const auto& prop : imgs->getProperties())
                                t.fallbackImagePaths[prop.name.toString()] =
                                    prop.value.toString();

            bool replaced = false;
            for (auto& existing : themes)
                if (existing.name.equalsIgnoreCase (t.name)) { existing = t; replaced = true; break; }
            if (! replaced) themes.add (t);
        }
    }
    juce::Logger::writeToLog ("themes found: " + juce::String (themes.size()));

    // Сохраняем активную тему по имени, если она ещё есть.
    for (const auto& t : themes)
        if (t.name == theme.name) { theme = t; break; }
}

void ThemeManager::setTheme (const Theme& t)
{
    // A theme applied from a preset or a file outside the themes root must
    // still appear in the list: otherwise the picker opens on a blank row
    // because nothing matches the active name.
    bool known = false;
    for (const auto& k : themes)
        if (k.name.equalsIgnoreCase (t.name)) { known = true; break; }
    if (! known && t.name.isNotEmpty())
        themes.add (t);

    theme = t;
    juce::Logger::writeToLog ("setTheme \"" + t.name + "\" bg=" + t.bg.toDisplayString (true)
                              + " clients=" + juce::String (clients.size()));
    for (auto* client : clients)
        if (client != nullptr)
            client->applyTheme (theme);
}

void ThemeManager::setThemeByName (const juce::String& name)
{
    for (const auto& t : themes)
        if (t.name.equalsIgnoreCase (name))
            return setTheme (t);

    juce::Logger::writeToLog ("setThemeByName: no theme named \"" + name + "\" among "
                              + juce::String (themes.size()));
}

void ThemeManager::add (ThemeAware* client)
{
    if (client == nullptr || clients.contains (client))
        return;

    clients.add (client);

    // Новый клиент сразу получает ТЕКУЩУЮ тему. Без этого компонент жил с
    // цветами JUCE до первой смены темы: именно так текстовые поля в VALUES
    // оставались системного серо-синего цвета, хотя палитра тёплая.
    client->applyTheme (theme);
}

void ThemeManager::remove (ThemeAware* client) { clients.removeAllInstancesOf (client); }
} // namespace surge
