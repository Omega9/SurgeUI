#include <juce_gui_extra/juce_gui_extra.h>
#include <map>
#include <algorithm>
#include <SurgeUI/SurgeLookAndFeel.h>
#include <SurgeUI/ParameterBinder.h>
#include <SurgeUI/AnimatedKnob.h>
#include <SurgeUI/Layout.h>
#include <SurgeUI/StateStore.h>
#include <SurgeUI/PianoKeyboard.h>
#include <SurgeUI/EqCurve.h>
#include <SurgeUI/HarmonicDial.h>
#include <SurgeUI/ModulePanel.h>
#include <SurgeUI/Defaults.h>
#include <SurgeUI/CardOverlay.h>
#include <SurgeUI/AboutCard.h>
#include <SurgeUI/CardManager.h>
#include <SurgeUI/KnobBank.h>
#include <SurgeUI/DiceButton.h>
#include <SurgeUI/ABCompare.h>

// --- dev-only launch flags -------------------------------------------------
// The flags are built ONLY when SURGEUI_DEV_TOOLS is on (a CMake option).
// In a release they do not exist at all: #if code, not a runtime check.
namespace dev
{
#if SURGEUI_DEV_TOOLS
inline juce::StringArray& args()
{
    static juce::StringArray a = juce::JUCEApplication::getInstance() != nullptr
                                     ? juce::JUCEApplication::getInstance()
                                           ->getCommandLineParameterArray()
                                     : juce::StringArray();
    return a;
}
inline bool has (const juce::String& flag)
{
    for (const auto& a : args()) if (a == flag) return true;
    return false;
}
inline juce::String value (const juce::String& flag)
{
    const auto prefix = flag + "=";
    for (const auto& a : args())
        if (a.startsWith (prefix)) return a.substring (prefix.length());
    return {};
}
#else
inline bool has (const juce::String&) noexcept { return false; }
inline juce::String value (const juce::String&) { return {}; }
#endif
}
#include <SurgeUI/SplitButton.h>
#include <SurgeUI/SettingsButton.h>
#include <SurgeUI/Grid.h>
#include <SurgeUI/LayoutStore.h>
#include <SurgeUI/LayoutHtml.h>
#include <SurgeUI/Presets.h>
#include <SurgeUI/PresetBar.h>
#include <SurgeUI/PresetCard.h>
#include <SurgeUI/LayoutModel.h>
#include <SurgeUI/LayoutOverlay.h>
#include <set>
#include <SurgeUI/LayoutDefaults.h>
#include <SurgeUI/SurgeTabbedComponent.h>
#include <SurgeUI/SurgeHeader.h>

using namespace surge;

// ---------------------------------------------------------------------------
// Demo processor: parameters only, no audio.
// ---------------------------------------------------------------------------
class DemoProcessor : public juce::AudioProcessor
{
public:
    DemoProcessor()
        : juce::AudioProcessor (BusesProperties()), apvts (*this, &undo, "PARAMS", create())
    {}

    juce::AudioProcessorValueTreeState::ParameterLayout create()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        const juce::StringArray mods { "Trem", "Pan", "Dop" };
        static const char* names[] = { "Depth", "Rate", "Phase", "Width" };
        for (auto m : mods)
            for (auto n : names)
            {
                if (juce::String (n) == "Rate")
                {
                    // Rate is a real frequency: 0.01..20 Hz, log-scaled
                    juce::NormalisableRange<float> r (0.01f, 20.0f, 0.0f);
                    r.setSkewForCentre (2.0f);
                    l.add (std::make_unique<juce::AudioParameterFloat> (m + n, m + " " + n, r, 2.0f));
                }
                else
                {
                    l.add (std::make_unique<juce::AudioParameterFloat> (m + n, m + " " + n,
                            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 42.0f));
                }
            }
        l.add (std::make_unique<juce::AudioParameterFloat> ("wet", "Wet", 0.0f, 100.0f, 100.0f));
        l.add (std::make_unique<juce::AudioParameterFloat> ("inGain", "Input", -60.0f, 24.0f, -2.0f));
        l.add (std::make_unique<juce::AudioParameterFloat> ("outGain", "Output", -60.0f, 24.0f, 0.0f));
        l.add (std::make_unique<juce::AudioParameterBool> ("sync", "Sync", true));
        l.add (std::make_unique<juce::AudioParameterBool> ("tremOn", "Tremolo On", true));
        l.add (std::make_unique<juce::AudioParameterBool> ("panOn", "Auto-Pan On", true));
        l.add (std::make_unique<juce::AudioParameterBool> ("dopOn", "Doppler On", false));
        l.add (std::make_unique<juce::AudioParameterChoice> ("shape", "Waveform",
                juce::StringArray { "Sine", "Triangle", "Square", "Saw" }, 0));
        return l;
    }

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SurgeUI Demo"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    juce::UndoManager undo { 200 };
    juce::AudioProcessorValueTreeState apvts;
};

// ---------------------------------------------------------------------------
// The demo's plates are CardOverlay subclasses. Wording, framing and click
// handling live in the base class; only the contents are here.
// ---------------------------------------------------------------------------
class HelpCard : public CardOverlay
{
public:
    HelpCard() : CardOverlay ("Help")
    {
        title.setFont (Defaults::cardTitleFont());
        title.setText ("Help", juce::dontSendNotification);
        title.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (title);

        body.setFont (Defaults::cardBodyFont());
        body.setJustificationType (juce::Justification::topLeft);
        body.setText ("Knob: drag up/down; arrows step; PageUp/Down large step; R or double-click resets.\n"
                      "Toggle: click. Combo: click to choose. Slider: drag; double-click resets.\n"
                      "DICE: left click randomises, right click undoes the last roll.\n"
                      "A>B: click A or B to pick a slot, the arrow copies one into the other.\n"
                      "EQ: drag a node; double-click resets gain. Keyboard: click to play, right click marks.\n"
                      "Header title: About. ? : this help.",
                      juce::dontSendNotification);
        body.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (body);
    }

    void applyTheme (const Theme& t) override
    {
        CardOverlay::applyTheme (t);
        title.setColour (juce::Label::textColourId, t.text);
        body.setColour (juce::Label::textColourId, t.text);
    }

protected:
    void layoutContent (juce::Rectangle<int> a) override
    {
        title.setBounds (a.removeFromTop (28));
        a.removeFromTop (6);
        body.setBounds (a);
    }

private:
    juce::Label title, body;
};

// AboutCard now lives in the library (SurgeUI/AboutCard.h): one class for every
// plugin, version and framework are read from the build, and extra
// lines/links/buttons are added through addLine/addLink/addAction. The demo only
// fills in the identity.

// ---------------------------------------------------------------------------
// ThemeSwatchStrip — the theme palette as live swatches, instead of the
// arbitrary ColourSelector spectrum that brought foreign colours into the UI.
// ---------------------------------------------------------------------------
class ThemeSwatchStrip : public juce::Component, public ThemeAware
{
public:
    ThemeSwatchStrip() { ThemeManager::get().add (this); }
    ~ThemeSwatchStrip() override { ThemeManager::get().remove (this); }

    void applyTheme (const Theme& t) override { theme = t; repaint(); }

    void paint (juce::Graphics& g) override
    {
        const juce::Colour swatches[] =
        {
            theme.bg, theme.panel, theme.panelHi, theme.stroke, theme.btn, theme.btnHi,
            theme.metalLo, theme.metalHi, theme.text, theme.textDim,
            theme.trem, theme.pan, theme.dop, theme.warn, theme.ok, theme.info,
        };

        auto area = getLocalBounds().toFloat();
        const int n = (int) (sizeof (swatches) / sizeof (swatches[0]));
        const int cols = 8, rows = 2;
        const float cw = area.getWidth() / (float) cols;
        const float ch = area.getHeight() / (float) rows;

        for (int i = 0; i < n; ++i)
        {
            auto r = juce::Rectangle<float> (cw * (float) (i % cols), ch * (float) (i / cols),
                                             cw, ch).reduced (1.5f);
            g.setColour (swatches[i]);
            g.fillRoundedRectangle (r, 2.0f);
            g.setColour (theme.stroke);
            g.drawRoundedRectangle (r, 2.0f, 1.0f);
        }
    }

private:
    Theme theme = Theme::defaultTheme();
};

// ---------------------------------------------------------------------------
// SettingsCard — a settings window on the same footing as About/Help.
// A plugin adds its own sections here; the demo shows the theme choice.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// ControlsPage — "every element", a page inside Settings.
// Tabs, sliders, a list choice, a text field, a multi-line field, a scrolling
// list, colour, an expanding tree, a search line, menus, indicators and groups.
// It exists to judge how controls look in the current theme.
// ---------------------------------------------------------------------------
class ControlsPage : public juce::Component,
                    private juce::ListBoxModel,
                    public ThemeAware
{
public:
    ~ControlsPage() override { ThemeManager::get().remove (this); }

    ControlsPage()
    {
        ThemeManager::get().add (this);
        ThemeManager::get().add (this);

        tabs = new SurgeTabbedComponent (juce::TabbedButtonBar::TabsAtTop);
        tabs->addTab ("STYLE",  ThemeManager::get().getTheme().panel, stylePage = new juce::Component(), true);
        tabs->addTab ("VALUES", ThemeManager::get().getTheme().panel, valuesPage = new juce::Component(), true);
        tabs->addTab ("CONTROLS", ThemeManager::get().getTheme().panel, controlsPage = new juce::Component(), true);

        // Important: at this point ControlsPage is NOT yet added to the window,
        // so getLookAndFeel() walks the parents, finds no SurgeLookAndFeel and
        // returns the global default LookAndFeel_V4. That is exactly why sliders
        // and progress bars were system blue and a theme change never reached
        // them: they were not drawn by our LookAndFeel. It is set explicitly once
        // the pages have an owner.
        setPageLookAndFeel (nullptr);   // nothing is set before the window is there
        // The module accent on the active tab: brass / steel / copper.
        tabs->setTabAccentIndex (0, 0);
        tabs->setTabAccentIndex (1, 1);
        tabs->setTabAccentIndex (2, 2);
        addAndMakeVisible (tabs);

        // --- Style: colour and choice widgets on the left ---------------
        styleLabel.setText ("Colour", juce::dontSendNotification);
        styleLabel.setFont (Defaults::cardLinkFont());
        styleLabel.setInterceptsMouseClicks (false, false);
        stylePage->addAndMakeVisible (styleLabel);

        // The stock ColourSelector spectrum is a rainbow outside the palette.
        // Instead there is a pair of theme colour samples: a pick button and an output.
        rgbButton = new juce::TextButton ("Pick colour...");
        rgbButton->onClick = [this]
        {
            const auto current = ThemeManager::get().getTheme().trem;
            auto picker = std::make_unique<juce::ColourSelector> (
                juce::ColourSelector::showColourAtTop
                | juce::ColourSelector::showSliders
                | juce::ColourSelector::showColourspace);
            picker->setCurrentColour (current);
            picker->setSize (320, 300);
            juce::DialogWindow::LaunchOptions lo;
            lo.content.setOwned (picker.release());
            lo.dialogTitle = "Colour";
            lo.dialogBackgroundColour = ThemeManager::get().getTheme().panel;
            lo.escapeKeyTriggersCloseButton = true;
            lo.useNativeTitleBar = true;
            lo.resizable = false;
            lo.launchAsync();
        };
        stylePage->addAndMakeVisible (rgbButton);

        // The theme palette: live swatches instead of an arbitrary spectrum.
        paletteStrip = new ThemeSwatchStrip();
        stylePage->addAndMakeVisible (paletteStrip);

        shape = new juce::ComboBox();
        for (int i = 0; i < 6; ++i) shape->addItem ("Shape " + juce::String (i + 1), i + 1);
        shape->setSelectedId (1, juce::dontSendNotification);
        shape->setTooltip ("Combo box: closed and open states");
        stylePage->addAndMakeVisible (shape);

        choice = new juce::ComboBox();
        choice->addItem ("Radio style", 1);
        choice->addItem ("Root menu", 2);
        choice->setSelectedId (1, juce::dontSendNotification);
        stylePage->addAndMakeVisible (choice);

        // --- Values: sliders, text, lists -------------------------------
        auto makeSlider = [this] (double lo, double hi, double v, juce::String suffix)
        {
            auto* s = new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
            s->setRange (lo, hi);
            s->setValue (v);
            s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 18);
            s->setTextValueSuffix (suffix);
            valuesPage->addAndMakeVisible (s);
            return s;
        };
        linSlider = makeSlider (0.0, 100.0, 42.0, " %");
        freqSlider = makeSlider (20.0, 20000.0, 1000.0, " Hz");
        freqSlider->setSkewFactorFromMidPoint (1000.0);

        // A vertically oriented linear slider shows the same theme colours.
        vert = new juce::Slider (juce::Slider::LinearVertical, juce::Slider::TextBoxBelow);
        vert->setRange (0.0, 100.0);
        vert->setValue (65.0);
        valuesPage->addAndMakeVisible (vert);

        textOne = new juce::TextEditor();
        textOne->setComponentID ("values.text.one");
        textOne->setText ("C2  0 4 7", juce::dontSendNotification);
        textOne->setTooltip ("Single-line text field");
        valuesPage->addAndMakeVisible (textOne);

        textMulti = new juce::TextEditor();
        textMulti->setComponentID ("values.text.multi");
        textMulti->setMultiLine (true);
        textMulti->setReturnKeyStartsNewLine (true);
        textMulti->setText ("Line one\nLine two\nLine three");
        valuesPage->addAndMakeVisible (textMulti);

        list = new juce::ListBox ("slots", static_cast<juce::ListBoxModel*> (this));
        list->setColour (juce::ListBox::backgroundColourId, ThemeManager::get().getTheme().glass);
        list->setRowHeight (18);
        list->updateContent();
        valuesPage->addAndMakeVisible (list);

        search = new juce::TextEditor();
        search->setComponentID ("values.text.search");
        search->setTextToShowWhenEmpty ("Search...", ThemeManager::get().getTheme().textDim);
        valuesPage->addAndMakeVisible (search);

        // Radio buttons and check boxes sit under the sliders.
        for (int i = 0; i < 3; ++i)
        {
            auto* r = new juce::ToggleButton ("Radio " + juce::String (i + 1));
            r->setRadioGroupId (7);
            r->setToggleState (i == 0, juce::dontSendNotification);
            valuesPage->addAndMakeVisible (r);
            radios[(size_t) i] = r;
        }
        for (int i = 0; i < 2; ++i)
        {
            auto* c = new juce::ToggleButton ("Option " + juce::String (i + 1));
            c->setToggleState (i == 0, juce::dontSendNotification);
            valuesPage->addAndMakeVisible (c);
            checks[(size_t) i] = c;
        }

        progress = new juce::ProgressBar (progressValue);
        valuesPage->addAndMakeVisible (progress);

        applyTheme (ThemeManager::get().getTheme());
    }

    void applyTheme (const Theme& t) override
    {
        theme = t;
        if (tabs != nullptr) tabs->juce::TabbedComponent::setColour (juce::TabbedComponent::backgroundColourId, t.panel);

        // Colours were set once at construction from the theme of that moment:
        // after a switch the list stayed dark and its text grey.
        if (list != nullptr)
        {
            list->setColour (juce::ListBox::backgroundColourId, t.glass);
            list->setColour (juce::ListBox::textColourId, t.text);
            list->setColour (juce::ListBox::outlineColourId, t.stroke);
        }
        if (search != nullptr && search->getText().isEmpty())
            search->setTextToShowWhenEmpty ("Search...", t.textDim);
        if (textOne != nullptr)  textOne->setColour (juce::TextEditor::textColourId, t.text);
        if (textMulti != nullptr) textMulti->setColour (juce::TextEditor::textColourId, t.text);

        repaint();
    }

    /** Dev flag --tab: 0 STYLE, 1 VALUES, 2 CONTROLS. */
    void selectTabIndex (int i)
    {
        if (tabs != nullptr) tabs->setCurrentTabIndex (juce::jlimit (0, 2, i));
    }

    /** Gives the tab pages the window's LookAndFeel. Called by the editor after
        addAndMakeVisible(controlsPanel), once a parent exists. */
    void setPageLookAndFeel (juce::LookAndFeel* lf)
    {
        if (stylePage)    stylePage->setLookAndFeel (lf);
        if (valuesPage)   valuesPage->setLookAndFeel (lf);
        if (controlsPage) controlsPage->setLookAndFeel (lf);
        repaint();
    }

    void resized() override
    {
        auto a = getLocalBounds();
        tabs->setBounds (a);

        if (stylePage != nullptr)
        {
            // STYLE shows little, so there is no reason to keep it tall: the
            // contents run in two columns and take the top of the page.
            auto p = stylePage->getLocalBounds().reduced (12);
            styleLabel.setBounds (p.removeFromTop (18));
            p.removeFromTop (4);
            paletteStrip->setBounds (p.removeFromTop (44));
            p.removeFromTop (10);

            const int colW = juce::jmin (260, (p.getWidth() - 16) / 2);
            auto left  = p.removeFromLeft (colW);
            p.removeFromLeft (16);
            auto right = p.removeFromLeft (colW);

            rgbButton->setBounds (left.removeFromTop (26));
            shape->setBounds   (right.removeFromTop (26));
            left.removeFromTop (8);
            right.removeFromTop (8);
            choice->setBounds  (right.removeFromTop (26));
        }

        if (valuesPage != nullptr)
        {
            auto p = valuesPage->getLocalBounds().reduced (12);
            const int half = (p.getWidth() - 12) / 2;
            auto left = p.removeFromLeft (half);
            p.removeFromLeft (12);
            auto right = p;

            linSlider->setBounds (left.removeFromTop (24));
            left.removeFromTop (8);
            freqSlider->setBounds (left.removeFromTop (24));
            left.removeFromTop (8);
            textOne->setBounds (left.removeFromTop (26));
            left.removeFromTop (8);
            search->setBounds (left.removeFromTop (26));
            left.removeFromTop (8);
            textMulti->setBounds (left);
            vert->setBounds (right.removeFromLeft (36));
            right.removeFromLeft (10);
            auto row = right.removeFromTop (22);
            for (auto* r : radios) { r->setBounds (row.removeFromLeft (90)); }
            right.removeFromTop (6);
            auto row2 = right.removeFromTop (22);
            for (auto* c : checks) { c->setBounds (row2.removeFromLeft (90)); }
            right.removeFromTop (8);
            progress->setBounds (right.removeFromTop (18));
            right.removeFromTop (8);
            list->setBounds (right);
        }
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (theme.panel);
    }

    int getNumRows() override { return 24; }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        g.setColour (selected ? theme.trem.withAlpha (0.25f) : juce::Colours::transparentBlack);
        g.fillRect (0, 0, w, h);
        g.setColour (selected ? theme.text : theme.textDim);
        g.setFont (11.0f);
        g.drawText ("C" + juce::String (2 + row / 12) + "  slot " + juce::String (row + 1)
                        + "    0 4 7 11",
                    6, 0, w - 12, h, juce::Justification::centredLeft, false);
    }

