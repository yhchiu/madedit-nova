#ifndef MADEDIT_REGIONS_H
#define MADEDIT_REGIONS_H

#include "MadDocument.h"
#include <algorithm>
#include <memory>

enum class MadAffinity { Left, Right };

struct MadAnchor
{
    wxFileOffset pos;
    MadAffinity affinity = MadAffinity::Right;

    void Apply(const MadByteChange &change)
    {
        if (pos < change.position) return;
        if (pos > change.position + change.removed)
            pos += change.inserted - change.removed;
        else if (change.removed && pos == change.position + change.removed)
            pos = change.position + change.inserted;
        else
            pos = change.position + (affinity == MadAffinity::Right ? change.inserted : 0);
    }
};

struct MadRegion
{
    wxFileOffset begin, end; // [begin, end)

    void Apply(const MadByteChange &change)
    {
        MadAnchor first{begin, MadAffinity::Left}, last{end};
        first.Apply(change);
        last.Apply(change);
        begin = first.pos;
        end = last.pos;
    }
};

struct MadDirectedRegion
{
    MadRegion range;
    bool reversed;
    wxFileOffset Start() const { return reversed ? range.end : range.begin; }
    wxFileOffset Finish() const { return reversed ? range.begin : range.end; }
};

struct MadSelectionSet
{
    std::vector<MadDirectedRegion> items;
    size_t primary = 0;

    // Merge true overlaps and duplicate carets. A caret at a boundary
    // remains distinct, just like two adjacent matches. A merged range
    // keeps the primary direction or, otherwise, the leftmost direction.
    bool Normalize()
    {
        if (primary >= items.size()) return false;
        for (const auto &item : items)
            if (item.range.begin < 0 || item.range.begin > item.range.end) return false;
        const auto active = items[primary];
        std::sort(items.begin(), items.end(), [](const auto &a, const auto &b) {
            if (a.range.begin != b.range.begin) return a.range.begin < b.range.begin;
            if (a.range.end != b.range.end) return a.range.end < b.range.end;
            return a.reversed < b.reversed;
        });
        size_t count = 0;
        for (const auto item : items)
        {
            const auto range = item.range;
            if (count && (range.begin < items[count - 1].range.end ||
                (range.begin == range.end && items[count - 1].range.begin == range.begin)))
                items[count - 1].range.end = std::max(range.end, items[count - 1].range.end);
            else
                items[count++] = item;
            if (range.begin == active.range.begin && range.end == active.range.end)
            {
                primary = count - 1;
                items[primary].reversed = active.reversed;
            }
        }
        items.resize(count);
        return true;
    }
};

// Share immutable byte positions across previews and history, never line iterators.
using MadSelections = std::shared_ptr<const MadSelectionSet>;

struct MadTextMarks
{
    // Sorted, disjoint matches. Empty ranges are drawn as a small tick.
    std::vector<MadRegion> ranges;
    size_t current = size_t(-1);
};

#endif
