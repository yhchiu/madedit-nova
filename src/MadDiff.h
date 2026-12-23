#ifndef MAD_DIFF_H
#define MAD_DIFF_H

#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

enum class MadDiffKind { Equal, Insert, Delete, Replace, Ending };
enum class MadEnding { None, LF, CR, CRLF };
enum class MadDiffStatus { Complete, Cancelled, Limit };

struct MadDiffLine
{
    uint32_t start, length; // Bytes in the input, excluding the terminator.
    MadEnding ending;
    std::string_view Text(std::string_view input) const { return input.substr(start, length); }
};

struct MadDiffRange
{
    uint32_t first, count; // Zero-based logical lines.
};

struct MadDiffBlock
{
    MadDiffKind kind;
    MadDiffRange left, right;
};

struct MadDiff
{
    MadDiffStatus status;
    std::vector<MadDiffLine> left, right;
    std::vector<MadDiffBlock> blocks;
    bool Identical() const;
};

struct MadDiffLimits
{
    size_t bytes = 16 * 1024 * 1024; // Both UTF-8 inputs together.
    size_t lines = 100000; // Per input.
    size_t trace = 2000000; // Myers frontier entries.
    unsigned unit = 1; // Preserve byte offsets in UTF-16 and UTF-32 buffers.
    bool bigEndian = false;
};

MadDiff MadCompareLines(std::string_view left, std::string_view right,
                        const std::function<bool()> &cancel = {},
                        MadDiffLimits limits = {});

#endif
