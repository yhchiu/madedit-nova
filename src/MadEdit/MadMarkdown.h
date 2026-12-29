#pragma once

#include "MadEmbedded.h"

class MadMarkdown final : public MadEmbedded
{
    // Fence lines and inline constructs have separate bounded lookahead.
    // Ordinary paragraphs and code bodies stream in chunks.
    static constexpr size_t fenceLimit = 4096;
    MadAttributeElement row = aeNone;

    static Child Alias(const wxString &info)
    {
        if (info == "js" || info == "javascript") return JavaScript;
        if (info == "ts" || info == "typescript") return TypeScript;
        if (info == "cpp" || info == "c++" || info == "c") return Cpp;
        if (info == "python" || info == "py") return Python;
        return Outer;
    }

    bool Fence(Input &at, size_t lead)
    {
        const int mark = at(lead);
        if (lead > 3 || (mark != 96 && mark != '~') || (flags && mark != flags)) return false;
        size_t n = lead;
        while (n < fenceLimit && at(n) == mark) ++n;
        const size_t length = n - lead;
        if (length < 3 || at(n) == mark) return false;
        while (n < fenceLimit && space(at(n))) ++n;
        if (flags)
        {
            if (length < depth + size_t(extra) * 256 || at(n) >= 0) return false;
            flags = depth = extra = 0;
            child = Outer;
        }
        else
        {
            wxString name;
            while (n < fenceLimit && at(n) >= 0 && !space(at(n)))
            {
                if (mark == 96 && at(n) == mark) return false;
                if (name.size() < 16) name += wxUniChar(static_cast<unsigned int>(at(n)));
                ++n;
            }
            if (mark == 96)
                while (n < fenceLimit && at(n) >= 0)
                    if (at(n++) == mark) return false;
            if (n == fenceLimit && at(n) >= 0) return false;
            flags = wxByte(mark);
            depth = wxByte(length);
            extra = wxByte(length >> 8);
            child = Alias(name.Lower());
        }
        mode = flags && child == Outer ? Block : Code;
        palette = &syntax;
        row = aeComment;
        return true;
    }

    Token PythonCode(Input &at, bool paint)
    {
        if (mode == TripleSingle || mode == TripleDouble)
        {
            size_t n = 0;
            const char *end = mode == TripleSingle ? "'''" : "\"\"\"";
            while (n < limit && at(n) >= 0)
            {
                if (at.matches(end, n))
                {
                    n += 3;
                    mode = Code;
                    break;
                }
                if (at(n) == '\\' && at(n + 1) >= 0) ++n;
                ++n;
            }
            return {n, aeString};
        }
        if (mode != Code) return Script(at, paint);
        if (at() == '#') { mode = Comment; return {1, aeComment}; }
        if (at.matches("'''")) { mode = TripleSingle; return {3, aeString}; }
        if (at.matches("\"\"\"")) { mode = TripleDouble; return {3, aeString}; }
        if (at() == '\'' || at() == '"') return Script(at, paint);
        return Word(at, paint);
    }

    static bool InlineStart(int c) { return c == 96 || c == '*' || c == '_' || c == '[' || c == '\\'; }

    Token Inline(Input &at)
    {
        const int c = at();
        size_t n = 1;
        if (c == '\\' && at(1) >= 0) return {2, aeText};
        if (c == 96)
        {
            while (n < limit && at(n) == c) ++n;
            const size_t ticks = n;
            while (n < limit && at(n) >= 0)
            {
                if (at(n) != c) { ++n; continue; }
                const auto start = n;
                while (n < limit && at(n) == c) ++n;
                if (n - start == ticks) return {n, aeString};
            }
            return {ticks, aeText};
        }
        if ((c == '*' || c == '_') && at(1) == c)
        {
            for (n = 2; n < limit && at(n) >= 0; ++n)
                if (at(n) == c && at(n + 1) == c) return {n + 2, aeSpecialWord};
            return {2, aeText};
        }
        if (c == '[')
        {
            // Only the last opener in a run can start a simple inline link.
            // Leave it for the next token and never search past a new label.
            while (n < limit && at(n) == '[') ++n;
            if (n > 1) return {n - 1, aeText};
            while (n < limit && at(n) >= 0 && at(n) != ']' && at(n) != '[')
            {
                if (at(n) == '\\' && n + 1 < limit && at(n + 1) >= 0) ++n;
                ++n;
            }
            if (at.matches("](", n))
            {
                n += 2;
                while (n < limit && at(n) >= 0 && at(n) != ')') ++n;
                if (at(n) == ')') return {n + 1, aeDelimiter};
            }
            return {1, aeText};
        }
        while (n < limit && at(n) >= 0 && !InlineStart(at(n))) ++n;
        return {n, aeText};
    }

public:
    explicit MadMarkdown(MadSyntax &outer) : MadEmbedded(outer)
    {
        Load(JavaScript, "JavaScript");
        Load(TypeScript, "TypeScript");
        Load(Cpp, "C/C++");
        Load(Python, "Python");
    }

    Token Read(Input &at, bool paint) override
    {
        if (!column)
        {
            row = aeNone;
            size_t lead = 0;
            while (lead < 4 && at(lead) == ' ') ++lead;
            if (!Fence(at, lead))
            {
                if (flags && child == Outer) row = aeComment;
                if (!flags && lead < 4)
                {
                    const int c = at(lead);
                    if (c == '#') row = aeDirective;
                    if ((c == '-' || c == '*' || c == '+') && space(at(lead + 1)))
                        return {lead + 1, aeDirective};
                    size_t n = lead;
                    while (n - lead < 9 && at(n) >= '0' && at(n) <= '9') ++n;
                    if (n > lead && (at(n) == '.' || at(n) == ')') && space(at(n + 1)))
                        return {n + 1, aeDirective};
                }
                if (child == Cpp && mode == Code && at(lead) == '#') row = aeDirective;
            }
        }
        if (row != aeNone)
        {
            if (row == aeComment) palette = &syntax;
            size_t n = 1;
            while (n < limit && at(n) >= 0) ++n;
            return {n, row};
        }
        if (!flags) return Inline(at);
        if (child == Python) return PythonCode(at, paint);
        return Script(at, paint);
    }
};
