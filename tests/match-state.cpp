// Search navigation must never consume partial or outdated byte ranges.
#include "MadEdit/MadMatches.h"
#include <iostream>

#define CHECK(condition) do { if (!(condition)) { std::cerr << #condition << '\n'; return 1; } } while (0)

int main()
{
    MadEditedRanges touched;
    touched.Apply({20, 0, 1});
    touched.Apply({10, 0, 1});
    touched.Apply({11, 0, 4});
    touched.Apply({4, 2, 0});
    const auto &ranges = touched.Ranges();
    CHECK(ranges.size() == 3 && ranges[0].begin == 4 && ranges[0].end == 4);
    CHECK(ranges[1].begin == 8 && ranges[1].end == 13);
    CHECK(ranges[2].begin == 23 && ranges[2].end == 24);
    touched.Apply({5, 18, 3});
    CHECK(touched.Ranges().size() == 2 && ranges[1].begin == 5 && ranges[1].end == 9);
    touched.Apply({0, 5, 0, true});
    CHECK(touched.Ranges().size() == 1 && ranges[0].begin == 0 && ranges[0].end == 4);
    touched.Apply({0, 4, 0, true});
    CHECK(touched.Ranges().empty());

    MadSelectionSet set{{{{5, 9}, true}, {{1, 6}, false}, {{9, 12}, false},
                          {{7, 7}, false}, {{13, 13}, false}, {{13, 13}, true},
                          {{0, 0}, false}}};
    CHECK(set.Normalize() && set.primary == 1 && set.items.size() == 4);
    CHECK(set.items[1].Start() == 9 && set.items[1].Finish() == 1);
    CHECK(set.items[2].Start() == 9 && set.items[2].Finish() == 12);
    CHECK(set.items[3].Start() == 13 && set.items[3].Finish() == 13);
    set = {{{{2, 2}, false}, {{2, 3}, true}, {{1, 2}, true}, {{2, 2}, true}}, 3};
    CHECK(set.Normalize() && set.primary == 1 && set.items.size() == 3);
    CHECK(set.items[1].reversed && set.items[2].Finish() == 2);
    set.primary = 3;
    CHECK(!set.Normalize());
    set = {{{{7, 6}, false}}};
    CHECK(!set.Normalize());
    CHECK(!MadSelectionSet{}.Normalize());

    MadDocument document, other;
    MadMatchScan scan({L"中"});
    scan.id = document.Id();
    scan.version = document.Version();
    scan.marks.ranges = {{3, 6}, {6, 9}, {14, 17}};
    for (auto state : {MadScanState::Pending, MadScanState::Invalid, MadScanState::Stale, MadScanState::TooMany})
    {
        scan.state = state;
        CHECK(!scan.CompleteMatches(document));
        CHECK(!scan.Select(document, {0, 0}, false));
    }
    scan.state = MadScanState::Complete;
    CHECK(!scan.Select(other, {0, 0}, false));
    ++scan.version;
    CHECK(!scan.Select(document, {0, 0}, false));
    --scan.version;
    CHECK(scan.Select(document, {0, 0}, false) && scan.marks.current == 0);
    CHECK(scan.Select(document, {3, 6}, false) && scan.marks.current == 1);
    CHECK(scan.Select(document, {6, 9}, true) && scan.marks.current == 0);
    CHECK(scan.Select(document, {3, 6}, true) && scan.marks.current == 2);
    CHECK(scan.Select(document, {14, 17}, false) && scan.marks.current == 0);
    scan.marks.ranges = {{0, 0}, {3, 3}, {6, 6}};
    CHECK(scan.Select(document, {0, 0}, false) && scan.marks.current == 1);
    CHECK(scan.Select(document, {3, 3}, true) && scan.marks.current == 0);
    CHECK(scan.Select(document, {0, 0}, true) && scan.marks.current == 2);
    scan.query.text.clear();
    CHECK(!scan.Select(document, {0, 0}, false));
    scan.query.text = "absent";
    scan.marks.ranges.clear();
    CHECK(!scan.Select(document, {0, 0}, false));
}
