#ifndef MADEDIT_MATCHES_H
#define MADEDIT_MATCHES_H

#include "MadRegions.h"

struct MadQuery
{
    wxString text;
    bool regex = false, caseSensitive = false, wholeWord = false;
    wxFileOffset from = -1, to = -1;

    bool operator==(const MadQuery &q) const
    {
        return text == q.text && regex == q.regex && caseSensitive == q.caseSensitive &&
               wholeWord == q.wholeWord && from == q.from && to == q.to;
    }
};

enum class MadScanState { Pending, Complete, Invalid, Stale, TooMany };

// Never retain an editor, line iterator or regex iterator across UI events.
struct MadMatchScan
{
    explicit MadMatchScan(MadQuery q = {}) : query(std::move(q)) {}
    MadQuery query;
    MadScanState state = MadScanState::Pending;
    MadDocumentId id = 0;
    std::uint64_t version = 0;
    wxFileOffset begin = 0, end = 0, next = 0;
    MadTextMarks marks;

    bool Current(const MadDocument &document) const
    {
        return id == document.Id() && version == document.Version();
    }
    const std::vector<MadRegion> *CompleteMatches(const MadDocument &document) const
    {
        if (state != MadScanState::Complete || !Current(document)) return nullptr;
        return &marks.ranges;
    }

    // The active range may be a caret or a selection. A zero-width hit
    // needs its own index to distinguish the next visit at the same caret.
    bool Select(const MadDocument &document, MadRegion active, bool previous)
    {
        if (query.text.empty() || !CompleteMatches(document) || marks.ranges.empty()) return false;
        auto &current = marks.current;
        const auto &matches = marks.ranges;
        if (active.begin == active.end && current < matches.size() &&
            matches[current].begin == active.begin && matches[current].end == active.end)
            current = (current + (previous ? matches.size() - 1 : 1)) % matches.size();
        else if (previous)
        {
            auto it = std::upper_bound(matches.begin(), matches.end(), active.begin,
                [](wxFileOffset p, MadRegion r) { return p < r.end; });
            current = it == matches.begin() ? matches.size() - 1 : size_t(it - matches.begin() - 1);
        }
        else
        {
            auto it = std::lower_bound(matches.begin(), matches.end(), active.end,
                [](MadRegion r, wxFileOffset p) { return r.begin < p; });
            current = it == matches.end() ? 0 : size_t(it - matches.begin());
        }
        return true;
    }
};

#endif
