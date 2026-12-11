#pragma once

#include <juce_graphics/juce_graphics.h>
#include <juce_data_structures/juce_data_structures.h>
#include <map>

namespace surge
{
/** Theme tokens, runtime-swappable. No compile-time constants.

    Тема — это набор цветов плюс путь к каталогу, откуда она загружена.
    Каталог темы содержит theme.json (цвета) и при необходимости
    графику: svg/png/webp, имена которых привязаны к элементам.
    Недостающие значения берутся из темы default. */
struct Theme
{
    juce::String name = "default";

    juce::Colour bg, panel, panelHi, stroke, divider;
    juce::Colour text, textDim;
    juce::Colour metalHi, metalLo;
    juce::Colour track, fill, grip;
    juce::Colour btn, btnHi, glass;
    juce::Colour trem, pan, dop, warn, ok, info, active;
    juce::Colour ledOff, ledOn;
    /** Состояния «живого» индикатора: glow — сигнал идёт, hot — раскалён
        (заморозка). Необязательные: отсутствие в theme.json оставляет
        умолчания defaultTheme(), которые выведены из ledOn и active. */
    juce::Colour glow, hot;
    juce::Colour keyWhite, keyBlack;
    juce::Colour selection, scrollThumb, menuHighlight;

    // --- Шрифты ----------------------------------------------------------
    // Имя семейства плюс множитель кегля. Отдельные токены, а не один
    // "font", потому что заголовок почти всегда serif, а подписи — гротеск,
    // и тема должна мочь сменить их независимо.
    juce::String fontTitle = "DejaVu Serif";
    juce::String fontBody  = "DejaVu Sans";
    float fontScaleTitle = 1.0f;
    float fontScaleBody  = 1.0f;

    /** Плотность зерна на панелях, 0..1. Ноль — гладкая панель (default),
        Aged задаёт ненулевое значение, и тема отличается не только цветом. */
    float grain = 0.0f;

    /** Наносит зерно на область панели, если тема его задаёт. */
    void drawGrain (juce::Graphics&, juce::Rectangle<float> area, float radius) const;

    /** Шрифт по роли: title / body. Кегль умножается на множитель темы.
        Неизвестная роль возвращает body. */
    juce::Font font (const juce::String& role, float height,
                     bool bold = false) const;

    /** Каталог, откуда загружена тема. Пустой — тема встроенная. */
    juce::File sourceDir;

    /** Имя шаблона, от которого тема наследует недостающие ключи
        (из "extends" в theme.json). "default" — обычная тема. */
    juce::String parentName = "default";
    /** Привязка картинок к элементам из theme.json: "images": {"knob": "icons/knob.png"}.
        Пути относительны каталога темы. */
    std::map<juce::String, juce::String> imagePaths;
    /** Пути картинок из темы-родителя (default), когда в своей нет. */
    std::map<juce::String, juce::String> fallbackImagePaths;
    /** Каталог темы-родителя, с которым ищутся недостающие картинки. */
    juce::File fallbackDir;
    /** Изображение для элемента: сначала своё из "images", затем
        <sourceDir>/icons/<element>.(svg|png|webp), затем то же в default.
        Пусто — рисуется процедурно. */
    juce::File imageFor (const juce::String& element) const;
    /** Сама картинка, если есть. */
    bool hasImage (const juce::String& element) const;

    juce::Colour accentFor (int moduleIndex) const;

    /** Встроенная тема по умолчанию: A Clinical. */
    static Theme defaultTheme();

    /** Палитра 1.0 (холодный сине-серый с яркими акцентами модулей).
        Живёт здесь, а не в плагине: плагин, начинавший со своей схемы,
        переходит на тему библиотеки и лишь переключает её. */
    static Theme originalTheme();

    /** Загрузка из каталога: theme.json поверх defaultTheme().
        Отсутствующие ключи не трогают значения default. */
    static Theme loadFromDirectory (const juce::File& dir, const Theme& fallback);

    /** Запись в theme.json (все токены). */
    bool saveToDirectory (const juce::File& dir) const;

    /** Пары токен ↔ цвет: единый список для JSON, сохранения и отладки. */
    struct Token { const char* key; juce::Colour Theme::*member; };
    static const juce::Array<Token>& tokens();

    /** Тема как дерево цветов (для JSON). */
    juce::var toVar() const;
    /** Наложение дерева на тему: неизвестные ключи игнорируются. */
    void applyVar (const juce::var& v);
};

/** Every component that wants recolouring without restart implements this. */
struct ThemeAware
{
    virtual ~ThemeAware() = default;
    virtual void applyTheme (const Theme&) = 0;
};

/** Source of truth for the active theme. */
class ThemeManager
{
public:
    static ThemeManager& get();

    const Theme& getTheme() const noexcept { return theme; }

    /** Список доступных тем: default + все каталоги в папке тем. */
    const juce::Array<Theme>& getThemes() const noexcept { return themes; }

    /** Корень поиска тем: <app>/themes, или переменная SURGEUI_THEMES. */
    static juce::File themesRoot();

    /** Перечитать каталоги тем. Активная тема сохраняется по имени. */
    void rescan();

    void setTheme (const Theme& t);
    void setThemeByName (const juce::String& name);

    void add (ThemeAware* client);
    void remove (ThemeAware* client);

private:
    ThemeManager();

    Theme theme;
    juce::Array<Theme> themes;
    juce::Array<ThemeAware*> clients;
};
} // namespace surge