private:
    Theme theme = Theme::defaultTheme();
    SurgeTabbedComponent* tabs = nullptr;
    juce::Component* stylePage = nullptr;
    juce::Component* valuesPage = nullptr;
    juce::Component* controlsPage = nullptr;
    juce::Label styleLabel;
    juce::TextButton* rgbButton = nullptr;
    ThemeSwatchStrip* paletteStrip = nullptr;
    juce::ComboBox* shape = nullptr;
    juce::ComboBox* choice = nullptr;
    juce::Slider* linSlider = nullptr;
    juce::Slider* freqSlider = nullptr;
    juce::Slider* vert = nullptr;
    juce::TextEditor* textOne = nullptr;
    juce::TextEditor* textMulti = nullptr;
    juce::ListBox* list = nullptr;
    juce::TextEditor* search = nullptr;
    std::array<juce::ToggleButton*, 3> radios {};
    std::array<juce::ToggleButton*, 2> checks {};
    double progressValue = 0.55;
    juce::ProgressBar* progress = nullptr;
};

class SettingsCard : public CardOverlay
{
public:
    /** Rebuilds the theme list. Called on every open: a theme may have appeared
        on disk after the start. */
    void refreshThemeList() { rebuildThemeList(); }

    SettingsCard() : CardOverlay ("Settings")
    {
        title.setName ("card.Settings.title");
        title.setFont (Defaults::cardTitleFont());
        title.setText ("Settings", juce::dontSendNotification);
        title.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (title);

        themeLabel.setName ("card.Settings.themeLabel");
        themeLabel.setText ("Theme", juce::dontSendNotification);
        themeLabel.setFont (Defaults::cardLinkFont());
        themeLabel.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (themeLabel);

        themeBox = new juce::ComboBox();
        themeBox->setName ("card.Settings.themeBox");
        addAndMakeVisible (themeBox);
        rebuildThemeList();
        // The theme is taken by the ITEM INDEX, not getSelectedItemIndex():
        // after the first switch onChange went silent because the index was
        // computed from a list that had already been cleared and rebuilt.
        themeBox->onChange = [this]
        {
            const auto id = themeBox->getSelectedId();
            juce::Logger::writeToLog ("theme pick: id=" + juce::String (id)
                                      + " text=" + themeBox->getText());
            if (id <= 0) return;

            const auto& all = ThemeManager::get().getThemes();
            const auto index = id - 1;   // itemId = index + 1
            if (index < 0 || index >= all.size()) return;

            const auto chosen = all[index].name;
            juce::Logger::writeToLog ("theme -> " + chosen);
            ThemeManager::get().setThemeByName (chosen);

            // Repaint everything: some controls cache their colours.
            if (auto* top = getTopLevelComponent())
            {
                top->sendLookAndFeelChange();
                top->repaint();
            }
            repaint();
        };

        layoutLabel.setName ("card.Settings.layoutLabel");
        layoutLabel.setText ("Layout editor", juce::dontSendNotification);
        layoutLabel.setFont (Defaults::cardLinkFont());
        layoutLabel.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (layoutLabel);

        // A switch, not a text row: the caption sat to the right of a long
        // bar and stretched it across the card. 36x18 is the same switch the
        // module panels use, only smaller.
        layoutSwitch = new juce::ToggleButton();
        layoutSwitch->setName ("card.Settings.layoutSwitch");
        layoutSwitch->setButtonText ({});
        // ToggleButton would flip its own state first; the editor owns the
        // real mode and mirrors it back, so the switch shows what is true.
        layoutSwitch->setClickingTogglesState (false);
        layoutSwitch->onClick = [this] { if (onLayoutSwitch) onLayoutSwitch(); };
        layoutSwitch->setTooltip ("Layout editor: a click here works everywhere. "
                                  "The keyboard shortcut (Ctrl+Shift+E) only works when "
                                  "layout.json sits next to the app or plugin.");
        addAndMakeVisible (layoutSwitch);

        layoutHint.setName ("card.Settings.layoutHint");
        layoutHint.setText ("Ctrl+Shift+E toggles the editor too, but only while layout.json "
                            "is next to the program.",
                            juce::dontSendNotification);
        layoutHint.setFont (Defaults::cardBodyFont());
        layoutHint.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (layoutHint);

        hint.setName ("card.Settings.hint");
        hint.setText ("Settings are the template for every plugin: theme lives here.",
                      juce::dontSendNotification);
        hint.setFont (Defaults::cardBodyFont());
        hint.setColour (juce::Label::textColourId, Theme::defaultTheme().textDim);
        hint.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (hint);
    }

    /** The theme list is gathered from directories: default plus everything
        found in themesRoot(). Order and names follow the disk. */
    void rebuildThemeList()
    {
        const auto current = ThemeManager::get().getTheme().name;
        themeBox->clear (juce::dontSendNotification);

        // Re-read the directories: a theme may have appeared or changed.
        ThemeManager::get().rescan();
        const auto& all = ThemeManager::get().getThemes();
        {
            juce::String dbg = "theme list: " + juce::String (all.size()) + " =";
            for (const auto& t : all) dbg << " [" << t.name << "]";
            juce::Logger::writeToLog (dbg);
        }
        for (int i = 0; i < all.size(); ++i)
        {
            themeBox->addItem (all[i].name, i + 1);
            if (all[i].name == current)
                themeBox->setSelectedId (i + 1, juce::dontSendNotification);
        }
    }

    void applyTheme (const Theme& t) override
    {
        CardOverlay::applyTheme (t);
        title.setColour (juce::Label::textColourId, t.text);
        themeLabel.setColour (juce::Label::textColourId, t.text);
        layoutLabel.setColour (juce::Label::textColourId, t.text);
        layoutHint.setColour (juce::Label::textColourId, t.textDim);
        layoutSwitch->setColour (juce::ToggleButton::textColourId, t.text);
    }

protected:
    void layoutContent (juce::Rectangle<int> a) override
    {
        title.setBounds (a.removeFromTop (36));
        a.removeFromTop (10);
        auto row = a.removeFromTop (28);
        themeLabel.setBounds (row.removeFromLeft (80));
        themeBox->setBounds (row.removeFromLeft (220));
        a.removeFromTop (12);
        auto lrow = a.removeFromTop (24);
        layoutLabel.setBounds (lrow.removeFromLeft (80));
        layoutSwitch->setBounds (lrow.removeFromLeft (36).withSizeKeepingCentre (36, 18));
        a.removeFromTop (4);
        layoutHint.setBounds (a.removeFromTop (32));
        a.removeFromTop (10);
        hint.setBounds (a.removeFromTop (22));
        a.removeFromTop (8);
    }

public:
    /** Set by the editor; a click here toggles the layout editor. */
    std::function<void()> onLayoutToggle;
    /** Opens the controls page, where every widget is shown in the theme. */
    std::function<void()> onShowControls;
    /** Called when the layout switch is clicked. */
    std::function<void()> onLayoutSwitch;
    void mirrorLayoutState (bool on)
    {
        if (layoutSwitch != nullptr && layoutSwitch->getToggleState() != on)
            layoutSwitch->setToggleState (on, juce::dontSendNotification);
    }

    /** A build shipped without layout.json keeps the switch but tells the
        user why it does nothing. */
    void setLayoutAllowed (bool allowed)
    {
        layoutAllowed = allowed;
        if (layoutSwitch != nullptr) layoutSwitch->setEnabled (true);
        if (! allowed)
            layoutHint.setText ("No layout.json next to the program: "
                                "the editor starts after the file is exported.",
                                juce::dontSendNotification);
    }

private:
    juce::Label title, themeLabel, hint, layoutLabel, layoutHint;
    juce::ComboBox* themeBox = nullptr;
    juce::ToggleButton* layoutSwitch = nullptr;
    bool layoutAllowed = true;
    /** Set by the editor; the switch calls it so the editor decides. */
};

// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// LayoutOverlay — a transparent layer over the editor. In layout mode it takes
// ALL mouse input, paints the grid, moves and resizes any registered element
// with Grid::cell quantisation, and hands out json on Export. The editor only
// toggles the layer and passes the list.
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// ModuleList — a sample list inside a block: a few slot rows, selection from
// the theme. Each block owns its live model.
// ---------------------------------------------------------------------------
class ModuleList : public juce::ListBoxModel
{
public:
    explicit ModuleList (int moduleId) : id (moduleId) {}
    int getNumRows() override { return 4; }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        const auto& t = ThemeManager::get().getTheme();
        g.setColour (selected ? t.accentFor (id).withAlpha (0.28f) : juce::Colours::transparentBlack);
        g.fillRect (0, 0, w, h);
        g.setColour (selected ? t.text : t.textDim);
        g.setFont (10.0f);
        g.drawText ("slot " + juce::String (row + 1), 6, 0, w - 12, h,
                    juce::Justification::centredLeft, false);
    }
private:
    int id;
};

// ---------------------------------------------------------------------------
// Demo editor
// ---------------------------------------------------------------------------
/** Header strings. One place for every window and plugin on this library. */
static constexpr const char* kAppTitle = "SurgeUI";
static constexpr const char* kAppSubtitle = "Demo application";

