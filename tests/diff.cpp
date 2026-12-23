#include "MadDiff.h"

#include <algorithm>
#include <random>
#include <stdexcept>
#include <string>

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(#expr); } while (0)

static std::string line(const MadDiffLine &value, const std::string &text)
{
    const char *endings[] = {"", "\n", "\r", "\r\n"};
    return std::string(value.Text(text)) + endings[int(value.ending)];
}

static MadDiff check(std::string a, std::string b)
{
    auto result = MadCompareLines(a, b);
    CHECK(result.status == MadDiffStatus::Complete && result.Identical() == (a == b));
    std::string rebuilt;
    size_t i = 0, j = 0, aligned = 0;
    for (const auto &block : result.blocks)
    {
        const auto x = block.left.count, y = block.right.count;
        CHECK(i == block.left.first && j == block.right.first);
        CHECK(x + y && i + x <= result.left.size() && j + y <= result.right.size());
        CHECK((block.kind == MadDiffKind::Insert) == !x);
        CHECK((block.kind == MadDiffKind::Delete) == !y);
        for (size_t k = 0; k < y; ++k)
        {
            if (block.kind == MadDiffKind::Equal || block.kind == MadDiffKind::Ending)
            {
                CHECK(x == y);
                const auto &l = result.left[i+k], &r = result.right[j+k];
                CHECK(l.Text(a) == r.Text(b));
                CHECK((l.ending == r.ending) == (block.kind == MadDiffKind::Equal));
                ++aligned;
            }
            rebuilt += block.kind == MadDiffKind::Equal ? line(result.left[i+k], a)
                                                        : line(result.right[j+k], b);
        }
        i += x;
        j += y;
    }
    CHECK(i == result.left.size() && j == result.right.size() && rebuilt == b);
    if (i < 50 && j < 50)
    {
        size_t lcs[50][50]{};
        for (size_t x = 1; x <= i; ++x)
            for (size_t y = 1; y <= j; ++y)
                lcs[x][y] = result.left[x-1].Text(a) == result.right[y-1].Text(b)
                            ? lcs[x-1][y-1] + 1 : std::max(lcs[x][y-1], lcs[x-1][y]);
        CHECK(lcs[i][j] == aligned);
    }
    return result;
}

int main()
{
    check("", "");
    check("a", "");
    check("", "\n");
    check("a\nb\n", "a\nb\n");
    CHECK(check("a\n", "a").blocks[0].kind == MadDiffKind::Ending);
    CHECK(check("文\n字\r", "文\r字\r\n").blocks[0].kind == MadDiffKind::Ending);
    CHECK(check("a\nb\nc", "d\nb\ne").blocks[2].kind == MadDiffKind::Replace);
    check("a\na\nb\na\na", "a\nb\na\na\nb");
    const auto repeated = std::string(80000, '\n');
    check(repeated + "中", repeated + "文");

    for (auto width : {2u, 4u})
        for (bool big : {false, true})
        {
            MadDiffLimits format;
            format.unit = width;
            format.bigEndian = big;
            auto encode = [&](std::u32string text) {
                std::string bytes;
                for (uint32_t c : text)
                    for (unsigned i = 0; i < width; ++i)
                        bytes += char(c >> (8 * (big ? width - 1 - i : i)));
                return bytes;
            };
            // U+4E0A contains a byte equal to LF but is not a line break.
            auto result = MadCompareLines(encode(U"上\r\n前"), encode(U"上\r\n後"), {}, format);
            CHECK(result.status == MadDiffStatus::Complete && result.blocks.size() == 2);
            CHECK(result.left[1].start == 3 * width && result.right.size() == 2);
            CHECK(result.blocks[1].kind == MadDiffKind::Replace);
        }

    std::mt19937 random(42);
    auto generate = [&] {
        std::string text;
        for (int n = random() % 40; n > 0; --n)
        {
            text += random() % 2 ? "中" : "a";
            text += random() % 2 ? "\r\n" : "\n";
        }
        return text;
    };
    for (int i = 0; i < 2000; ++i) check(generate(), generate());

    auto limited = [](MadDiff result) {
        CHECK(result.status == MadDiffStatus::Limit && !result.Identical() && result.blocks.empty());
    };
    limited(MadCompareLines("a", "b", {}, {1}));
    limited(MadCompareLines("a\nb", "b", {}, {10, 1}));
    limited(MadCompareLines("a\nb", "a\nc", {}, {10, 5, 1}));
    int ticks = 0;
    auto cancelled = MadCompareLines(repeated, repeated, [&] { return ++ticks == 170000; });
    CHECK(cancelled.status == MadDiffStatus::Cancelled && !cancelled.Identical() && cancelled.blocks.empty());
}
