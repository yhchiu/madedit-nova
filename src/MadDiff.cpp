#include "MadDiff.h"
#include <algorithm>
#include <climits>
#include <new>

bool MadDiff::Identical() const
{
    return status == MadDiffStatus::Complete &&
           (blocks.empty() || (blocks.size() == 1 && blocks.front().kind == MadDiffKind::Equal));
}

namespace
{
class Compare
{
    const std::string_view a, b;
    const std::function<bool()> &cancel;
    MadDiffLimits limits;
    MadDiff result{MadDiffStatus::Complete, {}, {}, {}};
    uint32_t left = 0, right = 0;

    void Check() const
    {
        if (cancel && cancel()) throw MadDiffStatus::Cancelled;
    }

    void Split(std::string_view input, std::vector<MadDiffLine> &lines)
    {
        uint32_t start = 0;
        const auto step = limits.unit;
        if ((step != 1 && step != 2 && step != 4) || input.size() % step)
            throw MadDiffStatus::Limit;
        auto unit = [&](size_t offset) -> uint32_t {
            if (step == 1) return (unsigned char)input[offset];
            uint32_t value = 0;
            for (unsigned j = 0; j < step; ++j)
                value = value * 256 + (unsigned char)input[offset + (limits.bigEndian ? j : step - 1 - j)];
            return value;
        };
        for (uint32_t i = 0; i < input.size();)
        {
            if (lines.size() >= limits.lines) throw MadDiffStatus::Limit;
            Check();
            while (i < input.size() && unit(i) != '\r' && unit(i) != '\n')
            {
                i += step;
                if (!(i % 4096)) Check();
            }
            MadDiffLine line{start, i - start, MadEnding::None};
            if (i < input.size())
            {
                const auto ch = unit(i);
                i += step;
                if (ch == '\n') line.ending = MadEnding::LF;
                else if (i < input.size() && unit(i) == '\n') { i += step; line.ending = MadEnding::CRLF; }
                else line.ending = MadEnding::CR;
            }
            lines.push_back(line);
            start = i;
        }
    }

    bool Same(int i, int j) const
    {
        return result.left[i].Text(a) == result.right[j].Text(b);
    }

    void Emit(MadDiffKind kind, uint32_t x, uint32_t y)
    {
        if (!result.blocks.empty() && result.blocks.back().kind == kind)
        {
            auto &last = result.blocks.back();
            last.left.count += x - left;
            last.right.count += y - right;
        }
        else result.blocks.push_back({kind, {left, x - left}, {right, y - right}});
        left = x;
        right = y;
    }

    void Match()
    {
        const auto kind = result.left[left].ending == result.right[right].ending
                          ? MadDiffKind::Equal : MadDiffKind::Ending;
        Emit(kind, left + 1, right + 1);
    }

    void Gap(uint32_t x, uint32_t y)
    {
        if (left == x && right == y) return;
        Emit(left == x ? MadDiffKind::Insert :
             right == y ? MadDiffKind::Delete : MadDiffKind::Replace, x, y);
    }

    // Row d stores the furthest x after d edits on diagonals -d,-d+2,...,d.
    // Reuse the same predecessor rule when tracing back to matched lines.
    using Row = std::vector<int>;
    static bool Insert(const Row &previous, int i)
    {
        return !i || (i < int(previous.size()) && previous[i-1] < previous[i]);
    }

    void Align(int n, int m)
    {
        const int offset = int(left); // Equal prefix.
        std::vector<Row> trace;
        for (int d = 0; ; ++d)
        {
            Check();
            if (size_t(d + 1) > limits.trace) throw MadDiffStatus::Limit;
            limits.trace -= d + 1;
            Row row(d + 1);
            for (int i = 0; i <= d; ++i)
            {
                if (!(i % 128)) Check();
                int x = !d ? 0 : Insert(trace.back(), i) ? trace.back()[i] : trace.back()[i-1] + 1;
                int y = x - (2 * i - d);
                while (x < n && y < m && Same(offset + x, offset + y))
                {
                    if (!(x % 128)) Check();
                    ++x;
                    ++y;
                }
                row[i] = x;
                if (x != n || y != m) continue;

                std::vector<std::pair<int, int>> matches;
                for (int step = d; step > 0; --step)
                {
                    Check();
                    const auto &previous = trace[step-1];
                    const int index = (x - y + step) / 2;
                    const bool insert = Insert(previous, index);
                    const int px = previous[insert ? index : index-1];
                    const int py = px - (x - y + (insert ? 1 : -1));
                    while (x > px && y > py)
                        matches.emplace_back(offset + --x, offset + --y);
                    x = px;
                    y = py;
                }
                for (auto it = matches.rbegin(); it != matches.rend(); ++it)
                {
                    Check();
                    Gap(it->first, it->second);
                    Match();
                }
                return;
            }
            trace.push_back(std::move(row));
        }
    }

public:
    Compare(std::string_view x, std::string_view y,
            const std::function<bool()> &stop, MadDiffLimits budget)
        : a(x), b(y), cancel(stop), limits(budget) {}

    MadDiff Run()
    {
        Check();
        const auto max = std::min<size_t>(INT_MAX / 2, limits.bytes);
        if (a.size() > max || b.size() > max - a.size()) throw MadDiffStatus::Limit;
        Split(a, result.left);
        Split(b, result.right);
        uint32_t n = result.left.size(), m = result.right.size();
        while (left < n && right < m && Same(left, right)) { Check(); Match(); }
        while (left < n && right < m && Same(n - 1, m - 1)) { Check(); --n; --m; }
        if (n > left && m > right) Align(n - left, m - right);
        Gap(n, m);
        while (left < result.left.size()) { Check(); Match(); }
        Check();
        return std::move(result);
    }
};
}

MadDiff MadCompareLines(std::string_view left, std::string_view right,
                        const std::function<bool()> &cancel, MadDiffLimits limits)
{
    try { return Compare(left, right, cancel, limits).Run(); }
    catch (MadDiffStatus status) { return {status, {}, {}, {}}; }
    catch (const std::bad_alloc &) { return {MadDiffStatus::Limit, {}, {}, {}}; }
}