class DemoEditor : public juce::AudioProcessorEditor,
                   private juce::Timer,
                   private ThemeAware
{
public:
    explicit DemoEditor (DemoProcessor& p)
        : juce::AudioProcessorEditor (&p), proc (p), lnf()
    {
        setLookAndFeel (&lnf);
        ThemeManager::get().add (this);

        // Settings: the gear opens the SettingsCard window, like About/Help.
        settingsButton = new SettingsButton(); addAndMakeVisible (settingsButton);
        settingsButton->onClick = [this]
        {
            // Ctrl+click on the gear writes the HTML mockup straight from the
            // live layout, so the same designer page exists for every plugin
            // built on SurgeUI without per-plugin code.
            if (juce::ModifierKeys::getCurrentModifiers().isCtrlDown())
            { exportHtmlMockup(); return; }
            toggleSettings();
        };
        settingsCard = new SettingsCard(); addChildComponent (settingsCard);
        cards.add (*settingsCard);

        // The panel with every control is part of the main window, not a plate.
        controlsPanel = new ControlsPage();
        addAndMakeVisible (controlsPanel);
        // Now the panel has a parent, and the parent has the window's
        // SurgeLookAndFeel. Only now can the tab pages be moved onto it: before,
        // getLookAndFeel() walked an empty chain and returned the default
        // LookAndFeel_V4, which is why sliders and progress bars were system-drawn.
        controlsPanel->setPageLookAndFeel (&lnf);

        helpButton = new juce::TextButton ("?"); addAndMakeVisible (helpButton);
        helpButton->setTooltip ("Help: gestures and controls");
        helpButton->onClick = [this] { toggleHelp(); };
        // The ? button is raised above the title so a click on it does not also
        // land in titleArea and close the plate it has just opened.
        helpButton->setAlwaysOnTop (false);
        // Identity is the only thing the demo fills in. Version and framework
        // come from the build, extensions through the API.
        surge::AboutCard::Info aboutInfo;
        aboutInfo.name        = "SurgeUI";
        aboutInfo.tagline     = "A shared UI library for SurgeUI plugins.";
        aboutInfo.author      = "Eoin Gairleog aka Omega9";
        aboutInfo.website     = "https://omega9.web.app";
        aboutInfo.websiteLabel = "omega9.web.app";

        // Presets are created before the plates: the strip sits in the header and
        // survives cards opening and closing.
        presets = std::make_unique<surge::PresetManager> (proc.apvts, "SurgeUIDemo");
        {
            std::vector<surge::PresetTemplate> factory;
            factory.push_back ({ "Init", {} });
            factory.push_back ({ "Slow Sweep", { { "TremRate", 0.3f }, { "TremDepth", 70.0f } } });
            factory.push_back ({ "Fast Chop",  { { "TremRate", 8.0f }, { "TremDepth", 90.0f } } });
            factory.push_back ({ "Wide Pan",   { { "PanDepth", 85.0f }, { "PanRate", 0.5f } } });
            presets->setFactoryPresets (factory);
        }
        presetBar = std::make_unique<surge::PresetBar> (*presets);
        presetBar->setShowSaveExport (false);
        addAndMakeVisible (*presetBar);

        // A click on the NAME opens the plate that holds save and export. The
        // list itself opens only from the combo box arrow — the same as in
        // Autophony, otherwise "clicked the name, nothing happened" returns.
        presetBar->onNameClicked = [this] { showPresetCard(); };

        presetCard = std::make_unique<surge::PresetCard> (*presets);
        addChildComponent (*presetCard);

        // Register it with the plate manager and hide it AT ONCE:
        // addChildComponent leaves a component visible, and the card hung over
        // the window from launch.
        cards.add (*presetCard);
        presetCard->setVisible (false);
        cards.addOpener (*presetBar);

        presetCard->onClose = [this] { hidePresetCard(); };
        presetCard->onPresetChosen = [this] (int)
        {
            hidePresetCard();
            if (presetBar != nullptr) presetBar->refresh();
        };
        presetCard->onSaveRequested = [this]
        {
            hidePresetCard();
            if (presetBar != nullptr) presetBar->refresh();
        };

        aboutCard = new AboutCard (aboutInfo);
        // Field colour diagnostics (temporary).
        if (dev::has ("--color-debug"))
            juce::Timer::callAfterDelay (900, [safe = juce::Component::SafePointer<DemoEditor> (this)]
            {
                if (safe == nullptr) return;
                auto* te = safe->findTextEditor();
                if (te == nullptr) { juce::Logger::writeToLog ("te: none"); return; }
                juce::Logger::writeToLog ("te sameLnf=" + juce::String ((&te->getLookAndFeel() == &safe->getLookAndFeel()) ? "yes" : "no")
                    + " bg=" + te->findColour (juce::TextEditor::backgroundColourId).toDisplayString (true)
                    + " text=" + te->findColour (juce::TextEditor::textColourId).toDisplayString (true)
                    + " outline=" + te->findColour (juce::TextEditor::outlineColourId).toDisplayString (true)
                    + " hl=" + te->findColour (juce::TextEditor::highlightColourId).toDisplayString (true));
            });

        // Dev flag --theme=Clinical picks the theme at start.
        if (const auto themeName = dev::value ("--theme"); themeName.isNotEmpty())
            juce::Timer::callAfterDelay (600, [themeName]
            {
                ThemeManager::get().setThemeByName (themeName);
            });

        // Dev flag --show-settings opens the settings at start.
        if (dev::has ("--show-settings"))
            juce::Timer::callAfterDelay (700, [safe = juce::Component::SafePointer<DemoEditor> (this)]
            {
                if (safe != nullptr) safe->showSettings();
            });

        // Dev flag --tab=values|style|controls picks the tab.
        if (const auto tab = dev::value ("--tab"); tab.isNotEmpty())
            juce::Timer::callAfterDelay (800, [safe = juce::Component::SafePointer<DemoEditor> (this), tab]
            {
                if (safe == nullptr || safe->controlsPanel == nullptr) return;
                const int idx = tab.equalsIgnoreCase ("values") ? 1
                              : tab.equalsIgnoreCase ("controls") ? 2 : 0;
                safe->controlsPanel->selectTabIndex (idx);
            });

        // Dev flag --show-about opens the plate at start.
        if (dev::has ("--show-about"))
            juce::Timer::callAfterDelay (700, [safe = juce::Component::SafePointer<DemoEditor> (this)]
            {
                if (safe != nullptr) safe->showAbout();
            });
        addChildComponent (aboutCard);
        cards.add (*aboutCard);

        // The gear opens its own card: a press on it must not count as
        // "outside", otherwise the click closed the card and reopened it.
        cards.addOpener (*settingsButton);
        if (helpButton != nullptr) cards.addOpener (*helpButton);

        // One place to reset the highlight: the gear glows while its plate is
        // open and goes dark on any close — Esc and outside clicks included.
        cards.onVisibilityChanged = [this] (bool anyOpen)
        {
            if (settingsButton != nullptr)
                settingsButton->setCardOpen (anyOpen && settingsCard != nullptr
                                             && settingsCard->isVisible());
        };
        tooltip = new juce::TooltipWindow (this, 600);

        static const juce::StringArray kLabels { "DEPTH", "RATE", "PHASE", "WIDTH" };

        // three module panels with four knobs each + a toggle + combo on first
        for (int m = 0; m < 3; ++m)
        {
            auto& g = modules[(size_t) m];
            for (int k = 0; k < 4; ++k)
            {
                auto* knob = g.knobs[k] = new AnimatedKnob();
                // One knob bank: the timer, the layout and the export read this
                // list, so a knob cannot be added in one place and forgotten in
                // the other two.
                knobs.adopt (*knob, juce::StringArray { "Depth", "Rate", "Phase", "Width" }[k]
                                       + "." + juce::String (m));
                knob->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                knob->setName (juce::StringArray { "Depth", "Rate", "Phase", "Width" }[k]);
                auto* lbl = g.labels[k] = new juce::Label();
                lbl->setFont (juce::Font (juce::FontOptions (10.0f)));
                lbl->setJustificationType (juce::Justification::centred);
                lbl->setText (kLabels[k], juce::dontSendNotification);
                lbl->setColour (juce::Label::textColourId, theme.textDim);
            }
            const juce::String title = juce::StringArray { "TREMOLO", "AUTO-PAN", "DOPPLER" }[m];
            auto* panel = g.panel = new ModulePanel (title, theme.accentFor (m));
            addAndMakeVisible (panel);
            for (int k = 0; k < 4; ++k)
            {
                panel->addAndMakeVisible (g.knobs[k]);
                panel->addAndMakeVisible (g.labels[k]);
            }
            g.onSwitch = &panel->getToggleButton();
            auto* combo = g.shape = new juce::ComboBox();
            // the items are added only by ParameterBinder::attach(ComboBox, items)
            panel->addAndMakeVisible (combo);

            // The string list and the horizontal slider are sample controls
            // inside a block, for the "every element" page and the gallery.
            auto* lst = g.list = new juce::ListBox();
            g.listModel = new ModuleList (m);
            lst->setModel (g.listModel);
            lst->setRowHeight (16);
            lst->setColour (juce::ListBox::backgroundColourId, ThemeManager::get().getTheme().glass);
            lst->setColour (juce::ListBox::outlineColourId, ThemeManager::get().getTheme().stroke);
            panel->addAndMakeVisible (lst);
            auto* ls = g.levelSlider = new juce::Slider (juce::Slider::LinearHorizontal,
                                                          juce::Slider::NoTextBox);
            ls->setRange (0.0, 1.0);
            ls->setValue (0.35);
            panel->addAndMakeVisible (ls);
        }

        // piano keyboard + EQ
        keyboard = new PianoKeyboard();
        keyboard->setVisibleKeys (36);
        keyboard->setLowestKey (36);
        keyboard->setTooltip ("Click to play, right-click to mark an F-key, drag to glide; left/right arrows shift octave");
        keyboard->isMarked = [this] (int n) { return markedKeys[(size_t) n]; };
        keyboard->onNotePlayed = [this] (int n, bool on)
        {
            if (on) heldNotes.setBit (n); else heldNotes.clearBit (n);
            repaint();
        };
        keyboard->onKeyMarked = [this] (int n)
        {
            markedKeys[(size_t) n] = ! markedKeys[(size_t) n];
        };
        addAndMakeVisible (keyboard);

        eq = new EqCurve();
        eq->setRange (20.0f, 20000.0f, 18.0f);
        eq->setTooltip ("Drag a node to move it; double-click resets gain");
        addAndMakeVisible (eq);

        addAndMakeVisible (eqLabel = new juce::Label ({}, "EQ"));
        eqLabel->setFont (juce::Font (juce::FontOptions (10.0f)));

        // The feedback harmonic choice: a receiver scale with four states.
        // The demo cycles the states from a button, so nothing leaks into a plugin.
        dial = new HarmonicDial();
        dial->setNumHarmonics (8);
        dial->setHarmonic (3, juce::dontSendNotification);
        dial->setFundamental (98.0);          // G2, as on a clean guitar
        dial->setTooltip ("Click, drag or scroll to pick the harmonic; right-click passes the drag through");

        // Dev flag --dial-state=frozen|off|sing|idle sets the scale state so the
        // pause marker can be checked in a screenshot. No such flag in a release.
        {
            const auto st = dev::value ("--dial-state");
            if (st == "frozen")      dial->setState (HarmonicDial::State::Frozen);
            else if (st == "off")    dial->setState (HarmonicDial::State::Off);
            else if (st == "sing")   dial->setState (HarmonicDial::State::Sing);
            else if (st == "idle")   dial->setState (HarmonicDial::State::Idle);
        }
        addAndMakeVisible (dial);
        dialButton = new juce::TextButton ("STATE");
        dialButton->setTooltip ("Cycle Off / Idle / Sing / Frozen");
        dialButton->onClick = [this]
        {
            const int next = (int) dial->getState() + 1;
            dial->setState ((HarmonicDial::State) (next % 4));
        };
        addAndMakeVisible (dialButton);
        addAndMakeVisible (dialLabel = new juce::Label ({}, "DIAL"));
        dialLabel->setFont (juce::Font (juce::FontOptions (10.0f)));
        addAndMakeVisible (kbLabel = new juce::Label ({}, "KEYBOARD"));
        kbLabel->setFont (juce::Font (juce::FontOptions (10.0f)));

        // bottom row
        for (auto*& s : sliders)
        {
            s = new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
            addAndMakeVisible (s);
        }
        syncSwitch = new juce::ToggleButton ("SYNC"); addAndMakeVisible (syncSwitch);
        syncSwitch->setTitle ("Sync to host tempo");
        // Header: symbols instead of captions — ↺ (U+21BA), ↶ (U+21B6), ↷ (U+21B7).
        // Unicode code points rather than literals: the source stays pure ASCII.
        resetButton = new juce::TextButton (juce::CharPointer_UTF8 ("\xe2\x86\xba"));
        resetButton->setTitle ("Reset all parameters");
        resetButton->setTooltip ("Reset all parameters to their defaults"); addAndMakeVisible (resetButton);
        resetButton->onClick = [this] { resetAll(); updateUndoState(); };
        // The usual undo/redo icons: a curved arrow over an arc (↶ / ↷), not
        // straight arrows that read as "left / right". UNDO and REDO are one
        // plate with two halves. The component sets the order: the left half is
        // always UNDO, the right always REDO. They used to be two buttons, and a
        // right-to-left layout put them in reverse on every header recompute.
        undoRedo = new SplitButton (juce::CharPointer_UTF8 ("\xe2\x86\xb6"),
                                    juce::CharPointer_UTF8 ("\xe2\x86\xb7"));
        undoRedo->setTitle ("Undo / Redo");
        undoRedo->setTooltip ("Left half: undo the last change. Right half: redo it.");
        addAndMakeVisible (undoRedo);
        undoRedo->onLeft  = [this] { proc.undo.undo(); refreshAll(); updateUndoState(); };
        undoRedo->onRight = [this] { proc.undo.redo(); refreshAll(); updateUndoState(); };
        abButton = new ABCompare(); addAndMakeVisible (abButton);
        abButton->onSelect = [this] (int slot)
        {
            selectSlot (slot);
            abButton->setTooltip (slot == 0 ? "Slot A is active. The arrow copies A into B"
                                            : "Slot B is active. The arrow copies B into A");
        };
        abButton->onCopy   = [this]
        {
            copyActiveToOther();
            abButton->setTooltip (activeSlot == 0 ? "Slot A is active. The arrow copies A into B"
                                                  : "Slot B is active. The arrow copies B into A");
        };
        abButton->setTooltip ("A>B: click A or B to pick a slot; the arrow copies the active slot into the other one");
        randomButton = new DiceButton(); addAndMakeVisible (randomButton);

        // Dev flags to check actions without a mouse:
        //   --ab-slot=A|B  — pick a slot
        //   --ab-copy      — press the copy arrow (the same as a click)
        if (dev::value ("--ab-slot") == "B" || dev::has ("--ab-copy"))
            juce::Timer::callAfterDelay (600, [safe = juce::Component::SafePointer<DemoEditor> (this)]
            {
                if (safe == nullptr) return;
                if (dev::value ("--ab-slot") == "B") safe->selectSlot (1);
            });
        if (dev::has ("--ab-copy"))
            juce::Timer::callAfterDelay (900, [safe = juce::Component::SafePointer<DemoEditor> (this)]
            {
                if (safe == nullptr) return;
                if (safe->abButton->onCopy) safe->abButton->onCopy();
                juce::Logger::writeToLog ("ab-copy: active="
                                          + juce::String (safe->abButton->getActive()));
            });
        randomButton->onClick = [this] { randomize(); };

        // Header packing check: an environment variable hides DICE and AB while
        // the button code stays working. SurgeUI plugins with a different button
        // set would hide them the same way — the component exists, the header
        // does not show it.
        //   dice       — hide DICE only
        //   ab         — hide AB only
        //   both / 1   — hide both (the previous behaviour)
        //   0 / empty  — the full header
        const auto headerVariant = dev::value ("--header-minimal");
        const bool hideDice = headerVariant == "1" || headerVariant == "both" || headerVariant == "dice";
        const bool hideAb   = headerVariant == "1" || headerVariant == "both" || headerVariant == "ab";

        if (hideDice) randomButton->setVisible (false);
        if (hideAb)   abButton->setVisible (false);

        if (hideDice || hideAb)
            juce::Logger::writeToLog ("header minimal: "
                                      + juce::String (hideDice ? "dice " : "")
                                      + juce::String (hideAb ? "ab " : "")
                                      + "hidden");
        randomButton->onCancel = [this] { cancelDice(); };


        // bindings
        static const char* ids[] = { "Depth", "Rate", "Phase", "Width" };
        static const char* mods[] = { "Trem", "Pan", "Dop" };
        for (int m = 0; m < 3; ++m)
        {
            auto& g = modules[(size_t) m];
            for (int k = 0; k < 4; ++k)
            {
                auto* b = new ParameterBinder (proc.apvts, juce::String (mods[m]) + ids[k]);
                b->attach (*g.knobs[k], k == 1 ? ValueFormat::hertz() : ValueFormat::percent());
                binders.add (b);
                // The caption under a knob is the parameter name; the tooltip shows the value.
                auto* kk = g.knobs[k];
                auto* bptr = b;
                b->onValueChanged = [kk, bptr] (double v)
                {
                    kk->setTooltip (bptr->getFormat().format (v));
                };
            }
            auto* sb = new ParameterBinder (proc.apvts, juce::String (mods[m]) + "On");
            sb->attach (*g.onSwitch);
            binders.add (sb);
            // As in TrePan: the attachment owns the gestures, the panel only
            // repaints the strip when the parameter state changes.
            auto* panelPtr = g.panel;
            g.panel->onEnabledChanged = [panelPtr] (bool) { panelPtr->repaint(); };
            auto* cb = new ParameterBinder (proc.apvts, "shape");
            cb->attach (*g.shape, { "Sine", "Triangle", "Square", "Saw" });
            binders.add (cb);
        }
        auto add = [this] (const char* id, juce::Slider* s, ValueFormat f)
        {
            auto* b = new ParameterBinder (proc.apvts, id);
            b->attach (*s, f);
            binders.add (b);
        };
        add ("wet", sliders[0], ValueFormat::percent());
        add ("inGain", sliders[1], ValueFormat::decibels());
        add ("outGain", sliders[2], ValueFormat::decibels());
        auto* ss = new ParameterBinder (proc.apvts, "sync");
        ss->attach (*syncSwitch);
        binders.add (ss);

        slots[0] = proc.apvts.copyState();
        slots[1] = slots[0].createCopy();
        abButton->setActive (0);

        overlay = std::make_unique<LayoutOverlay>();
        addChildComponent (*overlay);
        overlay->getItems = [this] { return layoutItems(); };
        overlay->onMove = [this] (const juce::String& n, juce::Rectangle<int> r, juce::Rectangle<int> start)
        { moveLayoutItem (n, r, start); };
        overlay->onExport = [this] { exportLayout(); };
        overlay->onPack   = [this] { packHeader(); };
        overlay->onSwapLayout = [this] { swapAlternateLayout(); };
        overlay->onClose = [this] { if (layoutMode) toggleLayoutMode(); };
        overlay->onHover = [this] (juce::Point<int> p)
        {
            lastMouse = p;
            if (overlay) overlay->repaint();
        };
        overlay->setBounds (getLocalBounds());

        // Compiled defaults first, then layout.json if it is next to the app.
        // The file wins for every item it names; the rest stays default.
        initialLayoutSize = { LayoutDefaults::baseWidth, LayoutDefaults::baseHeight };
        if (auto f = LayoutStore::findExisting ("layout.json", "SurgeUIDemo"); f.existsAsFile())
        {
            layout.setFile (f);
            layoutFileLoaded = layout.load();
            // Every node of the file goes into the model. Children are written
            // after parents: the model clips a child by a parent not yet added.
            for (int pass = 0; pass < 2; ++pass)
                for (const auto& it : layout.items())
                {
                    const bool isChild = it.name.containsChar ('.');
                    if (isChild != (pass == 1)) continue;
                    LayoutNode n;
                    n.name = it.name;
                    n.parent = isChild ? it.name.upToLastOccurrenceOf (".", false, false)
                                       : juce::String();
                    n.rect = { Grid::px (it.cells.getX()), Grid::px (it.cells.getY()),
                               Grid::px (it.cells.getWidth()), Grid::px (it.cells.getHeight()) };
                    model.set (n);
                }

            // A file with a header only (or no blocks at all) does not describe
            // the window: then only the header is visible while the stage,
            // panels, EQ and the keyboard are never created. Such a file is
            // ignored and the default layout is built.
            if (! model.has ("panel.0") || ! model.has ("stage"))
            {
                juce::Logger::writeToLog ("layout.json incomplete (no stage/panels): using defaults");
                layoutFileLoaded = false;
                model.clear();
            }

            // The title is always in the model. A file from an older version may
            // not contain it, and titleArea stayed zero: paint() draws into 0x0
            // and the title "disappears".
            if (! model.has ("title"))
                putNode ("title", Defaults::titleArea(), {}, 4, 4);

            // A file may hold blocks only (older versions): then the panel's
            // contents are missing from the model. They are rebuilt from the
            // block so the panel does not end up without its knobs and combo.
            for (int m = 0; m < 3; ++m)
            {
                const auto key = "panel." + juce::String (m);
                const auto* block = model.find (key);
                if (block == nullptr) continue;
                if (model.has (key + ".knob.0")) continue;   // children already there
                const auto rect = block->rect;
                buildPanelContents (m, rect);
            }

            juce::Logger::writeToLog (juce::String (layoutFileLoaded ? "layout.json loaded: "
                                                                     : "layout.json unreadable: ")
                                      + f.getFullPathName());
            // The layout from the file takes effect at once: zones are read in
            // resized() through resolved(), and once every component exists the
            // window has to be rebuilt once so it settles.
            applyStoredLayoutPending = layoutFileLoaded;
        }

        settingsCard->onLayoutToggle = [this] { toggleLayoutMode(); };
        settingsCard->onLayoutSwitch = [this] { toggleLayoutMode(); };
        settingsCard->setLayoutAllowed (true);

        // The secret way in: three right clicks in a row on the gear. A dev
        // build also has a checkbox in Settings; a release relies on the gesture.
        if (settingsButton != nullptr)
            settingsButton->onSecretLayoutEntry = [this] { toggleLayoutMode(); };
        settingsCard->onShowControls = [this] { showControls(); };
        settingsCard->mirrorLayoutState (false);

        if (applyStoredLayoutPending)
        {
            resized();
            applyStoredLayoutPending = false;
        }

        setResizable (true, true);
        setResizeLimits (1000, 820, 1900, 1300);
        setSize (1180, 860);
        setWantsKeyboardFocus (true);
        startTimerHz (30);
        applyTheme (ThemeManager::get().getTheme());
    }

    ~DemoEditor() override
    {
        ThemeManager::get().remove (this);
        for (auto* b : binders) b->detach();
        binders.clear (true);
        setLookAndFeel (nullptr);
    }

    void applyTheme (const Theme& t) override
    {
        theme = t;
        if (aboutCard) aboutCard->toFront (false);
        getLookAndFeel().setColour (juce::PopupMenu::backgroundColourId, t.panelHi);
        getLookAndFeel().setColour (juce::PopupMenu::textColourId, t.text);
        getLookAndFeel().setColour (juce::TooltipWindow::backgroundColourId, t.panelHi);
        getLookAndFeel().setColour (juce::TooltipWindow::textColourId, t.text);
        getLookAndFeel().setColour (juce::TooltipWindow::outlineColourId, t.stroke);
        for (int m = 0; m < 3; ++m)
        {
            auto& g = modules[(size_t) m];
            if (g.panel) g.panel->setAccent (t.accentFor (m));
            for (auto* k : g.knobs)
                if (k) k->setColour (juce::Slider::rotarySliderFillColourId, t.accentFor (m));
        }
        repaint();
    }


    // --- Layout mode (L) -----------------------------------------------------
    /** Writes every current rectangle into the store, so Export and the
        alternate layout start from what is on screen, not from a stale file. */
    void captureCurrentLayout()
    {
        for (auto* c : headerComponents())
            if (c != nullptr) layout.set (headerNameFor (c), c->getBounds());
        layout.set ("stage",  stageArea);
        layout.set ("eq",     eqArea);
        layout.set ("kb",     kbArea);
        layout.set ("bottom", bottomArea);
        for (int m = 0; m < 3; ++m)
            layout.set ("panel." + juce::String (m), panelAreas[(size_t) m]);
    }


    /** Layout editor top bar action: swaps the working layout with an
        alternate one saved next to layout.json (layout.alt.json). It is the
        quick way to try a compact block layout without losing the reference
        one: whatever is on screen now is saved first, so nothing is lost. */
    void swapAlternateLayout()
    {
        captureCurrentLayout();

        auto primary = layout.getFile();
        if (primary == juce::File())
            primary = LayoutStore::findOrCreatePath ("layout.json", "SurgeUIDemo");
        layout.setFile (primary);

        auto alt = primary.getSiblingFile ("layout.alt.json");
        LayoutStore other (alt.getFileName());
        other.setFile (alt);

        if (alt.existsAsFile() && other.load())
        {
            // Both files exist: swap them, so the action is reversible.
            LayoutStore current (primary.getFileName());
            current.setFile (primary);
            current.load();
            current.save();
            alt.moveFileTo (primary.getSiblingFile ("layout.swap.tmp"));
            current.save();
            juce::ignoreUnused (current);

            for (const auto& it : other.items())
                layout.set (it.name, { Grid::px (it.cells.getX()), Grid::px (it.cells.getY()),
                                       Grid::px (it.cells.getWidth()), Grid::px (it.cells.getHeight()) });
        }
        else
        {
            // No alternate yet: save the current one, then lay out defaults.
            layout.save();
            LayoutStore fresh (alt.getFileName());
            fresh.setFile (alt);
            LayoutDefaults::apply (fresh, getLocalBounds());
            fresh.save();
            for (const auto& it : fresh.items())
                layout.set (it.name, { Grid::px (it.cells.getX()), Grid::px (it.cells.getY()),
                                       Grid::px (it.cells.getWidth()), Grid::px (it.cells.getHeight()) });
        }

        applyStoredLayout();
        repaint();
    }

    /** layout.json cells are written for the template window (1180x760).
        A window of another size gets the same rhythm scaled to its size, so
        the reference file looks the same on a resized window. */
    juce::Rectangle<int> resolved (const juce::String& name, juce::Rectangle<int> fallback) const
    {
        // Cells are absolute pixels (grid 8): the file describes the template
        // window, a 230-cell row is 1840 px wide in every window. Scaling them
        // with the window size made blocks overflow and controls spill out of
        // their panels.
        //
        // The right/bottom anchor is computed in the MODEL's system, not the
        // window's. The model lives on a base of 1840x1056 and is scaled by
        // lastScale in placeFromModel(), so the header needs the same: x from the
        // model edge, not the window edge. With the window width the header
        // drifted right of the body — hence the gap on a stretched window.
        if (! layout.has (name)) return fallback;
        // The width is in the model system, which scW now stretches: the header's
        // right edge equals the stretched body's right edge, no gap to the window
        // edge.
        return layout.get (name, fallback, modelExtent().getX(), modelExtent().getY());
    }

    /** The model's right and bottom bounds in its own coordinates. The same
        quantity lastScale is computed from (maxX/maxY), so the header's right
        anchor and the body land in one system. */
    juce::Point<int> modelExtent() const
    {
        int maxX = 0, maxY = 0;
        for (auto& n : model.all())
            if (n.parent.isEmpty())
            {
                maxX = juce::jmax (maxX, n.rect.getRight());
                maxY = juce::jmax (maxY, n.rect.getBottom());
            }
        return { maxX, maxY };
    }

    /** Pushes the store into components and zone rectangles. Used after any
        wholesale layout change (file load, swap, defaults). */
    void applyStoredLayout()
    {
        for (auto* c : headerComponents())
        {
            if (c == nullptr) continue;
            const auto name = headerNameFor (c);
            if (layout.has (name)) c->setBounds (resolved (name, c->getBounds()));
        }

        auto apply = [this] (const juce::String& name, juce::Rectangle<int>& dst)
        {
            if (layout.has (name))
            {
                dst = layout.get (name, dst);
            }
        };
        auto applyBottom = [this] (const juce::String& name, juce::Rectangle<int>& dst)
        {
            if (! layout.has (name)) return;
            dst = layout.get (name, dst, getWidth(), getHeight());
        };

        apply ("stage",  stageArea);
        apply ("eq",     eqArea);

        // The bottom blocks live at the lower edge: on a stretched window they
        // must not slide into the middle, so their cells are measured from the
        // bottom.
        applyBottom ("kb",     kbArea);
        applyBottom ("bottom", bottomArea);
        for (int m = 0; m < 3; ++m)
        {
            apply ("panel." + juce::String (m), panelAreas[(size_t) m]);
            modules[(size_t) m].panel->setBounds (panelAreas[(size_t) m]);
        }
        eq->setBounds (eqArea.reduced (10, 8).withTrimmedTop (16));
        keyboard->setBounds (kbArea.reduced (10, 6).withTrimmedTop (12));
        resized();
    }


    /** Every control is visible in the main window: the Controls panel sits
        between the blocks and the EQ. This call only brings it to the front and
        gives it focus, so the user sees where to look. */
    void showControls()
    {
        closeAllCards();
        if (controlsPanel != nullptr && ! controlsArea.isEmpty())
        {
            controlsPanel->toFront (false);
            controlsPanel->grabKeyboardFocus();
        }
    }

    void toggleLayoutMode()
    {
        layoutMode = ! layoutMode;
        if (settingsCard) settingsCard->mirrorLayoutState (layoutMode);
        juce::Logger::writeToLog (juce::String ("layout mode: ") + (layoutMode ? "ON" : "OFF"));
        setTitle (layoutMode ? "SurgeUIDemo LAYOUT" : "SurgeUIDemo");

        if (layoutMode)
        {
            // The card that switched the mode must not stay on top of the grid.
            closeAllCards();
            if (settingsButton != nullptr) settingsButton->setCardOpen (false);

            applyHeaderFromLayout();

            overlay->setBounds (getLocalBounds());
            overlay->setVisible (true);
            overlay->toFront (true);
            overlay->grabKeyboardFocus();
        }
        else
        {
            if (overlay) overlay->setVisible (false);
            grabKeyboardFocus();
        }
        repaint();
    }

    /** Moving/resizing any element: the overlay passes a name and bounds. For
        components it is setBounds; for placeholder rectangles (panel.*, stage,
        bottom, eq, keyboard) it is a member; then a repaint. */
    struct Module
    {
        std::array<AnimatedKnob*, 4> knobs {};
        std::array<juce::Label*, 4> labels {};
        std::array<juce::Label*, 4> values {};
        juce::ToggleButton* onSwitch = nullptr;
        juce::ComboBox* shape = nullptr;
        juce::ListBox* list = nullptr;
        ModuleList* listModel = nullptr;
        juce::Slider* levelSlider = nullptr;
        ModulePanel* panel = nullptr;
    };

    /** The panel named "panel.N" (for moving its contents). */
    ModulePanel* findPanelFor (const juce::String& parentName)
    {
        if (! parentName.startsWith ("panel.")) return nullptr;
        const int i = parentName.fromFirstOccurrenceOf (".", false, false).getIntValue();
        if (i < 0 || i >= (int) modules.size()) return nullptr;
        return modules[(size_t) i].panel;
    }

    /** Shifting a panel's contents: the component gets local coordinates inside
        the panel, the shift is stored in panelShift and applied after a resize. */
    void movePanelContent (const juce::String& parentName, const juce::String& name,
                           juce::Rectangle<int> local)
    {
        auto* c = innerComponentAt (parentName, name);
        if (c == nullptr)
        {
            juce::Logger::writeToLog ("movePanelContent: NOT FOUND " + name);
            return;
        }
        const auto before = c->getBounds();
        c->setBounds (Grid::snap (local));
        juce::Logger::writeToLog ("movePanelContent " + name + " before=" + before.toString()
                                  + " local=" + Grid::snap (local).toString()
                                  + " after=" + c->getBounds().toString());
        const auto d = c->getBounds().getPosition() - before.getPosition();
        const auto leaf = innerLeaf (parentName, name);
        auto& sh = panelShift[parentName][leaf];
        sh += juce::Point<int> (d.x, d.y);
    }

    /** A component inside a panel by the node suffix: knob.0, label.0, shape… */
    /** The contents' parent: "panel.N" out of "panel.N.knob.0".
        upToLastOccurrenceOf(".") on "panel.0.knob.0" gives "panel.0.knob" —
        the kind parsing broke and knobs and captions did not move. */
    static juce::String panelParentOf (const juce::String& name)
    {
        if (! name.startsWith ("panel.")) return {};
        const int firstDot = name.indexOfChar ('.');
        const int secondDot = name.indexOfChar (firstDot + 1, '.');
        if (secondDot < 0) return name;                 // the panel itself
        return name.substring (0, secondDot);
    }

    /** The part of the name after "panel.N.": "knob.3", "shape", "level".
        fromFirstOccurrenceOf(".") used to be here, and "panel.0.knob.3" left
        "0.knob.3": the kind read as "0", nothing matched, the function
        returned nullptr — and dragging the contents silently did nothing. */
    static juce::String innerLeaf (const juce::String& parentName, const juce::String& name)
    {
        const auto prefix = parentName + ".";
        if (name.startsWith (prefix)) return name.substring (prefix.length());
        return name.fromFirstOccurrenceOf (".", false, false);
    }

    juce::Component* innerComponentAt (const juce::String& parentName, const juce::String& name)
    {
        if (! parentName.startsWith ("panel.")) return nullptr;
        const int m = parentName.fromFirstOccurrenceOf (".", false, false).getIntValue();
        if (m < 0 || m >= (int) modules.size()) return nullptr;
        auto& mod = modules[(size_t) m];
        const auto leaf = innerLeaf (parentName, name);
        const auto kind = leaf.upToFirstOccurrenceOf (".", false, false);
        const int idx = leaf.containsChar ('.') ? leaf.fromFirstOccurrenceOf (".", false, false).getIntValue() : -1;

        if (kind == "knob"  && idx >= 0 && idx < 4) return mod.knobs[(size_t) idx];
        if (kind == "label" && idx >= 0 && idx < 4) return mod.labels[(size_t) idx];
        if (kind == "shape") return mod.shape;
        if (kind == "switch") return mod.onSwitch;
        if (kind == "level") return mod.levelSlider;
        if (kind == "list")  return mod.list;
        return nullptr;
    }

    /** The default layout: an even grid across the whole window.

        Header, stage, three blocks, the all-controls panel, EQ, keyboard and
        the bottom strip share the height proportionally, with no empty bands:
        the demo exists only to show the components. */
    void buildDefaultModel()
    {
        model.clear();
        const int W = getWidth();
        const int H = getHeight();
        const int pad = Defaults::headerPadding;   // 24
        const int gap = 12;                        // between blocks, one value everywhere
        const int innerW = W - pad * 2;

        putNode ("title", Defaults::titleArea(), {}, 4, 4);

        // --- Composition from the top down --------------------------------
        // Every block gets its band and the bands follow each other with one
        // gap. Blocks used to be computed independently (each through its own
        // jmax) and the sum stopped fitting the window — hence the overlaps.
        //
        // Order: header → stage → module panels → editor → EQ → keyboard →
        // bottom strip.
        int y = Defaults::headerHeight + gap;

        // Fixed bands: their height does not depend on the remainder.
        // STAGE is the state block's showcase: a noticeable band that is not
        // meant to hold anything. It used to be 48 and read as a slit.
        const int stageH  = 76;
        // The keyboard: full width (the component does that itself) and taller,
        // so the keys are visible rather than a stripe.
        const int kbH     = 96;
        const int bottomH = 40;   // the bottom strip: sliders and a switch

        // The remainder is shared by the module panels and the editor. The EQ
        // goes into the editor and does not live in a band of its own: its curve
        // is part of the Controls page.
        putNode ("stage", { pad, y, innerW, stageH }, {}, 20, 8);
        y += stageH + gap;

        const int bottomY = H - pad - bottomH;
        const int kbY     = bottomY - gap - kbH;

        // The free space between the stage and the keyboard.
        const int freedom = juce::jmax (0, kbY - gap - y);
        const int gaps    = gap;          // panels → editor

        // Layout by minimums rather than by fractions: first every block reserves
        // its minimum, then the surplus is handed out. Otherwise the sum matched
        // at one height and overflowed by tens of pixels at another (measured:
        // 46 px at 760).
        //
        // The minimums follow the contents: a panel is knobs + caption + a row;
        // the editor is a tab header and one row of controls; the EQ is a curve
        // a mouse can actually hit.
        const int panelMin = 140, panelMax = 232;
        const int ctlMin   = 120;
        const int eqMin    = 110, eqMax = 160;

        int eqH    = juce::jlimit (eqMin, eqMax, (int) (freedom * 0.22f));
        int panelH = juce::jlimit (panelMin, panelMax, (int) (freedom * 0.42f));
        int ctlH   = freedom - gaps * 2 - eqH - panelH;

        // If the editor is short we take from the panels, then from the EQ, but
        // never below the minimums. The sum of heights then always equals freedom.
        if (ctlH < ctlMin)
        {
            int need = ctlMin - ctlH;
            const int fromPanel = juce::jmin (need, panelH - panelMin);
            panelH -= fromPanel; need -= fromPanel; ctlH += fromPanel;

            if (need > 0)
            {
                const int fromEq = juce::jmin (need, eqH - eqMin);
                eqH -= fromEq; need -= fromEq; ctlH += fromEq;
            }
        }
        ctlH = juce::jmax (60, ctlH);

        // Panels: three EQUAL columns. The width used to come from the model and
        // they ended up 408/408/408 with uneven insets — now it divides evenly.
        const int colGap = gap;
        const int panelW = (innerW - colGap * 2) / 3;
        for (int m = 0; m < 3; ++m)
        {
            const int x = pad + m * (panelW + colGap);
            const auto block = juce::Rectangle<int> (x, y, panelW, panelH);
            putNode ("panel." + juce::String (m), block, {}, 20, 20);
            buildPanelContents (m, block);
        }
        y += panelH + gap;

        // The EQ is a band of its own under the editor rather than part of
        // Controls: inside a tab it was squeezed into an unreadable slit. Minimum 120 px,
        // while the rest goes to the editor.
        const int ctlFinal = juce::jmax (60, ctlH);

        putNode ("controls", { pad, y, innerW, ctlFinal }, {}, 20, 20);
        y += ctlFinal + gap;

        // The EQ gets a band of its own: its curve and nodes must be usable with a mouse.
        putNode ("eq",     { pad, y, innerW, eqH }, {}, 20, 8);

        putNode ("kb",     { pad, kbY,  innerW, kbH },  {}, 20, 8);
        putNode ("bottom", { pad, bottomY, innerW, bottomH }, {}, 20, 6);
    }

    /** A model node: parent clipping and grid snapping live in LayoutModel. */
    void putNode (const juce::String& name, juce::Rectangle<int> r,
                  const juce::String& parent, int minW, int minH, bool resizable = true)
    {
        LayoutNode n;
        n.name = name;
        n.parent = parent;
        n.rect = r;
        n.minW = minW;
        n.minH = minH;
        n.resizable = resizable;
        model.set (n);
    }

    /** The panel's contents: four knobs with captions and a bottom row.
        These are ORDINARY model nodes — the editor moves them like blocks, and
        no cascade recomputes them any more. */
    /** The panel's contents: child sizes are fixed in CELLS.

        A knob is 8 cells, a caption 2, a row 5, insets 1 cell. Scaling goes
        down only, when the panel cannot hold the sum. That is why moving a panel
        does not change how its contents look: sizes used to come from the pixel
        remainder and gave 16x16 / 17x17 / 18x2. */
    void buildPanelContents (int m, juce::Rectangle<int> block)
    {
        const auto key = "panel." + juce::String (m);
        const auto inner = block.reduced (16, 12).withTrimmedTop (30);
        if (inner.getWidth() < 4 * Grid::cell || inner.getHeight() < 6 * Grid::cell)
            return;

        const int cols = 4;
        const int gap = Grid::cell;
        const int colW = (inner.getWidth() - gap * (cols - 1)) / cols;

        // The contents are centred vertically: the empty remainder is split
        // evenly above and below instead of dropping to the panel's bottom.
        int avail = inner.getHeight();
        int want = 8 + 2 + 1 + 5;                      // knob, caption, gap, row
        const int minTotal = 2 + 1 + 1 + 2;
        int knobCells = 8, labelCells = 2, rowCells = 5;
        if (avail / Grid::cell < want)
        {
            const int total = juce::jmax (minTotal, avail / Grid::cell);
            knobCells = juce::jmax (2, total * 8 / want);
            labelCells = juce::jmax (1, total * 2 / want);
            rowCells  = juce::jmax (2, total * 5 / want);
        }

        const int knobH = knobCells * Grid::cell;
        const int labelH = labelCells * Grid::cell;
        const int rowH = rowCells * Grid::cell;
        const int contentH = knobH + labelH + gap + rowH;

        const int top = inner.getY() + juce::jmax (0, (inner.getHeight() - contentH) / 2);
        const int knobTop = top;
        const int labelTop = knobTop + knobH;
        const int rowTop = labelTop + labelH + gap;

        for (int i = 0; i < cols; ++i)
        {
            const int cellX = inner.getX() + i * (colW + gap);
            const int side = juce::jmax (Grid::cell, juce::jmin (knobH, colW));
            const auto knob = juce::Rectangle<int> (cellX + (colW - side) / 2, knobTop, side, side);

            putNode (key + ".knob." + juce::String (i), knob, key, 1, 1);
            putNode (key + ".label." + juce::String (i),
                     { cellX, labelTop, colW, labelH }, key, 1, 1, false);
        }

        auto row = juce::Rectangle<int> (inner.getX(), rowTop, inner.getWidth(), rowH);
        const int comboW = juce::jlimit (2 * Grid::cell, row.getWidth(),
                                         (row.getWidth() * 42 / 100 / Grid::cell) * Grid::cell);
        putNode (key + ".shape", row.withWidth (comboW), key, 1, 1);

        auto rest = row.withTrimmedLeft (comboW + gap);
        const int levelH = juce::jmax (Grid::cell, juce::jmin (2 * Grid::cell, rest.getHeight() / 2));
        putNode (key + ".level", rest.removeFromTop (levelH), key, 1, 1);
        rest.removeFromTop (juce::jmin (gap, rest.getHeight()));
        putNode (key + ".list", rest, key, 1, 1);
    }

    void layoutPanelContentsLocal (int m, juce::Rectangle<int> win)
    {
        auto& mod = modules[(size_t) m];
        // Insets are grid multiples: otherwise half the panel's contents sit
        // between lines and the editor marks them red ("off the grid").
        auto inner = win.withZeroOrigin().reduced (14, 10).withTrimmedTop (28);
        if (inner.getWidth() < 4 * Grid::cell || inner.getHeight() < 6 * Grid::cell)
        {
            for (auto* k : mod.knobs) if (k) k->setVisible (false);
            for (auto* l : mod.labels) if (l) l->setVisible (false);
            if (mod.shape) mod.shape->setVisible (false);
            if (mod.levelSlider) mod.levelSlider->setVisible (false);
            if (mod.list) mod.list->setVisible (false);
            return;
        }

        const int cols = 4;
        int colW = juce::jmax (Grid::cell, inner.getWidth() / cols);
        colW = (colW / Grid::cell) * Grid::cell;

        int avail = ((inner.getHeight() - Grid::cell) / Grid::cell) * Grid::cell;
        int knobCells = 8, labelCells = 2, rowCells = 5;
        const int want = knobCells + labelCells + rowCells + 1;
        if (avail / Grid::cell < want)
        {
            const int total = juce::jmax (6, avail / Grid::cell);
            knobCells = juce::jmax (2, total * 8 / want);
            labelCells = juce::jmax (1, total * 2 / want);
            rowCells  = juce::jmax (2, total * 5 / want);
        }

        const int knobH = knobCells * Grid::cell;
        const int labelH = labelCells * Grid::cell;
        const int rowH = rowCells * Grid::cell;

        const int knobTop = inner.getY();
        const int labelTop = knobTop + knobH;
        const int rowTop = labelTop + labelH + Grid::cell;

        for (int i = 0; i < cols; ++i)
        {
            const int cellX = inner.getX() + i * colW;
            const int cellW = juce::jmin (colW, inner.getRight() - cellX);
            const int side = juce::jmax (Grid::cell, juce::jmin (knobH, cellW - 2 * Grid::cell));
            mod.knobs[i]->setBounds (cellX + (cellW - side) / 2, knobTop, side, side);
            mod.knobs[i]->setVisible (true);
            mod.labels[i]->setBounds (cellX, labelTop, cellW, labelH);
            mod.labels[i]->setVisible (true);
        }

        auto row = juce::Rectangle<int> (inner.getX(), rowTop, inner.getWidth(),
                                         juce::jmin (rowH, inner.getBottom() - rowTop));
        if (row.getHeight() < Grid::cell) return;

        const int comboW = juce::jlimit (2 * Grid::cell, row.getWidth(),
                                         (row.getWidth() * 45 / 100 / Grid::cell) * Grid::cell);
        mod.shape->setBounds (row.withWidth (comboW));
        mod.shape->setVisible (true);

        auto rest = row.withTrimmedLeft (juce::jmin (row.getWidth(), comboW + Grid::cell));
        const int levelH = juce::jmax (Grid::cell, juce::jmin (2 * Grid::cell, rest.getHeight() / 2));
        mod.levelSlider->setBounds (rest.removeFromTop (levelH));
        mod.levelSlider->setVisible (true);
        rest.removeFromTop (juce::jmin (Grid::cell, rest.getHeight()));
        mod.list->setBounds (rest);
        mod.list->setVisible (rest.getHeight() >= Grid::cell);

        juce::Logger::writeToLog ("panel." + juce::String (m)
                                  + " win=" + win.toString()
                                  + " inner=" + inner.toString()
                                  + " knob0=" + mod.knobs[0]->getBounds().toString()
                                  + " shape=" + mod.shape->getBounds().toString());
    }

    void placeFromModel()
    {
        // No node in the model means the component is not shown. Otherwise it
        // keeps coordinates the model does not have: that is what "empty panels"
        // were after loading an old file.
        // Model children hold ABSOLUTE window coordinates while setBounds on a
        // component inside a Panel is LOCAL. Without subtracting the panel's
        // position every knob and caption drifted by (panel.x, panel.y): that is
        // the shift visible in the screenshot where frames sit on the grid and
        // the knobs are below them.
        // Proportional shrinking uses ONE factor for both axes, otherwise panels
        // (by width) and the EQ/keyboard (by height) shrank differently and ran
        // into each other.
        int maxX = 0, maxY = 0;
        for (auto& n : model.all())
            if (n.parent.isEmpty())
            {
                maxX = juce::jmax (maxX, n.rect.getRight());
                maxY = juce::jmax (maxY, n.rect.getBottom());
            }
        const float availW = (float) juce::jmax (1, getWidth());
        const float availH = (float) juce::jmax (1, getHeight());
        // Separate factors per axis. There used to be one jmin(W, H), and on a
        // window with another aspect ratio some space stayed empty along the
        // "spare" axis: the model did not reach the right edge, and the header,
        // anchored to the MODEL's right edge, came away from the body.
        //
        // Now the width stretches to the window's right edge and the height to
        // the bottom. Independent axes are safe for BLOCKS only: controls (knobs,
        // buttons) keep a single min(scW, scH), otherwise round knobs would
        // become ovals. Drawing already worked that way, through a square area in
        // paint.
        const float scW = juce::jlimit (0.35f, 2.0f, maxX > 0 ? availW / (float) maxX : 1.0f);
        const float scH = juce::jlimit (0.35f, 2.0f, maxY > 0 ? availH / (float) maxY : 1.0f);
        const float sc  = juce::jmin (scW, scH);   // shared — for controls

        // Set once so the editor and placeFromModel use the same coordinates
        // (otherwise the frames in L sat on the model, not on the screen).
        lastScale = sc;
        lastScaleW = scW;
        lastScaleH = scH;

        auto scaled = [sc] (juce::Rectangle<int> r)
        {
            return juce::Rectangle<int> (juce::roundToInt (r.getX() * sc),
                                         juce::roundToInt (r.getY() * sc),
                                         juce::jmax (1, juce::roundToInt (r.getWidth() * sc)),
                                         juce::jmax (1, juce::roundToInt (r.getHeight() * sc)));
        };

        // A block: width by scW, height by scH — stretched to the edges.
        // A block stretches to the window edges with the same margin the flex
        // row of panels has: otherwise the panels end 24 px from the edge while
        // stage/eq/kb/bottom/controls touch it — the row
        // looks unassembled along the right edge.
        const int blockPad = juce::roundToInt ((float) Defaults::headerPadding * sc);
        auto scaledBlock = [this, scW, scH, blockPad] (juce::Rectangle<int> r)
        {
            // A block's right edge stops at the window margin, not at the very
            // edge. At the edge right = maxX*scW = W and the margin is 0.
            const int left  = juce::roundToInt ((float) r.getX() * scW);
            const int right = juce::jmin (getWidth() - blockPad,
                                          juce::roundToInt ((float) r.getRight() * scW));
            return juce::Rectangle<int> (left,
                                         juce::roundToInt (r.getY() * scH),
                                         juce::jmax (1, right - left),
                                         juce::jmax (1, juce::roundToInt (r.getHeight() * scH)));
        };

        auto applyScaled = [this, &scaled] (const juce::String& name, juce::Component* c)
        {
            if (c == nullptr) return;
            if (const auto* n = model.find (name))
            {
                c->setBounds (scaled (n->rect));
                c->setVisible (true);
            }
            else c->setVisible (false);
        };

        if (const auto* n = model.find ("title"))  titleArea  = scaled (n->rect);
        // The header buttons live in the model in base coordinates. Edits from
        // layout.json and from the editor arrive here as well.
        {
            const std::array<std::pair<const char*, juce::Component*>, 7> hdr {{
                { "header.settings", settingsButton }, { "header.help", helpButton },
                { "header.dice",     randomButton },   { "header.undo", undoRedo },
                { "header.ab",       abButton },
                { "header.reset",    resetButton } }};
            for (const auto& [name, c] : hdr)
                if (c != nullptr)
                    if (const auto* n = model.find (name))
                        c->setBounds (scaled (n->rect));
        }
        // Blocks stretch per axis: the panels reach the right edge, the keyboard
        // and the bottom panel reach the lower one.
        if (const auto* n = model.find ("stage"))  stageArea  = scaledBlock (n->rect);
        if (const auto* n = model.find ("eq"))     eqArea     = scaledBlock (n->rect);
        if (const auto* n = model.find ("kb"))     kbArea     = scaledBlock (n->rect);
        if (const auto* n = model.find ("bottom")) bottomArea = scaledBlock (n->rect);

        // The bottom strip no longer leaves a band under it: its bottom is
        // pressed to the window edge and the model's height is a minimum only.
        // Otherwise the background hung under the panel in a compressed window.
        if (! bottomArea.isEmpty())
        {
            const int margin = juce::roundToInt (Defaults::headerPadding * sc);
            const int newBottom = getHeight() - margin;
            if (newBottom > bottomArea.getY() + Grid::cell)
                bottomArea = bottomArea.withBottom (newBottom);
        }

        // Controls is measured here too, after stage/eq/kb/bottom: it used to get
        // its size from the model before the rebuild and kept the old window's
        // width — that "insane" band of 832 against 1132 next to it.
        if (const auto* n = model.find ("controls"))
        {
            controlsArea = scaledBlock (n->rect);
            if (controlsPanel != nullptr)
            {
                controlsPanel->setBounds (controlsArea);
                controlsPanel->setVisible (true);
            }
        }

        // DIAL lives in a band of its OWN under the panels, not over them.
        // dialArea used to be filled from eqArea once and then kept forever: on
        // the next resize the frame stayed from the previous geometry and DIAL
        // ended up over TREMOLO. Now it is recomputed every time.
        {
            // DIAL takes the LEFT third of the EQ band instead of overlapping
            // it: the EQ moves right by the same width. Both used to take one
            // band and the "EQ"/"DIAL" captions collided in the screenshot.
            const int dialW = juce::jmax (200, eqArea.getWidth() / 3);
            dialArea = eqArea.withWidth (dialW).reduced (0, 4);
            eqArea   = eqArea.withTrimmedLeft (dialW + 12);
        }
        if (dial != nullptr)
        {
            auto inner = dialArea.reduced (12, 10);
            dialLabel->setBounds (inner.removeFromTop (14));
            auto head  = inner.removeFromTop (20);
            dialButton->setBounds (head.removeFromRight (84));
            dial->setBounds (inner.reduced (4, 2));
        }
        eqLabel->setBounds (eqArea.getX() + 12, eqArea.getY() + 6, 120, 14);
        eq->setBounds (eqArea.reduced (10, 8).withTrimmedTop (16));
        kbLabel->setBounds (kbArea.getX() + 12, kbArea.getY() + 4, 120, 12);
        keyboard->setBounds (kbArea.reduced (10, 6).withTrimmedTop (12));

        // --- The row of module panels on juce::FlexBox -------------------
        // Only the horizontal part comes from FlexBox: it shares the free space
        // by flexGrow, and flexGrow is set from the WIDTH IN THE MODEL, that is
        // from what the user already configured in layout.json. So the panels
        // reach the right edge without stretching their contents: the knobs
        // inside stay on sc and only the frame is distorted.
        //
        // The other blocks (stage, eq, kb, bottom) are untouched.
        {
            juce::FlexBox row;
            row.flexDirection = juce::FlexBox::Direction::row;
            row.justifyContent = juce::FlexBox::JustifyContent::flexStart;
            row.alignItems = juce::FlexBox::AlignItems::stretch;

            // The row's margin: the model's left/right margins at the content scale.
            float areaL = 0.0f, areaR = (float) getWidth();
            float modelW = 0.0f;

            struct PanelPlan { int index; juce::Rectangle<int> rect; float flex; };
            std::vector<PanelPlan> plan;

            for (int m = 0; m < 3; ++m)
            {
                const auto* n = model.find ("panel." + juce::String (m));
                if (n == nullptr) continue;

                const auto r = n->rect;
                // The row's left margin in pixels: the left edge of the first panel.
                if (plan.empty())
                    areaL = r.getX() * sc;

                plan.push_back ({ m, r, (float) juce::jmax (1, r.getWidth()) });
                modelW += (float) juce::jmax (1, r.getWidth());
            }

            if (! plan.empty())
            {
                // The gap between panels comes from the model (panel.1's left
                // edge minus panel.0's right edge) and is scaled to content pixels.
                const int gapPx = juce::jmax (0, juce::roundToInt (
                    ((float) (plan.size() > 1 ? plan[1].rect.getX() - plan[0].rect.getRight() : 4)
                     ) * sc));

                // The inset goes only BETWEEN panels: a right Margin on the last
                // FlexBox item stays inside the row and eats into the window
                // margin (measured: 16 instead of 24).
                for (size_t i = 0; i < plan.size(); ++i)
                {
                    const float ratio = plan[i].flex / modelW;
                    const bool last = i + 1 == plan.size();
                    row.items.add (juce::FlexItem()
                                       .withFlex (ratio * 1000.0f)
                                       .withMargin (juce::FlexItem::Margin (0.0f, last ? 0.0f : (float) gapPx,
                                                                           0.0f, 0.0f)));
                }

                // The row's height and left edge come from the model, not from
                // flex: the vertical stays as it was.
                const int rowY = juce::roundToInt ((float) plan[0].rect.getY() * sc);
                const int rowH = juce::roundToInt ((float) plan[0].rect.getHeight() * sc);

                // The right margin equals the left one: a hard-coded 24·sc (17 px
                // at 1600) used to sit here and the row hit the window edge.
                // Symmetry reads as a frame rather than as clipping.
                const int leftPad  = juce::roundToInt (areaL);

                // The right margin is the same as the left. The row ends where
                // that margin begins, so the last panel stops exactly at it
                // rather than at the window edge.
                const int rightPad = leftPad;

                juce::Rectangle<int> rowArea (leftPad, rowY,
                                              juce::jmax (1, getWidth() - leftPad - rightPad),
                                              rowH);
                row.performLayout (rowArea);

                for (size_t i = 0; i < plan.size(); ++i)
                {
                    const auto& p = plan[i];
                    auto win = row.items[i].currentBounds.toNearestInt();
                    win.setHeight (rowH);
                    win.setY (rowY);
                    panelAreas[(size_t) p.index] = win;
                }

                juce::Logger::writeToLog ("flex row: area=" + rowArea.toString()
                                          + " modelW=" + juce::String (modelW, 1)
                                          + " gap=" + juce::String (gapPx)
                                          + " p0=" + panelAreas[0].toString()
                                          + " p2=" + panelAreas[2].toString());
            }
        }

        for (int m = 0; m < 3; ++m)
        {
            auto& mod = modules[(size_t) m];
            const auto key = "panel." + juce::String (m);
            const auto* n = model.find (key);
            if (n == nullptr) { mod.panel->setVisible (false); continue; }

            // The block takes its frame from the flex row when it was measured there.
            auto win = panelAreas[(size_t) m].isEmpty() ? scaledBlock (n->rect)
                                                        : panelAreas[(size_t) m];
            panelAreas[(size_t) m] = win;
            mod.panel->setBounds (win);
            mod.panel->setVisible (true);

            // The contents lay out FROM THE PANEL'S LOCAL rectangle and are set on
            // the components directly. Children are not written to the model: the
            // model holds them in window coordinates and clips them by the old
            // parent, which made everything overlap in a compressed window.
            layoutPanelContentsLocal (m, win);

            // Manual content shifts (Alt+drag in the editor) survive a resize:
            // without this everything reverted within 30 ms by the timer.
            const auto pkey = "panel." + juce::String (m);
            if (auto psh = panelShift.find (pkey); psh != panelShift.end())
                for (const auto& [leaf, d] : psh->second)
                    if (auto* c = innerComponentAt (pkey, pkey + "." + leaf))
                        c->setBounds (c->getBounds().translated (d.x, d.y));
        }

        auto bb = bottomArea;
        const int sw = juce::jmax (80, (bb.getWidth() - 400) / 3);
        for (auto* s2 : sliders)
            s2->setBounds (bb.removeFromLeft (sw).withTrimmedRight (10));
        auto right = bb.removeFromLeft (juce::jmin (330, juce::jmax (0, bb.getWidth())));
        auto btnRow = right.withSizeKeepingCentre (right.getWidth(), juce::jmin (26, right.getHeight()));
        syncSwitch->setBounds (btnRow.removeFromLeft (juce::jmin (60, btnRow.getWidth())).reduced (2, 8));
    }

    void moveLayoutItem (const juce::String& name, juce::Rectangle<int> r,
                         juce::Rectangle<int> /*startRect*/)
    {
        // A node is looked up for blocks only: a panel's contents live outside
        // the model, and an early return on nullptr made Alt+drag dead.
        auto* node = const_cast<LayoutNode*> (model.find (name));

        // The editor passes r in SCREEN coordinates (frames are multiplied by
        // lastScale) while the model holds coordinates of the 1840x1056 base
        // size. Without dividing back, in a compressed window the write fell
        // into the parent's clamp and the element returned — "nothing moves".
        const float s = (lastScale > 0.01f ? lastScale : 1.0f);
        juce::Rectangle<int> base;
        if (! entersPanelArea (name))
        {
            base = juce::Rectangle<int> (juce::roundToInt (r.getX() / s),
                                         juce::roundToInt (r.getY() / s),
                                         juce::roundToInt (r.getWidth() / s),
                                         juce::roundToInt (r.getHeight() / s));
        }
        else
        {
            // By the layout's decision panel children live LOCALLY to the panel
            // (layoutPanelContentsLocal) and model nodes are not their source.
            // So the components are moved directly and the shift is remembered.
            const auto parentName = panelParentOf (name);
            auto* parent = findPanelFor (parentName);
            if (parent == nullptr) return;
            // r is in screen coordinates, parent->getX() is in screen coordinates
            // too, and a child's setBounds takes local pixels. Hence subtraction
            // only: dividing by the scale gave a frame smaller than the component
            // and the size "jumped" while dragging.
            auto local = juce::Rectangle<int> (r.getX() - parent->getX(),
                                               r.getY() - parent->getY(),
                                               r.getWidth(),
                                               r.getHeight());
            movePanelContent (parentName, name, local);
            repaint();
            return;
        }

        if (node == nullptr) return;
        node->rect = Grid::snap (base);
        model.set (*node);
        layout.set (name, node->rect);
        placeFromModel();
        repaint();
    }

    /** The editor's item set: everything that lives in the model. */
    std::vector<LayoutOverlay::Item> layoutItems()
    {
        std::vector<LayoutOverlay::Item> out;

        // Display order is paint order: the large containers first, then the
        // header, then their contents. itemIndexAt walks from the end and takes
        // the first hit, so blocks must come BEFORE the small items, otherwise a
        // block under a knob cannot be picked.
        auto rank = [] (const juce::String& n) -> int
        {
            if (n == "stage" || n == "eq" || n == "kb" || n == "bottom") return 0;
            if (n.startsWith ("panel.") && n.indexOfChar ('.') == n.lastIndexOfChar ('.')) return 1;
            if (n.startsWith ("panel.")) return 3;
            return 2;   // title, header.*
        };

        std::vector<const LayoutNode*> ordered;
        for (auto& n : model.all()) ordered.push_back (&n);
        std::stable_sort (ordered.begin(), ordered.end(),
                          [&rank] (const LayoutNode* a, const LayoutNode* b)
                          { return rank (a->name) < rank (b->name); });

        // Panel contents are ABSENT from the model: layoutPanelContentsLocal()
        // places them locally and they are not written to nodes. Without a
        // separate pass over the live components the children never made it into
        // the editor's list at all — there were no frames and Alt+drag found no
        // target.
        auto addPanelChildren = [this, &out] (int m)
        {
            const auto pkey = "panel." + juce::String (m);
            auto* parent = findPanelFor (pkey);
            if (parent == nullptr) return;
            auto add = [&] (const juce::String& leaf, juce::Component* c, bool resizable)
            {
                if (c == nullptr || ! c->isVisible()) return;
                LayoutOverlay::Item it;
                it.name = pkey + "." + leaf;
                it.resizable = resizable;
                // Screen coordinates: c->getBounds() is local to the panel.
                it.drawn = c->getBounds().translated (parent->getX(), parent->getY());
                out.push_back (it);
            };
            for (int i = 0; i < 4; ++i)
            {
                add ("knob."  + juce::String (i), modules[(size_t) m].knobs[(size_t) i], true);
                add ("label." + juce::String (i), modules[(size_t) m].labels[(size_t) i], false);
            }
            add ("shape", modules[(size_t) m].shape, true);
            add ("switch", modules[(size_t) m].onSwitch, false);
            add ("level", modules[(size_t) m].levelSlider, true);
            add ("list",  modules[(size_t) m].list, true);
        };

        for (auto* np : ordered)
        {
            const auto& n = *np;
            // Frames are drawn in SCREEN coordinates: in a compressed window the
            // model stays 1840 px while the components shrink — without scaling
            // the frame sat in one place and the knob in another.
            LayoutOverlay::Item it;
            it.name = n.name;
            it.resizable = n.resizable;

            // isInnerName() checks for a dot, and "panel.0" has one too — that is
            // why panel blocks went down the children branch, were not found
            // (there are no children in the model) and were silently skipped.
            // That was "no frames around blocks" and "it does not move".
            if (entersPanelArea (n.name))
            {
                // Panel children live NOT in the model: they are placed by
                // layoutPanelContentsLocal() plus manual panelShift offsets. The
                // frame is taken from the live component — otherwise in L the
                // frames followed stale model nodes while the knobs had moved.
                const auto parentName = panelParentOf (n.name);
                auto* parent = findPanelFor (parentName);
                auto* c = innerComponentAt (parentName, n.name);
                if (parent == nullptr || c == nullptr) continue;
                it.drawn = c->getBounds().translated (parent->getX(), parent->getY());
            }
            else
            {
                it.drawn = juce::Rectangle<int> (juce::roundToInt (n.rect.getX() * lastScale),
                                                 juce::roundToInt (n.rect.getY() * lastScale),
                                                 juce::jmax (1, juce::roundToInt (n.rect.getWidth() * lastScale)),
                                                 juce::jmax (1, juce::roundToInt (n.rect.getHeight() * lastScale)));
            }
            out.push_back (it);
        }

        for (int m = 0; m < 3; ++m)
            addPanelChildren (m);

        return out;
    }

    std::array<juce::Component*, 6> headerComponents() const
    {
        return { settingsButton, helpButton, randomButton, undoRedo, abButton, resetButton };
    }

    juce::Component* headerItemAt (juce::Point<int> p) const
    {
        for (auto* c : headerComponents())
            if (c != nullptr && c->getBounds().contains (p)) return c;
        return nullptr;
    }

    juce::String headerNameFor (juce::Component* c) const
    {
        if (c == settingsButton) return "header.settings";
        if (c == helpButton)     return "header.help";
        if (c == randomButton)   return "header.dice";
        if (c == undoRedo)       return "header.undo";
        if (c == abButton)       return "header.ab";
        if (c == resetButton)    return "header.reset";
        return {};
    }

    /** Applies the stored header rects exactly as they are. The buttons are
        laid out right to left, so they are applied in that order: applying in
        declaration order let a later button overwrite the previous one and
        the saved order collapsed back to the default. */
    void applyHeaderFromLayout()
    {
        struct Pair { int x; juce::Component* c; juce::String name; };
        std::vector<Pair> order;
        for (auto* c : headerComponents())
        {
            if (c == nullptr) continue;
            const auto n = headerNameFor (c);
            if (! layout.has (n)) continue;
            order.push_back ({ layout.get (n, c->getBounds()).getX(), c, n });
        }
        std::sort (order.begin(), order.end(),
                   [] (const Pair& a, const Pair& b) { return a.x > b.x; });
        for (auto& p : order)
            p.c->setBounds (layout.get (p.name, p.c->getBounds()));
    }

    void setLayoutRect (const juce::String& name, juce::Rectangle<int> r)
    {
        auto snapped = Grid::snap (r);
        layout.set (name, snapped);
        for (auto* c : headerComponents())
            if (c != nullptr && headerNameFor (c) == name) c->setBounds (snapped);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (theme.bg);
        // The header is drawn by the same code as in any SurgeUI plugin: its
        // geometry and pixels come from HIG, not from this file. It is not drawn
        // in layout mode: the editor's band occupies the same top 26 px and the
        // title peeked out from under it, cut off.
        if (! layoutMode)
            SurgeHeader::drawChrome (g, { 0, 0, getWidth(), HIG::headerHeight },
                                     theme, kAppTitle, kAppSubtitle);

        // stage
        auto s = stageArea.toFloat();
        g.setColour (theme.glass.withAlpha (0.95f));
        g.fillRoundedRectangle (s, 8.0f);
        g.setColour (theme.stroke); g.drawRoundedRectangle (s, 8.0f, 1.0f);
        g.setColour (theme.textDim); g.setFont (10.0f);
        g.drawText ("STAGE", s.reduced (14, 8), juce::Justification::topLeft);
        const auto cy = s.getCentreY();
        g.setColour (theme.stroke.withAlpha (0.7f));
        g.drawLine (s.getX() + 40, cy, s.getRight() - 40, cy);
        const auto x = s.getCentreX() + std::sin (stagePhase * 2 * juce::MathConstants<float>::pi) * s.getWidth() * 0.4f;
        g.setColour (theme.text); g.fillEllipse (x - 8, cy - 8, 16, 16);
        g.setColour (theme.text.withAlpha (0.25f)); g.drawEllipse (x - 14, cy - 14, 28, 28, 2.0f);

        // panels are ModulePanel components — they draw their own strip
        // EQ panel + keyboard panel
        auto e = eqArea.toFloat();
        g.setColour (theme.panel);
        g.fillRoundedRectangle (e, 9.0f);
        g.setColour (theme.stroke); g.drawRoundedRectangle (e.reduced (0.5f), 9.0f, 1.0f);
        auto k = kbArea.toFloat();
        g.setColour (theme.panel);
        g.fillRoundedRectangle (k, 9.0f);
        g.setColour (theme.stroke); g.drawRoundedRectangle (k.reduced (0.5f), 9.0f, 1.0f);
        // played notes — a dot lights up on the stage
        g.setColour (theme.info.withAlpha (heldNotes.countNumberOfSetBits() > 0 ? 0.9f : 0.0f));
        g.fillEllipse (stageArea.toFloat().getCentreX() - 18, stageArea.toFloat().getY() + 12, 8, 8);

        // bottom
        auto b = bottomArea.toFloat();
        g.setColour (theme.panel);
        g.fillRoundedRectangle (b, 9.0f);
        g.setColour (theme.stroke); g.drawRoundedRectangle (b.reduced (0.5f), 9.0f, 1.0f);

    }

    void resized() override
    {
        if (overlay) overlay->setBounds (getLocalBounds());

        // Order matters: buildDefaultModel() clears the model, so the header
        // appends its nodes AFTER it. buildHeader() used to be called first,
        // model.clear() erased header.*, and the buttons vanished.
        //
        // The model is rebuilt on every window size change, unless the layout
        // came from a file. It used to be built once — at the first, not yet
        // final size — and the blocks kept that window's width forever: controls
        // 832 against stage 1132. Hence the "insane sizes" and overlaps.
        if (! layoutFileLoaded)
            buildDefaultModel();
        else if (model.empty())
            buildDefaultModel();
        buildHeader();
        placeFromModel();

        // A safeguard against sticking to the right edge. The recomputation in
        // the model depends on the previous pass's scale and gives a different
        // result on resize, while the buttons ended up at the edge every time.
        // Here the margin is checked in screen pixels and, if missing, the whole
        // action group is shifted.
        {
            int maxRight = 0;
            for (auto* c : headerComponents())
                if (c != nullptr && c->isVisible())
                    maxRight = juce::jmax (maxRight, c->getRight());

            const int limit = getWidth() - HIG::headerPadding;
            if (maxRight > limit)
            {
                const int d = maxRight - limit;
                for (auto* c : headerComponents())
                    if (c != nullptr)
                        c->setBounds (c->getBounds().translated (-d, 0));
            }
        }

        // The preset bar takes the free space between the title and the first
        // action. The actions' bounds are known after placeFromModel, so it is
        // measured here rather than in buildHeader.
        if (presetBar != nullptr)
        {
            const int x0 = HIG::titleX + HIG::titleWidth + 16;
            int clusterLeft = getWidth() - HIG::headerPadding;
            for (auto* c : headerComponents())
                if (c != nullptr && c->isVisible())
                    clusterLeft = juce::jmin (clusterLeft, c->getX());

            const int w = clusterLeft - 16 - x0;
            if (w >= 160)
            {
                presetBar->setBounds (x0, (HIG::headerHeight - 26) / 2, juce::jmin (420, w), 26);
                presetBar->setVisible (true);
            }
            else
            {
                presetBar->setVisible (false);
            }
        }

    }

    void timerCallback() override
    {
        // Alt changes while the mouse is still: poll, because keyStateChanged
        // is not delivered when the overlay does not own the focus.
        if (layoutMode && overlay != nullptr) overlay->pollAlt();

        // animate knobs: one bank, so the timer cannot forget a knob the way
        // a per-module loop did when a knob was added in only one place
        knobs.tick (1.0 / 30.0);
        if (dial != nullptr) dial->tick (1.0 / 30.0);

        // fake automation on Doppler depth to show the automation ring.
        // Important: refresh the controls only while the user is not touching
        // them, and never during a drag — otherwise the value "jumps".
        if (auto* param = proc.apvts.getParameter ("DopDepth"))
        {
            static float t = 0.0f;
            t += 1.0f / 30.0f;
            if (! modules[2].knobs[0]->isMouseButtonDown())
            {
                const float v = 0.5f + 0.5f * std::sin (t * 0.9f);
                param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
                modules[2].knobs[0]->setAutomationAmount (1.0f);
            }
            for (auto* b : binders)
                if (auto* s2 = b->getSliderIfAny(); s2 == nullptr || ! s2->isMouseButtonDown())
                    b->refreshFromParameter();
        }
        stagePhase += 0.004f;
        if (stagePhase > 1.0f) stagePhase -= 1.0f;
        repaint (stageArea);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        // The manager knows which presses belong to an opener (the gear, the
        // "?" button) and which are "outside": a press on a card itself is
        // that card's business, so it is not swallowed here.
        if (cards.handlePress (e))
            return;

        if (titleArea.contains (e.getPosition()))
            toggleAbout();
    }

    bool isAnyCardOpen() const
    {
        return cards.isAnyOpen();
    }

    void closeAllCards()
    {
        cards.closeAll();
        if (settingsButton != nullptr) settingsButton->setCardOpen (false);
    }

    void toggleSettings()
    {
        if (settingsCard->isVisible()) { hideSettings(); return; }
        showSettings();
    }

    static juce::Component* findByID (juce::Component* c, const juce::String& id)
    {
        if (c == nullptr) return nullptr;
        if (c->getComponentID() == id) return c;
        for (auto* child : c->getChildren())
            if (auto* hit = findByID (child, id)) return hit;
        return nullptr;
    }

    juce::Component* findTextEditor() const
    {
        return findByID (controlsPanel, "values.text.one");
    }

    void showSettings()
    {
        closeAllCards();
        if (settingsCard != nullptr) settingsCard->refreshThemeList();
        // The height comes from the layout: title 36, theme 28, switch 24, hints
        // 32 and 22, the Controls button 26, plus the card's insets and margins.
        // A hard-coded 200 px cut off the "Show all controls" button and the
        // Controls card could not be opened at all.
        cards.show (*settingsCard, *this, -1, 372);
        settingsButton->setCardOpen (true);
    }

    void showPresetCard()
    {
        if (presetCard == nullptr) return;
        if (presetCard->isVisible()) { hidePresetCard(); return; }

        closeAllCards();
        presetCard->refresh();
        cards.show (*presetCard, *this, 520, 190);
        presetCard->toFront (true);
    }

    void hidePresetCard()
    {
        if (presetCard != nullptr) cards.hide (*presetCard);
    }

    void hideSettings()
    {
        // Through the manager: it also clears the gear's highlight.
        if (settingsCard != nullptr) cards.hide (*settingsCard);
        settingsButton->setCardOpen (false);
    }

    /** Header layout on the grid: right to left from the window's right edge.
        Buttons take 5 cells, the gap is 1 cell, a group break is 2 cells. */
    /** The header is part of the scaled model: buttons and title in base
        coordinates, then multiplied by lastScale together with the blocks.
        Otherwise in a compressed window the title and the button group lived in
        their own scale and ran into each other. */
    void buildHeader()
    {
        const auto win = headerBaseRect();
        const int size = HIG::buttonSize;
        const int gap  = HIG::buttonGap;
        const int inset = HIG::buttonInsetY;

        // Two rows. The second row is used only when the action row does not fit
        // between the title/presets and the right margin. The buttons are not
        // hidden nor shrunk further — wrapping reads as a second line, not as an
        // element disappearing.
        const int titleRight = HIG::titleX + HIG::titleWidth;
        int rowY[2] = { inset, inset + size + HIG::actionRowGap };

        auto place = [&] (const juce::String& name, juce::Component*, int w)
            {
                // If this place goes left of the title, move to row 2.
                int row = 0;
                if (headerCursorX - w < titleRight + gap)
                {
                    row = 1;
                    if (! row2Started)
                    {
                        headerCursorX = juce::roundToInt (((float) getWidth()
                                                          - (float) HIG::headerPadding)
                                                          / (lastScale > 0.01f ? lastScale : 1.0f));
                        headerCursorX = (headerCursorX / Grid::cell) * Grid::cell;
                        row2Started = true;
                    }
                }

                auto r = juce::Rectangle<int> (headerCursorX - w, rowY[row], w, size);
                putNode (name, r, {}, 0, 0, false);
                headerCursorX = r.getX() - gap;
            };

        // The title and subtitle are model nodes so the editor sees them and so
        // they scale with everything else. Exists() keeps an edit made in
        // layout.json from being overwritten on resize.
        if (! model.has ("title"))
            putNode ("title", Defaults::titleArea(), {}, 4, 4, false);

        // The right margin is 24 screen pixels: divide by the model scale,
        // otherwise 24*sc remains after multiplication and the row sticks to the edge.
        headerCursorX = juce::roundToInt (((float) getWidth() - (float) (HIG::headerPadding
                                                                            + Grid::cell))
                                          / (lastScale > 0.01f ? lastScale : 1.0f));
        headerCursorX = (headerCursorX / Grid::cell) * Grid::cell;
        row2Started = false;
        juce::Logger::writeToLog ("header: W=" + juce::String (getWidth())
                                  + " scale=" + juce::String (lastScale, 4)
                                  + " scaleW=" + juce::String (lastScaleW, 4)
                                  + " cursor=" + juce::String (headerCursorX)
                                  + " rightScreen=" + juce::String (headerCursorX * lastScale, 1));

        // Icon buttons (gear, "?", DICE) draw their tile across the whole
        // component width, while SplitButton and ABCompare inset theirs, so at one
        // step their gap came out half as wide. This addition evens out the
        // clearance between tiles: 14 px, as for Undo/Redo and A/B.
        const int iconGapExtra = 8;

        place ("header.settings", settingsButton, size);
        headerCursorX -= iconGapExtra;
        place ("header.help",     helpButton,     size);
        headerCursorX -= iconGapExtra;
        place ("header.dice",     randomButton,   size);

        // One step for every button: groupGap used to be added between groups,
        // making the A/B ↔ Undo gap wider than the rest.
        place ("header.undo", undoRedo, size * 2);
        headerCursorX -= gap;

        // AB is three squares in a row: A, arrow, B. The width comes from the
        // same size/gap as single buttons, so the row stays even.
        const int abW = size * 3 + gap * 2;
        {
            auto r = juce::Rectangle<int> (headerCursorX - abW, inset, abW, size);
            putNode ("header.ab", r, {}, 0, 0, false);
            headerCursorX = r.getX() - gap;
        }

        place ("header.reset", resetButton, size);
    }

    int headerCursorX = 0;
    bool row2Started = false;

    /** The header's base rectangle in model coordinates (unscaled). */
    juce::Rectangle<int> headerBaseRect() const
    {
        const float s = (lastScale > 0.01f ? lastScale : 1.0f);
        return { 0, 0, juce::roundToInt ((float) getWidth() / s),
                 juce::roundToInt ((float) getHeight() / s) };
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        // Layout editor shortcut: Ctrl+Alt+L (Command on macOS). A bare L was
        // too easy to hit — a stray keypress switched the whole UI into an
        // editing state. This combination collides with nothing here: arrows
        // move values, Ctrl+Z undoes, R resets, space/Return press buttons.
        // In a build without layout.json beside the program the shortcut is
        // off: the editor is then reachable only from Settings.
        // Ctrl+Shift+E: Ctrl+Alt+L is the desktop's screen lock and never
        // reaches the app. E for "edit", free here: arrows move values,
        // Ctrl+Z undoes, R resets, Space/Return press buttons.
        {
            // The shortcut exists only where layout.json lives: in a release
            // without the file the editor folds into the settings card.
            const auto mods = k.getModifiers();
            if (k.getKeyCode() == 'E' && mods.isCtrlDown() && mods.isShiftDown()
                && ! mods.isAltDown())
            { toggleLayoutMode(); return true; }
        }
        if (k.getTextCharacter() == '?') { toggleHelp(); return true; }
        if (k == juce::KeyPress::escapeKey && layoutMode) { toggleLayoutMode(); return true; }
        if (k == juce::KeyPress::escapeKey && cards.handleKey (k)) return true;
        return false;
    }

    /** Packing the header row: the buttons that exist keep their right-to-left
        order but without the gaps where this header has no button. The layout
        changes only on the Pack command, so loading the file alone never
        reshuffles anything under the user's hands.

        The order runs from the right edge to the left, as drawn in the header. */
    void packHeader()
    {
        struct Slot { const char* name; juce::Component* c; };
        const Slot order[] = {
            { "header.settings", settingsButton },
            { "header.help",     helpButton },
            { "header.dice",     randomButton },
            { "header.undo",     undoRedo },
            { "header.ab",       abButton },
            { "header.reset",    resetButton },
        };

        // Only buttons that really exist in the header: the button code is left
        // alone, and a missing component is exactly "this header has no such button".
        std::vector<Slot> present;
        for (const auto& s : order)
            if (s.c != nullptr && s.c->isVisible())
                present.push_back (s);

        if (present.empty()) return;

        const int winW   = headerBaseRect().getWidth();
        const int inset  = Defaults::buttonInsetY;
        const int gap    = Defaults::buttonGap;
        const int groupG = Defaults::groupGap;

        // Row groups: singletons (settings, help, dice), then undo/redo, then AB,
        // then reset. The group gap goes on a group boundary and this is the only
        // place it is set — otherwise skipping a separator button lost the gap
        // and the row "stuck together".
        auto groupOf = [] (const juce::String& n) -> int
        {
            if (n == "header.undo" || n == "header.redo") return 1;
            if (n == "header.ab")   return 2;
            if (n == "header.reset") return 3;
            return 0;
        };

        // Counted from the right edge exactly as in buildHeader(): same margins
        // and gaps, so after packing the row matches the default one.
        int cursor = (winW - Defaults::headerPadding) / Grid::cell * Grid::cell;

        for (size_t i = 0; i < present.size(); ++i)
        {
            const auto& s = present[i];
            const juce::String name (s.name);
            const int w = s.c->getWidth() > 0 ? s.c->getWidth() : Defaults::buttonSize;

            if (i > 0)
            {
                const int gPrev = groupOf (juce::String (present[i - 1].name));
                const int gHere = groupOf (name);
                cursor -= (gHere != gPrev) ? (groupG - gap) : 0;
            }

            const juce::Rectangle<int> r (cursor - w, inset, w, Defaults::buttonSize);
            if (layout.has (name))
                layout.set (name, r, layout.anchorOf (name), winW);
            else
                layout.set (name, r, LayoutItem::Anchor::topRight, winW);

            s.c->setBounds (r);
            cursor = r.getX() - gap;
        }

        juce::Logger::writeToLog ("header packed: " + juce::String ((int) present.size())
                                  + " buttons from the right edge");
        repaint();
    }

    void exportHtmlMockup()
    {
        // Same page for every plugin on SurgeUI: elements are the model's
        // nodes, the title is a label carrying the real HIG font size, and
        // the header is a block so its height can be adjusted on the page.
        std::vector<LayoutHtmlItem> items;

        auto add = [&items] (const juce::String& name, const juce::String& kind,
                             const juce::String& text, juce::Rectangle<int> r,
                             float font = 0.0f)
        {
            LayoutHtmlItem it;
            it.name = name;
            it.kind = kind;
            it.caption = text;
            it.text = text;
            it.fontSize = font;
            it.fallback = r;
            items.push_back (it);
        };

        add ("header", "block", "header", { 0, 0, getWidth(), Defaults::headerHeight });

        const auto ta = Defaults::titleArea();
        add ("title", "label", kAppTitle, ta,
             (float) Defaults::titleFontFor (ta.getHeight()).getHeight());

        for (auto& n : model.all())
        {
            if (n.name == "title") continue;
            auto r = n.rect;
            if (auto* c = headerItemFor (n.name))
                r = c->getBounds();
            else if (n.name == "stage") r = stageArea;
            else if (n.name == "eq")    r = eqArea;
            else if (n.name == "kb")    r = kbArea;
            else if (n.name == "bottom") r = bottomArea;

            const auto kind = n.name.startsWith ("header.") ? juce::String ("block")
                            : juce::String ("block");
            const auto caption = n.name.startsWith ("header.")
                ? n.name.fromFirstOccurrenceOf (".", false, false) : n.name;
            add (n.name, kind, caption, r);
        }

        // Cards are items too: a frame plus its controls. addCard reads the
        // card's children at export time, so a card that was never shown still
        // yields the real coordinates of its fields.
        auto addCardItems = [&] (const juce::String& name, const juce::String& caption,
                                 const juce::Component& card)
        {
            items.push_back (cardItem (name, caption, card));
            appendCardChildren (name, card, items);
        };
        if (settingsCard != nullptr) addCardItems ("card.Settings", "Settings", *settingsCard);
        if (aboutCard != nullptr)    addCardItems ("card.About", "About", *aboutCard);
        if (helpCard != nullptr)     addCardItems ("card.Help", "Help", *helpCard);

        // The same page goes together with layout.json, so pressing Apply on
        // the page and reopening the program draws exactly what is exported.
        // Both halves come from one call: the page cannot describe a layout
        // the editor does not have.
        const auto file = LayoutHtml::findOrCreatePath ("surgeui-layout.html", "SurgeUIDemo");
        LayoutHtml::writeDesign (file.getFullPathName(), items,
                                 { getWidth(), getHeight() },
                                 ThemeManager::get().getTheme(), kAppTitle, layout);
        juce::Logger::writeToLog ("layout page: " + file.getFullPathName());
        repaint();
    }

    /** One card as page items: its frame plus its controls, taken through
        LayoutDesigner so child coordinates are computed exactly as for any other
        item (local + the card's position). */
    LayoutHtmlItem cardItem (const juce::String& name, const juce::String& caption,
                             const juce::Component& card)
    {
        LayoutHtmlItem it;
        it.name = name;
        it.kind = "card";
        it.caption = caption;
        it.text = caption;
        it.fallback = card.getBounds();
        return it;
    }

    /** A card's children laid out in screen coordinates. */
    static void appendCardChildren (const juce::String& prefix,
                                    const juce::Component& card,
                                    std::vector<LayoutHtmlItem>& out)
    {
        const auto origin = card.getBounds();
        for (auto* c : card.getChildren())
        {
            if (c == nullptr || ! c->isVisible()) continue;
            const auto r = c->getBounds();
            if (r.getWidth() <= 0 || r.getHeight() <= 0) continue;

            LayoutHtmlItem it;
            const auto leaf = c->getName().isNotEmpty() ? c->getName() : juce::String ("child");
            it.name = prefix + "." + leaf.fromLastOccurrenceOf (".", false, false);
            it.kind = "block";
            it.caption = it.name.fromLastOccurrenceOf (".", false, false);
            it.text = it.caption;
            it.fallback = r.translated (origin.getX(), origin.getY());
            out.push_back (it);
        }
    }

    juce::Component* headerItemFor (const juce::String& name) const
    {
        for (auto* c : headerComponents())
            if (c != nullptr && headerNameFor (c) == name) return c;
        return nullptr;
    }

    void exportLayout()
    {
        for (auto* c : headerComponents())
            if (c != nullptr) layout.set (headerNameFor (c), c->getBounds());

        const auto off = layout.offGridItems();
        // Write back where the file was loaded from, or beside the program.
        auto path = layout.getFile();
        if (path == juce::File() || ! path.getParentDirectory().isDirectory())
            path = LayoutStore::findOrCreatePath ("layout.json", "SurgeUIDemo");
        layout.setFile (path);
        const bool ok = layout.save();
        juce::Logger::writeToLog (ok ? ("layout.json saved: " + path.getFullPathName())
                                       + (off.isEmpty() ? "" : ", off grid: " + off.joinIntoString (", "))
                                     : "layout.json could not be written");
        repaint();
    }

    void cancelDice()
    {
        if (! hasDiceSave) return;
        proc.apvts.replaceState (savedForDice.createCopy());
        for (auto* b : binders) b->refreshFromParameter();
        hasDiceSave = false;
    }

    void refreshAll()
    {
        for (auto* b : binders) b->refreshFromParameter();
        repaint();
    }

    /** Show slot 0 (A) or 1 (B), saving the current edits first. */
    void selectSlot (int slot)
    {
        saveActiveSlot();
        activeSlot = juce::jlimit (0, 1, slot);
        proc.apvts.replaceState (slots[activeSlot].createCopy());
        abButton->setActive (activeSlot);
        refreshAll();
    }

    /** Copy the active slot to the other one and switch to it. */
    void copyActiveToOther()
    {
        // A/B as described: "copy the settings from the selected slot to the
        // other one". The selection does not change — otherwise the copy and the
        // switch look like one action and it is unclear what happened.
        saveActiveSlot();
        const int other = 1 - activeSlot;
        slots[(size_t) other] = slots[(size_t) activeSlot].createCopy();

        // FabFilter: Copy copies the active state into the inactive one and STAYS
        // on the current slot; only the A/B button switches. The action is shown
        // by a flash of the receiving slot (the values may be identical).
        abButton->flashInactive();
        juce::Logger::writeToLog ("ab-copy: " + juce::String (activeSlot ? "B" : "A")
                                  + " -> " + juce::String (other ? "B" : "A"));
    }

    void saveActiveSlot()
    {
        slots[(size_t) activeSlot] = proc.apvts.copyState();
    }

    /** Undo/redo buttons show when an action is unavailable. */
    void updateUndoState()
    {
        if (undoRedo != nullptr)
        {
            undoRedo->setLeftEnabled  (proc.undo.canUndo());
            undoRedo->setRightEnabled (proc.undo.canRedo());
        }
    }

    void resetAll()
    {
        for (auto* b : binders) b->resetToDefault();
    }

    void randomize()
    {
        // remember the state for undo and for cancelling the dice
        savedForDice = proc.apvts.copyState();
        hasDiceSave = true;
        if (randomButton != nullptr) randomButton->roll();
        juce::Random r;
        for (auto* b : binders)
            if (auto* p = b->getParameter())
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (r.nextFloat());
                p->endChangeGesture();
                b->refreshFromParameter();
            }

    }

    void toggleHelp()
    {
        if (helpCard != nullptr && helpCard->isVisible()) { helpCard->setVisible (false); return; }
        showHelp();
    }

    void showHelp()
    {
        if (aboutCard->isVisible()) hideAbout();
        if (helpCard == nullptr)
        {
            helpCard = new HelpCard();
            cards.add (*helpCard);
            addChildComponent (helpCard);
        }
        cards.show (*helpCard, *this, -1, 240);
    }

    void toggleAbout()
    {
        if (aboutCard->isVisible()) hideAbout(); else showAbout();
    }

    void showAbout()
    {
        if (helpCard != nullptr && helpCard->isVisible()) hideHelp();
        cards.show (*aboutCard, *this, -1, aboutCard->preferredHeight());
    }

    void hideAbout() { if (aboutCard) cards.hide (*aboutCard); }
    void hideHelp()  { if (helpCard) cards.hide (*helpCard); }

