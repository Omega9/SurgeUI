#include <SurgeUI/PresetBar.h>
#include <SurgeUI/SurgeLookAndFeel.h>

namespace surge
{
PresetBar::PresetBar (PresetManager& manager) : presets (manager)
{
    addAndMakeVisible (step);
    addAndMakeVisible (save);
    addAndMakeVisible (exp);
    addAndMakeVisible (box);

    // The name itself opens the preset plate. The combo keeps the drop-down;
    // this layer only reports a plain click on the name's text area.
    nameHit.onClick = [this] { if (onNameClicked) onNameClicked(); };
    addAndMakeVisible (nameHit);

    step.setTooltip ("Previous / next preset");
    step.setTitle ("Previous / next preset");
    save.setTooltip ("Save the current sound as a user preset");
    exp.setTooltip ("Export this preset as a .vstpreset for the host browser");

    step.onLeft  = [this] { presets.previous(); refresh(); };
    step.onRight = [this] { presets.next();     refresh(); };

    box.onChange = [this]
    {
        const int index = box.getSelectedId() - 1;
        if (index >= 0) presets.load (index);
    };

    save.onClick = [this]
    {
        if (onSaveRequested) { onSaveRequested(); return; }

        // Default path when the plugin does not override it: a small text
        // entry in the bar's own alert window.
        auto* aw = new juce::AlertWindow ("Save preset", "Name for this sound:",
                                          juce::MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("name", presets.getName (presets.getCurrent()), "Name:");
        aw->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int r)
        {
            if (r == 1)
            {
                presets.saveUser (aw->getTextEditorContents ("name"));
                refresh();
            }
        }), true);
    };

    exp.onClick = [this] { if (onExportRequested) onExportRequested(); };

    presets.onChange = [this] (int) { refresh(); };
    applyTheme (ThemeManager::get().getTheme());
    ThemeManager::get().add (this);
    refresh();
}

PresetBar::~PresetBar() { ThemeManager::get().remove (this); }

void PresetBar::applyTheme (const Theme& t)
{
    theme = t;
    repaint();
}

void PresetBar::refresh()
{
    box.clear (juce::dontSendNotification);

    for (int i = 0; i < presets.getNumPresets(); ++i)
    {
        const auto name = presets.getName (i);
        box.addItem ((presets.isFactory (i) ? "" : "* ") + name, i + 1);
    }

    if (presets.getCurrent() >= 0)
        box.setSelectedId (presets.getCurrent() + 1, juce::dontSendNotification);
    else if (presets.getNumPresets() > 0)
        box.setSelectedId (1, juce::dontSendNotification);

    repaint();
}

void PresetBar::setShowSaveExport (bool shouldShow)
{
    if (showSaveExport == shouldShow) return;
    showSaveExport = shouldShow;

    save.setVisible (shouldShow);
    exp.setVisible (shouldShow);
    resized();
}

void PresetBar::setShowExport (bool shouldShow)
{
    if (showExport == shouldShow) return;
    showExport = shouldShow;
    exp.setVisible (shouldShow);
    resized();
}

void PresetBar::resized()
{
    auto r = getLocalBounds();
    // Одна плитка на обе стрелки: 52 px, половины по 26.
    step.setBounds (r.removeFromLeft (52).reduced (1));

    if (showExport)
        exp.setBounds (r.removeFromRight (52).reduced (2, 1));

    if (showSaveExport)
        save.setBounds (r.removeFromRight (64).reduced (2, 1));
    const auto boxRect = r.reduced (4, 1);
    box.setBounds (boxRect);

    // Leave the drop-down arrow (last 20 px) to the combo box.
    nameHit.setBounds (boxRect.withWidth (juce::jmax (0, boxRect.getWidth() - 20)));
}

void PresetBar::paint (juce::Graphics& g)
{
    // Just a caption: the combo box and buttons draw themselves through the
    // look and feel, so no plate is needed here.
    juce::ignoreUnused (g);
}
} // namespace surge
