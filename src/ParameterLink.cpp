#include <SurgeUI/ParameterLink.h>

namespace surge
{
ParameterLink::ParameterLink (juce::AudioProcessorValueTreeState& state, juce::String paramID)
    : apvts (state), param (state.getParameter (paramID))
{
    jassert (param != nullptr);
}

void ParameterLink::attach (juce::Slider& control, Role role)
{
    entries.push_back ({ &control, nullptr, role });

    control.onValueChange = [this, &control]
    {
        const auto it = std::find_if (entries.begin(), entries.end(),
                                      [&control] (const Entry& e) { return e.slider == &control; });
        if (it == entries.end() || it->role != Role::primary) return;

        // A value arriving from the parameter must not be written back: that
        // echo is what made a dial jump back under the mouse.
        if (updating) return;
        write (control.getValue());
    };
}

void ParameterLink::attach (juce::Button& control, Role role)
{
    entries.push_back ({ nullptr, &control, role });

    control.onClick = [this, &control]
    {
        const auto it = std::find_if (entries.begin(), entries.end(),
                                      [&control] (const Entry& e) { return e.button == &control; });
        if (it == entries.end() || it->role != Role::primary) return;
        if (updating) return;
        write (control.getToggleState() ? 1.0 : 0.0);
    };
}

void ParameterLink::detach()
{
    entries.clear();
}

bool ParameterLink::isUserDragging() const
{
    for (const auto& e : entries)
        if (e.role == Role::primary && e.slider != nullptr
            && (e.slider->isMouseButtonDown() || e.slider->isMouseOverOrDragging()))
            return true;
    return false;
}

double ParameterLink::currentValue() const
{
    if (param == nullptr) return 0.0;
    return (double) param->convertFrom0to1 (param->getValue());
}

void ParameterLink::write (double value)
{
    if (param == nullptr) return;

    const juce::ScopedValueSetter<bool> guard (updating, true);
    const auto norm = param->convertTo0to1 ((float) value);
    param->beginChangeGesture();
    param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, norm));
    param->endChangeGesture();

    if (onChange) onChange (value);
}

void ParameterLink::setValue (double value)
{
    write (value);
    pushToControls (value);
}

void ParameterLink::pushToControls (double value)
{
    const juce::ScopedValueSetter<bool> guard (updating, true);

    for (auto& e : entries)
    {
        if (e.slider != nullptr)
        {
            if (e.slider->isMouseButtonDown()) continue;   // never fight the hand
            e.slider->setValue (value, juce::dontSendNotification);
        }
        if (e.button != nullptr)
            e.button->setToggleState (value > 0.5, juce::dontSendNotification);
    }
}

void ParameterLink::refresh()
{
    if (param == nullptr || updating) return;

    // While a primary control is held the parameter is mid-gesture: reading it
    // back now would push a stale value into the hand that is dragging.
    if (isUserDragging()) return;

    const auto value = currentValue();
    pushToControls (value);

    if (onChange) onChange (value);
}
} // namespace surge
