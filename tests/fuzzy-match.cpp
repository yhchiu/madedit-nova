#include "MadFuzzyMatch.h"

#include <iostream>
#include <string>

#define CHECK(expr) do { if (!(expr)) { std::cerr << #expr << '\n'; return 1; } } while (0)

int main()
{
    CHECK(MadFuzzyFind(U"", U"")->positions.empty());
    CHECK(!MadFuzzyFind(U"", U"x"));
    CHECK(!MadFuzzyFind(U"abc", U"ca"));
    CHECK(!MadFuzzyFind(U"ab", U"aa"));
    CHECK(MadFuzzyFind(U"MadEditFrame.cpp", U"mef")->positions ==
          std::vector<std::size_t>({0, 3, 7}));
    CHECK(MadFuzzyFind(U"firstFile", U"ff")->score > MadFuzzyFind(U"firstfile", U"ff")->score);
    CHECK(MadFuzzyFind(U"abc", U"ab")->score > MadFuzzyFind(U"acb", U"ab")->score);
    CHECK(MadFuzzyFind(U"abc", U"ab")->score > MadFuzzyFind(U"cab", U"ab")->score);
    CHECK(MadFuzzyFind(U"axbAbc", U"abc")->positions == std::vector<std::size_t>({3, 4, 5}));
    CHECK(MadFuzzyFind(U"專案/𠀀繁體中文.cpp", U"繁中")->positions == std::vector<std::size_t>({4, 6}));
    CHECK(MadFuzzyFind(U"doc/doc", U"doc", 12)->positions.front() == 4);
    CHECK(MadFuzzyFind(U"doc\\doc", U"doc", 12)->positions.front() == 4);
    CHECK(MadFuzzyFind(U"doc/doc", U"doc")->positions.front() == 0);

    // Keep duplicate basenames and the provider's order, including empty queries.
    for (auto query : {U"", U"mef"})
    {
        std::vector<std::pair<std::int64_t, std::u32string>> hits;
        for (int i = 9999; i >= 0; --i)
        {
            auto digits = std::to_string(10000 + i);
            std::u32string path(digits.begin(), digits.end());
            path += U"/MadEditFrame.cpp";
            const auto match = MadFuzzyFind(path, query, 8);
            CHECK(match);
            hits.emplace_back(match->score, path);
        }
        std::stable_sort(hits.begin(), hits.end(), [](const auto &a, const auto &b) {
            return a.first > b.first;
        });
        for (std::size_t i = 1; i < hits.size(); ++i)
        {
            CHECK(hits[i-1].first == hits[i].first);
            CHECK(hits[i-1].second > hits[i].second);
        }
    }
}
