#include "SurgeUI/LayoutModel.h"

namespace surge
{
void LayoutModel::clear()
{
    nodes.clear();
    overflowNotes.clear();
}

void LayoutModel::set (LayoutNode node)
{
    node.rect = Grid::snap (node.rect);
    node.rect.setSize (juce::jmax (node.minW * Grid::cell, node.rect.getWidth()),
                       juce::jmax (node.minH * Grid::cell, node.rect.getHeight()));

    if (! node.parent.isEmpty())
        if (const auto* p = find (node.parent))
            node.rect = node.rect.constrainedWithin (p->rect);

    for (auto& n : nodes)
        if (n.name == node.name) { n = node; sortNodes(); return; }

    nodes.push_back (node);
    sortNodes();
}

void LayoutModel::setRect (const juce::String& name, juce::Rectangle<int> r)
{
    for (auto& n : nodes)
    {
        if (n.name != name) continue;
        n.rect = Grid::snap (r);
        n.rect.setSize (juce::jmax (n.minW * Grid::cell, n.rect.getWidth()),
                        juce::jmax (n.minH * Grid::cell, n.rect.getHeight()));
        if (! n.parent.isEmpty())
            if (const auto* p = find (n.parent))
                n.rect = n.rect.constrainedWithin (p->rect);
        return;
    }
}

const LayoutNode* LayoutModel::find (const juce::String& name) const
{
    for (auto& n : nodes)
        if (n.name == name) return &n;
    return nullptr;
}

juce::Rectangle<int> LayoutModel::rectOf (const juce::String& name, juce::Rectangle<int> fallback) const
{
    if (const auto* n = find (name)) return n->rect;
    return fallback;
}

std::vector<const LayoutNode*> LayoutModel::childrenOf (const juce::String& parent) const
{
    std::vector<const LayoutNode*> out;
    for (auto& n : nodes)
        if (n.parent == parent) out.push_back (&n);
    return out;
}

void LayoutModel::sortNodes()
{
    // Parents before children: a child is clamped against a parent that must
    // already exist in the list.
    std::stable_sort (nodes.begin(), nodes.end(), [] (const LayoutNode& a, const LayoutNode& b)
    {
        const bool aTop = a.parent.isEmpty(), bTop = b.parent.isEmpty();
        if (aTop != bTop) return aTop;
        return a.parent < b.parent;
    });
}
} // namespace surge
