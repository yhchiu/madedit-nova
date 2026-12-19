#ifndef MAD_FUZZY_MATCH_H
#define MAD_FUZZY_MATCH_H

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>
#include <vector>

struct MadFuzzyMatch
{
    std::int64_t score = 0;
    // Unicode scalar indices in the displayed candidate, never file offsets.
    std::vector<std::size_t> positions;
};

// Source order (including recency) breaks ties via stable_sort. A path
// provider can give each match in the basename an additional weight.
inline std::optional<MadFuzzyMatch> MadFuzzyFind(std::u32string_view candidate,
                                               std::u32string_view query,
                                               int basenameWeight = 0)
{
    if (query.empty())
        return MadFuzzyMatch{};
    if (query.size() > candidate.size())
        return std::nullopt;

    const auto lower = [](char32_t ch) {
        return ch >= U'A' && ch <= U'Z' ? char32_t(ch + (U'a' - U'A')) : ch;
    };
    const auto basename = basenameWeight ? candidate.find_last_of(U"/\\") + 1 : 0;
    const auto bonus = [&](std::size_t i) {
        const bool boundary = i == 0 ||
            std::u32string_view(U" ._-:").find(candidate[i-1]) != std::u32string_view::npos ||
            (candidate[i-1] >= U'a' && candidate[i-1] <= U'z' && lower(candidate[i]) != candidate[i]);
        return (boundary ? 12 : 0) + (i == 0 ? 5 : 0) +
               (i >= basename ? std::int64_t(basenameWeight) : 0);
    };

    // Row j represents query[j]. Column k represents a match at candidate[j+k]
    // after skipping k characters in total. Keep both the consecutive match
    // and the best earlier match so repeated letters can be reconsidered.
    constexpr auto none = std::numeric_limits<std::int64_t>::lowest() / 2;
    const auto width = candidate.size() - query.size() + 1;
    std::vector<std::int64_t> previous(width, none), current(width);
    std::vector<std::size_t> parent;
    for (std::size_t j = 0; j < query.size(); ++j)
    {
        auto best = none;
        std::size_t bestColumn = 0;
        bool found = false;
        if (j)
            parent.resize(parent.size() + width);
        for (std::size_t k = 0; k < width; ++k)
        {
            if (previous[k] > best)
            {
                best = previous[k];
                bestColumn = k;
            }
            const auto i = j + k;
            current[k] = none;
            if (lower(candidate[i]) != lower(query[j]) || (j && best == none))
                continue;
            found = true;
            const bool adjacent = j && previous[k] != none && previous[k] + 18 >= best;
            current[k] = bonus(i) + (adjacent ? previous[k] + 18 : (j ? best : 0));
            if (j)
                parent[(j-1)*width + k] = adjacent ? k : bestColumn;
        }
        if (!found)
            return std::nullopt;
        previous.swap(current);
    }

    MadFuzzyMatch result;
    result.score = none;
    std::size_t column = 0;
    for (std::size_t k = 0; k < width; ++k)
    {
        const auto score = previous[k] - static_cast<std::int64_t>(k);
        if (score > result.score)
        {
            result.score = score;
            column = k;
        }
    }
    result.positions.resize(query.size());
    for (std::size_t j = query.size(); j-- > 0;)
    {
        result.positions[j] = j + column;
        if (j)
            column = parent[(j-1)*width + column];
    }
    return result;
}

#endif
