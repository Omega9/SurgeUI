#include "SurgeUI/SurgeTabbedComponent.h"

namespace surge
{
// ---------------------------------------------------------------------------
// SurgeTabBarPainter — рисует только полосу вкладок
// ---------------------------------------------------------------------------
SurgeTabBarPainter::SurgeTabBarPainter() = default;

// Кнопка «ещё вкладки»: без неё TabbedButtonBar падает в setAlwaysOnTop
// на nullptr, когда полоса не вмещается. Берём штатную из LookAndFeel_V2.
juce::Button* SurgeTabBarPainter::createTabBarExtrasButton ()
{
    return juce::LookAndFeel_V2::createTabBarExtrasButton();
}

juce::Colour SurgeTabBarPainter::accentForTab (const juce::TabBarButton& button) const
{
    if (! moduleAccents) return theme.trem;

    const int moduleIndex = juce::isPositiveAndBelow (button.getIndex(), accents.size())
                                ? accents[button.getIndex()] : -1;
    if (moduleIndex < 0) return theme.trem;

    return theme.accentFor (moduleIndex);
}

int SurgeTabBarPainter::getTabButtonBestWidth (juce::TabBarButton& button, int tabDepth)
{
    const auto font = juce::Font (juce::FontOptions (12.0f, juce::Font::bold));
    const int textW = juce::GlyphArrangement::getStringWidthInt (font,
                                                                 button.getButtonText().trim());
    if (button.getExtraComponent() != nullptr)
        return textW + 40;

    return juce::jlimit (tabDepth * 3, 260, textW + 28);
}

int SurgeTabBarPainter::getTabButtonOverlap (int) { return 0; }

int SurgeTabBarPainter::getTabButtonSpaceAroundImage() { return 8; }

juce::Rectangle<int> SurgeTabBarPainter::getTabButtonExtraComponentBounds (
    const juce::TabBarButton&, juce::Rectangle<int>& textArea, juce::Component& extraComp)
{
    return textArea.removeFromRight (extraComp.getWidth());
}

juce::Font SurgeTabBarPainter::getTabButtonFont (juce::TabBarButton&, float height)
{
    return juce::Font (juce::FontOptions (juce::jmin (12.0f, height * 0.55f)));
}

void SurgeTabBarPainter::createTabButtonShape (juce::TabBarButton&, juce::Path& path,
                                               bool, bool)
{
    path.clear();
}

void SurgeTabBarPainter::fillTabButtonShape (juce::TabBarButton&, juce::Graphics&,
                                             const juce::Path&, bool, bool)
{
}

void SurgeTabBarPainter::drawTabbedButtonBarBackground (juce::TabbedButtonBar&, juce::Graphics&)
{
    // Фон рисуется самими вкладками: полоса не должна быть отдельным блоком.
}

void SurgeTabBarPainter::drawTabAreaBehindFrontButton (juce::TabbedButtonBar& bar,
                                                       juce::Graphics& g,
                                                       int w, int h)
{
    juce::ignoreUnused (w);

    // Линия-разделитель под рядом, кроме места под активной вкладкой:
    // она сливается с содержимым.
    juce::Rectangle<int> frontArea;
    if (auto* front = bar.getTabButton (bar.getCurrentTabIndex()))
        frontArea = front->getBounds();

    const int lineY = (bar.getOrientation() == juce::TabbedButtonBar::TabsAtTop) ? h - 1 : 0;

    g.setColour (theme.stroke);
    if (frontArea.isEmpty())
    {
        g.drawHorizontalLine (lineY, 0.0f, (float) bar.getWidth());
        return;
    }

    g.drawHorizontalLine (lineY, 0.0f, (float) frontArea.getX());
    g.drawHorizontalLine (lineY, (float) frontArea.getRight(), (float) bar.getWidth());
}

void SurgeTabBarPainter::drawTabButton (juce::TabBarButton& button, juce::Graphics& g,
                                        bool isMouseOver, bool isMouseDown)
{
    const auto active = button.isFrontTab();
    const auto accent = accentForTab (button);

    auto r = button.getActiveArea().toFloat();
    if (r.isEmpty()) return;

    // Активная вкладка приподнята на 2 px; неактивные стоят на общей линии.
    if (active)
        r = r.translated (0.0f, -2.0f);

    const float radius = 5.0f;

    if (active)
    {
        juce::ColourGradient bg (theme.btnHi.brighter (0.06f), r.getX(), r.getY(),
                                 theme.btnHi.darker (0.12f), r.getX(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, radius);

        auto strip = r.withHeight (3.0f).reduced (10.0f, 0.0f);
        g.setColour (accent);
        g.fillRoundedRectangle (strip, 1.5f);

        g.setColour (theme.metalHi.withAlpha (0.55f));
        g.drawLine (r.getX() + 4.0f, r.getY() + 0.5f, r.getRight() - 4.0f, r.getY() + 0.5f, 1.0f);

        g.setColour (accent.withAlpha (0.85f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);

        g.setColour (theme.panel);
        g.fillRect (r.getX() + 1.0f, r.getBottom() - 1.0f, r.getWidth() - 2.0f, 2.0f);
    }
    else
    {
        auto fill = theme.btn.withMultipliedAlpha (0.65f);
        if (isMouseDown) fill = theme.btnHi;
        else if (isMouseOver) fill = theme.btn.brighter (0.10f);

        g.setColour (fill);
        g.fillRoundedRectangle (r, radius);
        g.setColour (theme.stroke);
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }

    drawTabButtonText (button, g, isMouseOver, isMouseDown);
}

void SurgeTabBarPainter::drawTabButtonText (juce::TabBarButton& button, juce::Graphics& g,
                                            bool, bool)
{
    const auto active = button.isFrontTab();
    auto area = button.getTextArea();
    if (active) area = area.translated (0, -2);

    g.setFont (theme.font ("body", 12.0f, active));
    g.setColour (active ? theme.text : theme.textDim);
    g.drawFittedText (button.getButtonText().trim(), area,
                      juce::Justification::centred, 1);
}

// ---------------------------------------------------------------------------
// SurgeTabbedComponent — обычный TabbedComponent со своим рисователем вкладок
// ---------------------------------------------------------------------------
SurgeTabbedComponent::SurgeTabbedComponent (juce::TabbedButtonBar::Orientation orientation)
    : juce::TabbedComponent (orientation)
{
    theme = ThemeManager::get().getTheme();
    ThemeManager::get().add (this);

    painter.theme = theme;
    getTabbedButtonBar().setLookAndFeel (&painter);

    // Сплошную светлую рамку вокруг содержимого рисует outline TabbedComponent.
    // У блоков рамка 1 px цветом stroke, поэтому контур убираем.
    setOutline (0);
    setIndent (0);
}

SurgeTabbedComponent::~SurgeTabbedComponent()
{
    // Пояс вкладок перестаёт ссылаться на painter ДО удаления painter.
    getTabbedButtonBar().setLookAndFeel (nullptr);
    ThemeManager::get().remove (this);
}

void SurgeTabbedComponent::applyTheme (const Theme& t)
{
    theme = t;
    painter.theme = t;
    repaint();
    getTabbedButtonBar().repaint();
}

void SurgeTabbedComponent::setUseModuleAccents (bool on)
{
    painter.moduleAccents = on;
    getTabbedButtonBar().repaint();
}

void SurgeTabbedComponent::setTabAccentIndex (int tabIndex, int moduleIndex)
{
    if (painter.accents.size() <= tabIndex)
        painter.accents.insertMultiple (painter.accents.size(), -1,
                                        tabIndex - painter.accents.size() + 1);

    painter.accents.set (tabIndex, moduleIndex);
    getTabbedButtonBar().repaint();
}

int SurgeTabbedComponent::getTabAccentIndex (int tabIndex) const
{
    return juce::isPositiveAndBelow (tabIndex, painter.accents.size())
               ? painter.accents[tabIndex] : -1;
}

void SurgeTabbedComponent::paint (juce::Graphics& g)
{
    // Как панели модулей: тёмная подложка и светлая скруглённая кромка.
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (theme.panel);
    g.fillRoundedRectangle (r, 9.0f);
    g.setColour (theme.stroke);
    g.drawRoundedRectangle (r, 9.0f, 1.0f);
    g.setColour (theme.metalHi.withAlpha (0.06f));
    g.drawRoundedRectangle (r.reduced (1.5f), 8.0f, 1.0f);
}
} // namespace surge