private:
    DemoProcessor& proc;
    SurgeLookAndFeel lnf;
    Theme theme = Theme::defaultTheme();

    juce::Rectangle<int> titleArea;
    juce::ValueTree savedForDice;
    std::array<juce::ValueTree, 2> slots;
    int activeSlot = 0;
    bool hasDiceSave = false;
    juce::Rectangle<int> helpButtonArea, diceButtonArea;
    juce::TextButton* helpButton = nullptr;
    SettingsButton* settingsButton = nullptr;

    /** Presets: the same bar as in any SurgeUI plugin. The demo keeps its own
        bank of factory presets so it is visible how the bar works. */
    std::unique_ptr<surge::PresetManager> presets;
    std::unique_ptr<surge::PresetBar> presetBar;
    std::unique_ptr<surge::PresetCard> presetCard;
    juce::TooltipWindow* tooltip = nullptr;
    HelpCard* helpCard = nullptr;
    /** One manager for every card: one open at a time, click outside and Esc
        close, and the gear does not close and reopen its own card. */
    CardManager cards;
    /** Every animated knob on screen: the 30 Hz timer, the layout pass and the
        design export all read this one list. Adopted knobs stay owned by the
        modules, the bank only ticks and lists them. */
    surge::KnobBank knobs;
    ControlsPage* controlsPanel = nullptr;
    juce::Rectangle<int> controlsArea;

    // Layout mode: a grid overlay, header items dragged with the mouse, and
    // coordinates snapped to Grid::cell and written to layout.json.
    LayoutStore layout { "layout.json" };
    LayoutModel model;
    float lastScale = 1.0f;
    float lastScaleW = 1.0f;
    float lastScaleH = 1.0f;
    /** Content shifts made with the mouse in the editor:
        "panel.N" -> "knob.0" -> offset. They survive resized(). */
    std::map<juce::String, std::map<juce::String, juce::Point<int>>> panelShift;
    /** Last panel size: contents are rebuilt only when it changes. */
    std::array<juce::Point<int>, 3> lastPanelSize {};
    std::unique_ptr<LayoutOverlay> overlay;
    /** Groups the user moved by hand: the cascade leaves them alone. */
    bool layoutMode = false;
    /** Inner rects dragged by hand, keyed "panel.N.knob.I" and so on. They
        survive resized(), which rebuilds everything else. */

    /** Last pointer position in editor coordinates, for layoutItems(). */
    juce::Point<int> lastMouse { -10000, -10000 };
    /** True when layout.json was read on start. Only then the editor is a
        production-capable feature; without the file it stays in demo builds
        behind the Settings switch and the shortcut. */
    bool layoutFileLoaded = false;
    bool applyStoredLayoutPending = false;
    /** Size the layout was resolved for; resized() re-applies at another one. */
    juce::Point<int> initialLayoutSize { 0, 0 };
    SettingsCard* settingsCard = nullptr;
    SplitButton* undoRedo = nullptr;
    ABCompare* abButton = nullptr;

    std::array<Module, 3> modules {};
    HarmonicDial* dial = nullptr;
    juce::TextButton* dialButton = nullptr;
    juce::Label* dialLabel = nullptr;
    juce::Rectangle<int> stageArea, bottomArea, eqArea, kbArea, dialArea;
    std::array<juce::Rectangle<int>, 3> panelAreas;

    std::array<juce::Slider*, 3> sliders {};
    juce::ToggleButton* syncSwitch = nullptr;
    juce::TextButton* resetButton = nullptr;
    DiceButton* randomButton = nullptr;
    AboutCard* aboutCard = nullptr;
    juce::OwnedArray<ParameterBinder> binders;
    PianoKeyboard* keyboard = nullptr;
    EqCurve* eq = nullptr;
    juce::Label* eqLabel = nullptr;
    juce::Label* kbLabel = nullptr;
    std::array<bool, 128> markedKeys {};
    juce::BigInteger heldNotes;

    float stagePhase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DemoEditor)
};

juce::AudioProcessorEditor* DemoProcessor::createEditor() { return new DemoEditor (*this); }

// ---------------------------------------------------------------------------
class DemoApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "SurgeUIDemo"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String&) override
    {
        processor = std::make_unique<DemoProcessor>();
        window = std::make_unique<MainWindow> (getApplicationName(),
                                               std::make_unique<DemoEditor> (*processor));
    }
    void shutdown() override { window.reset(); processor.reset(); }
    void systemRequestedQuit() override { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow (juce::String name, std::unique_ptr<juce::Component> c)
            : DocumentWindow (name, juce::Colour (0xff111110), juce::DocumentWindow::closeButton)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (c.release(), true);
            setResizable (true, true);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

private:
    std::unique_ptr<DemoProcessor> processor;
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (DemoApp)
