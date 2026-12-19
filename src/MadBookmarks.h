#ifndef MADEDIT_BOOKMARKS_H
#define MADEDIT_BOOKMARKS_H

#include "MadEdit/MadRegions.h"

// Anchors stay in byte order after editing. Keep the first anchor when
// removal of a line break joins two bookmarked lines.
template<class LineAt>
void MadMergeBookmarks(std::vector<MadAnchor> &marks, LineAt lineAt)
{
    marks.erase(std::unique(marks.begin(), marks.end(), [&](MadAnchor a, MadAnchor b) {
        return lineAt(a.pos) == lineAt(b.pos);
    }), marks.end());
}

template<class LineAt>
int MadBookmarkLine(const std::vector<MadAnchor> &marks, int current, bool previous, LineAt lineAt)
{
    if (marks.empty()) return -1;
    if (previous)
    {
        auto it = std::lower_bound(marks.begin(), marks.end(), current,
            [&](MadAnchor mark, int line) { return lineAt(mark.pos) < line; });
        if (it == marks.begin()) it = marks.end();
        return lineAt((--it)->pos);
    }
    auto it = std::upper_bound(marks.begin(), marks.end(), current,
        [&](int line, MadAnchor mark) { return line < lineAt(mark.pos); });
    if (it == marks.end()) it = marks.begin();
    return lineAt(it->pos);
}

#endif
