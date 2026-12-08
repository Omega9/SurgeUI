#include <SurgeUI/Theme.h>

namespace surge
{
static juce::Colour c (uint32_t rgb) { return juce::Colour (0xff000000u | rgb); }

juce::Colour Theme::accentFor (int moduleIndex) const
{
    switch (moduleIndex)
    {
        case 0:  return trem;
        case 1:  return pan;
        default: return dop;
    }
}

Theme Theme::clinical()
{
    Theme t;
    t.name = "A - Clinical";
    t.bg      = c (0x111110);
    t.panel   = c (0x1a1917);
    t.panelHi = c (0x242220);
    t.stroke  = c (0x35322e);
    t.divider = c (0x2e2b27);
    t.text    = c (0xd9d2c5);
    t.textDim = c (0x8d867a);
    t.metalHi = c (0xb6afa2);
    t.metalLo = c (0x0d0c0b);
    t.track   = c (0x0f0e0d);
    t.fill    = c (0x8c8f8a);
    t.grip    = c (0xa8a296);
    t.btn     = c (0x2a2824);
    t.btnHi   = c (0x3a3730);
    t.glass   = c (0x0b0b0a);
    t.trem    = c (0xb9a06a);
    t.pan     = c (0x8d9899);
    t.dop     = c (0x9a705c);
    t.warn    = c (0xa8493a);
    t.ok      = c (0x5f7f6a);
    t.info    = c (0x6a7f8f);
    t.active  = c (0xc2a26e);
    t.ledOff  = c (0x3a3730);
    t.ledOn   = c (0x8aa17f);
    t.keyWhite= c (0xc9c1ae);
    t.keyBlack= c (0x1a1917);
    return t;
}

Theme Theme::mineral()
{
    auto t = clinical();
    t.name = "B - Mineral";
    t.bg = c (0x100f0e);  t.panel = c (0x191817);  t.panelHi = c (0x232120);
    t.trem = c (0x6d8f86); t.pan = c (0x5f7a92);   t.dop = c (0xa5704f);
    t.ok = c (0x4f7059);   t.info = c (0x5b7590); t.active = c (0xc9a878);
    t.btn = c (0x282622);  t.btnHi = c (0x3d3a33);
    t.grip = c (0xb3ada0); t.fill = c (0x7d8a88);
    t.ledOn = c (0x5f8f7a); t.keyWhite = c (0xd0c8b6); t.keyBlack = c (0x171614);
    return t;
}

Theme Theme::lab()
{
    auto t = clinical();
    t.name = "C - Lab";
    t.bg = c (0x131211);  t.panel = c (0x1d1a17);  t.panelHi = c (0x282420);
    t.trem = c (0xb49366); t.pan = c (0x87937f);   t.dop = c (0xa06048);
    t.ok = c (0x68795a);   t.info = c (0x6f7d88); t.active = c (0xd0b083);
    t.btn = c (0x2c2721);  t.btnHi = c (0x40392f);
    t.grip = c (0xbdb39e); t.fill = c (0x938b78);
    t.ledOn = c (0x7f9a6b); t.keyWhite = c (0xd6ccb6); t.keyBlack = c (0x1b1815);
    return t;
}

juce::Array<Theme> Theme::all()
{
    return { clinical(), mineral(), lab() };
}

// ---------------------------------------------------------------- manager
ThemeManager& ThemeManager::get()
{
    static ThemeManager instance;
    return instance;
}

void ThemeManager::setTheme (const Theme& t)
{
    theme = t;
    for (auto* client : clients)
        if (client != nullptr)
            client->applyTheme (theme);
}

void ThemeManager::setThemeByName (const juce::String& name)
{
    for (auto& t : Theme::all())
        if (t.name.containsIgnoreCase (name) || t.name.startsWithIgnoreCase (name))
            return setTheme (t);
}

void ThemeManager::add (ThemeAware* client)
{
    if (client != nullptr && ! clients.contains (client))
    {
        clients.add (client);
        client->applyTheme (theme);
    }
}

void ThemeManager::remove (ThemeAware* client)
{
    clients.removeAllInstancesOf (client);
}
} // namespace surge
