#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace surge
{
/** Fixed zones with min/max, inner content laid out by FlexBox.
    Replaces magic constants in resized(). */
struct ZoneBounds
{
    int minHeight = 0, maxHeight = 0, weight = 0;
};

class ZoneLayout
{
public:
    void declare (const juce::String& name, ZoneBounds b);
    void setContentBox (juce::Rectangle<int> r);
    juce::Rectangle<int> operator[] (const juce::String& name) const;

    /** Scales the base design size to the window, keeping aspect for controls. */
    void setBaseSize (int baseW, int baseH) { baseW_ = baseW; baseH_ = baseH; }
    float getScale() const noexcept { return scale; }
    void recompute (juce::Rectangle<int> window);

    struct Item { juce::String name; ZoneBounds bounds; juce::Rectangle<int> area; };
    const std::vector<Item>& items() const noexcept { return zones; }

private:
    std::vector<Item> zones;
    juce::Rectangle<int> content;
    int baseW_ = 1180, baseH_ = 760;
    float scale = 1.0f;
};

/** Keyboard focus order and arrow-key stepping for any knob group. */
class FocusGroup : public juce::Component
{
public:
    explicit FocusGroup (int id) : groupId (id) { setWantsKeyboardFocus (false); }

    /** Walks children in z-order with Tab; arrows adjust by step. */
    bool keyPressed (const juce::KeyPress&) override;
    bool keyPressedInBox (const juce::KeyPress&, juce::Component&);

    double step = 0.01, pageStep = 0.1;
    int groupId;
};
} // namespace surge
