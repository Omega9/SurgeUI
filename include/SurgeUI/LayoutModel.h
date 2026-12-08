#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include "SurgeUI/Grid.h"

namespace surge
{
/** Element of the layout model. `parent` names the container (e.g. "panel.0")
    or is empty for top-level items. `minCells` keeps contents usable when a
    block is shrunk. */
struct LayoutNode
{
    juce::String name;
    juce::String parent;
    juce::Rectangle<int> rect;     // pixels, snapped to Grid
    int minW = 1, minH = 1;        // in cells
    bool resizable = true;
    bool visible = true;
};

/** Single source of truth for the editor layout.

    The demo, the editor and the file all read and write this model; live
    components never provide coordinates. That is what removed frames drawn
    on some component's accidental zero-sized bounds: an element exists here
    or it does not exist at all.

    Invariants enforced by set():
      - rect is snapped to Grid;
      - width/height are at least minCells (and never 0);
      - a child is clamped inside its parent's rect when the parent exists. */
class LayoutModel
{
public:
    void clear();
    bool empty() const noexcept { return nodes.empty(); }

    /** Adds or replaces a node; returns false when the name is unknown to add. */
    void set (LayoutNode node);
    void setRect (const juce::String& name, juce::Rectangle<int> r);

    const LayoutNode* find (const juce::String& name) const;
    juce::Rectangle<int> rectOf (const juce::String& name, juce::Rectangle<int> fallback) const;

    /** All nodes, parents before children. */
    const std::vector<LayoutNode>& all() const noexcept { return nodes; }

    /** Children of `parent` (empty string = top level). */
    std::vector<const LayoutNode*> childrenOf (const juce::String& parent) const;

    /** True when a node of this name is known. */
    bool has (const juce::String& name) const { return find (name) != nullptr; }

    /** Notes a block whose contents do not fit; empty when everything fits. */
    juce::StringArray overflowNotes;

private:
    void sortNodes();
    std::vector<LayoutNode> nodes;
};
} // namespace surge
