#include <SurgeUI/ParameterBinder.h>

namespace surge
{
ParameterBinder::ParameterBinder (juce::AudioProcessorValueTreeState& s, const juce::String& id)
    : apvts (s), param (s.getParameter (id))
{
    jassert (param != nullptr);
    if (param != nullptr)
    {
        // keep the range ends; the mapping goes through the parameter itself
        // (convertTo0to1/convertFrom0to1) so the curve is taken into account
        const auto& nr = param->getNormalisableRange();
        boundRange = juce::NormalisableRange<double> ((double) nr.start, (double) nr.end,
                                                      (double) nr.interval);
        format.minValue = (double) nr.start;
        format.maxValue = (double) nr.end;
    }
}

void ParameterBinder::attach (juce::Slider& s, ValueFormat fmt)
{
    format = fmt;
    slider = &s;
    button = nullptr;
    combo = nullptr;
    s.addListener (this);
    // the control's scale equals the parameter's, otherwise a skewed range drifts
    s.setRange (boundRange.start, boundRange.end, boundRange.interval);
    s.setSkewFactor (1.0);
    s.setDoubleClickReturnValue (true, (double) param->convertFrom0to1 (param->getDefaultValue()));
    s.textFromValueFunction = [this] (double v) { return format.format (v); };
    s.valueFromTextFunction = [this] (const juce::String& t)
    { double v; return format.parse (t, v) ? v : (double) slider->getValue(); };
    refreshControl();
}

void ParameterBinder::attach (juce::Button& b)
{
    button = &b;
    slider = nullptr;
    combo = nullptr;
    b.addListener (this);
    refreshControl();
}

void ParameterBinder::attach (juce::ComboBox& c, juce::StringArray items)
{
    combo = &c;
    slider = nullptr;
    button = nullptr;
    c.addItemList (items, 1);
    c.addListener (this);
    refreshControl();
}

void ParameterBinder::detach()
{
    if (slider) slider->removeListener (this);
    if (button) button->removeListener (this);
    if (combo)  combo->removeListener (this);
    slider = nullptr; button = nullptr; combo = nullptr;
}

void ParameterBinder::refreshFromParameter()
{
    if (! updating)
        refreshControl();
}

void ParameterBinder::resetToDefault()
{
    if (param == nullptr) return;
    const auto def = param->getDefaultValue();
    param->beginChangeGesture();
    param->setValueNotifyingHost (def);
    param->endChangeGesture();
    refreshControl();
}

void ParameterBinder::pushToParameter (float normalised)
{
    if (param == nullptr || updating) return;
    param->beginChangeGesture();
    param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
    param->endChangeGesture();
}

void ParameterBinder::refreshControl()
{
    if (param == nullptr) return;
    const juce::ScopedValueSetter<bool> guard (updating, true);
    const auto norm = param->getValue();
    if (slider)
    {
        const auto shownValue = (double) param->convertFrom0to1 (norm);
        slider->setValue (shownValue, juce::dontSendNotification);
    }
    if (button)
        button->setToggleState (norm > 0.5f, juce::dontSendNotification);
    if (combo)
        combo->setSelectedItemIndex (juce::roundToInt (norm * juce::jmax (1, combo->getNumItems() - 1)),
                                     juce::dontSendNotification);
}

void ParameterBinder::sliderValueChanged (juce::Slider* s)
{
    if (updating || param == nullptr) return;
    const auto n = (double) param->convertTo0to1 ((float) s->getValue());
    pushToParameter ((float) n);
    if (onValueChanged) onValueChanged (s->getValue());
}

void ParameterBinder::buttonClicked (juce::Button* b)
{
    if (updating || param == nullptr) return;
    pushToParameter (b->getToggleState() ? 1.0f : 0.0f);
}

void ParameterBinder::comboBoxChanged (juce::ComboBox* c)
{
    if (updating || param == nullptr) return;
    const int n = juce::jmax (1, c->getNumItems() - 1);
    pushToParameter ((float) c->getSelectedItemIndex() / (float) n);
}
} // namespace surge
