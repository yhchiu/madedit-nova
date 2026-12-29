#pragma once

#include "MadEmbedded.h"
#include "MadJSX.h"
#include "MadComponent.h"
#include "MadMarkdown.h"

template<bool Style>
inline MadEmbedded::Token MadEmbedded::Word(Input &at, bool paint)
{
    const int c = at();
    if (space(c))
    {
        size_t n = 1;
        while (n < limit && space(at(n))) ++n;
        return {n, aeSpace};
    }
    auto part = [](int ch) { return identifier(ch) || (Style && ch == '-'); };
    if (!part(c)) return {1, aeDelimiter};
    size_t n = 1;
    while (n < limit && part(at(n))) ++n;
    const bool tail = continuation != aeNone;
    const auto style = tail ? continuation : c >= '0' && c <= '9' ? aeNumber : aeText;
    continuation = part(at(n)) ? style : aeNone;
    if (paint && !tail && n < limit && style == aeText)
    {
        wxString word;
        for (size_t i = 0; i < n; ++i) word += wxUniChar(static_cast<unsigned int>(at(i)));
        for (const auto &group : palette->m_CustomKeyword)
            if (group.m_Keywords.count(group.m_CaseSensitive ? word : word.Lower()))
                return {n, aeSpecialWord, &group};
    }
    return {n, style};
}

inline MadEmbedded::Token MadEmbedded::Script(Input &at, bool paint)
{
    if (mode == Comment || mode == Block)
    {
        size_t n = 0;
        while (n < limit && at(n) >= 0)
        {
            if (mode == Block && at.matches("*/", n))
            {
                mode = Code;
                n += 2;
                break;
            }
            ++n;
        }
        return {n, aeComment};
    }
    if (mode != Code)
    {
        const int quote = mode == Single ? '\'' : mode == Backtick ? 96 : '"';
        size_t n = 0;
        while (n < limit && at(n) >= 0)
        {
            const int c = at(n++);
            if (c == '\\')
            {
                if (at(n) >= 0) ++n;
                else escaped = true;
            }
            else if (c == quote)
            {
                mode = Code;
                break;
            }
        }
        return {n, aeString};
    }
    if (at.matches("//")) { mode = Comment; return {2, aeComment}; }
    if (at.matches("/*")) { mode = Block; return {2, aeComment}; }
    if (at() == '"') { mode = String; return {1, aeString}; }
    if (at() == '\'') { mode = Single; return {1, aeString}; }
    if (at() == 96) { mode = Backtick; return {1, aeString}; }
    return Word(at, paint);
}

class MadScriptBlock final : public MadEmbedded
{
public:
    explicit MadScriptBlock(MadSyntax &outer) : MadEmbedded(outer) { Load(JavaScript, "JavaScript"); }
    Token Read(Input &at, bool paint) override
    {
        if (child == Outer)
        {
            if (at.matches("<script>"))
            {
                child = JavaScript;
                return {8, aeDirective};
            }
            size_t n = 1;
            while (n < limit && at(n) >= 0 && at(n) != '<') ++n;
            return {n, aeText};
        }
        if (mode == Code && at.matches("</script>"))
        {
            child = Outer;
            palette = &syntax;
            return {9, aeDirective};
        }
        return Script(at, paint);
    }
};

inline std::unique_ptr<MadEmbedded> MadEmbedded::Create(const wxString &name, MadSyntax &syntax)
{
    if (name == "jsx" || name == "tsx") return std::make_unique<MadJSX>(syntax);
    if (name == "vue" || name == "svelte") return std::make_unique<MadComponent>(syntax, name == "vue");
    if (name == "markdown") return std::make_unique<MadMarkdown>(syntax);
    if (name == "script") return std::make_unique<MadScriptBlock>(syntax);
    return {};
}
