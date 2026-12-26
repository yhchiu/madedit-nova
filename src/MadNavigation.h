#ifndef MADEDIT_NAVIGATION_H
#define MADEDIT_NAVIGATION_H

#include "MadEdit/MadRegions.h"
#include <memory>
#include <optional>

inline std::optional<int> MadParseLine(wxString text)
{
    text.Trim().Trim(false);
    long long number;
    const int base = text.Left(2).Lower() == "0x" ? 16 : 10;
    if (!text.ToLongLong(&number, base) || number > INT_MAX || number < INT_MIN)
        return {};
    return int(number);
}

enum class MadVisit { Preview, Confirm, Revisit };

struct MadViewState
{
    MadDocumentId id = 0;
    wxString path;
    MadAnchor caret{-1}; // -1 retains the target editor's view
    std::optional<MadDirectedRegion> selection;
    int top = -1, horizontal = 0;
    int line = 0; // optional one-based destination
    int column = 0; // optional one-based character offset on that line
    MadSelections selections;

    bool SamePosition(const MadViewState &other) const
    {
        return id == other.id && caret.pos == other.caret.pos;
    }
};

class MadHistory
{
    using Stack = std::vector<MadViewState>;
    Stack back, forward;

    static void Push(Stack &stack, const MadViewState &state)
    {
        if (!state.id) return;
        if (!stack.empty() && stack.back().SamePosition(state))
            stack.back() = state;
        else
            stack.push_back(state);
        if (stack.size() > 256) stack.erase(stack.begin());
    }

public:
    bool CanVisit(bool previous) const { return !(previous ? back : forward).empty(); }

    void Record(const MadViewState &from, const MadViewState &to)
    {
        if (from.SamePosition(to)) return;
        Push(back, from);
        forward.clear();
    }

    template<class Visit>
    bool Revisit(bool previous, const MadViewState &from, Visit visit)
    {
        auto &stack = previous ? back : forward;
        while (!stack.empty())
        {
            auto target = stack.back();
            stack.pop_back();
            if (target.SamePosition(from) || !visit(target)) continue;
            Push(previous ? forward : back, from);
            return true;
        }
        return false;
    }

    void OnChange(const MadDocumentChange &event, const wxString &path)
    {
        for (auto *stack : {&back, &forward})
            for (auto &state : *stack)
            {
                if (state.id != event.id) continue;
                state.path = path;
                if (event.closed) continue;
                // Edits may change the number of wrapped rows. Reveal
                // the adjusted anchor instead of reusing stale scroll data.
                state.top = -1;
                state.selections.reset(); // only the primary anchor follows edits
                if (event.reset) state.selection.reset();
                for (const auto &change : event.edits)
                {
                    state.caret.Apply(change);
                    if (state.selection) state.selection->range.Apply(change);
                }
            }
    }
};

#endif
