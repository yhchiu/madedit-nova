#ifndef MADEDIT_REGIONS_H
#define MADEDIT_REGIONS_H

#include "MadDocument.h"
#include <algorithm>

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

struct MadTextMarks
{
    // Sorted, disjoint matches. Empty ranges are drawn as a small tick.
    std::vector<MadRegion> ranges;
    size_t current = size_t(-1);
};

#endif
