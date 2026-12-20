// Search navigation must never consume partial or outdated byte ranges.
#include "MadEdit/MadMatches.h"
#include <iostream>

#define CHECK(condition) do { if (!(condition)) { std::cerr << #condition << '\n'; return 1; } } while (0)

int main()
{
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
