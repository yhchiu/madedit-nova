#ifndef MADEDIT_MADLEXER_H
#define MADEDIT_MADLEXER_H

#include "MadSyntax.h"
#include <array>

// Opt-in streaming scanner. The formatter consumes exactly the same tokens
// as the painter, skipping colour lookup. Neither owns a copy of the line.
class MadLexer
{
public:
    struct Token
    {
        size_t length;
        MadAttributeElement style;
        const MadSyntaxKeyword *keyword = nullptr;
    };
    static std::unique_ptr<MadLexer> Create(const wxString &name, MadSyntax &syntax);
    void Start(const MadLineState &line);
    MadLineState Finish() const;
    Token Next(MadLines &lines, MadUCQueue &input, bool paint);
    enum Child : wxByte { Outer, JavaScript, Children };
    std::array<std::unique_ptr<MadSyntax>, Children> definitions;
    MadSyntax *palette = nullptr;
    Token pending{0, aeText};
    const MadSyntax &Definition() const { return definitions[child] ? *definitions[child] : syntax; }
    MadAttributeElement Background() const
    {
        if (mode == Comment || mode == Block) return aeComment;
        return mode == Code ? aeText : aeString;
    }

private:
    static constexpr size_t limit = 256;
    static bool identifier(int ch)
    {
        return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
               (ch >= '0' && ch <= '9') || ch == '_' || ch >= 128;
    }
    struct Input;
    Token Scan(Input &at, bool paint);
    Token Script(Input &at, bool paint);
    void Load(Child id, const wxString &title);
    Child child = Outer;
    enum Language { Rust, Go, ScriptBlock };
    enum Mode { Code, String, Raw, Block, Comment, Rune };
    MadSyntax &syntax;
    Language language;
    MadAttributeElement continuation = aeNone;
    wxByte mode = Code, level = 0;
    MadLexer(MadSyntax &definition, Language lang) : syntax(definition), language(lang) {}
};

// Keep lookahead inside a physical line, even while the formatter is
// splitting a newly inserted block into lines. -1 also handles embedded NUL.
struct MadLexer::Input
{
    MadLines &lines;
    MadUCQueue &queue;

    bool matches(const char *s, size_t offset = 0)
    {
        for (; *s; ++s)
            if ((*this)(offset++) != *s) return false;
        return true;
    }

    int operator()(size_t index = 0)
    {
        while (index >= queue.size())
        {
            if (!queue.empty() && (queue.back().first == '\n' || queue.back().first == '\r')) return -1;
            if (!(lines.*lines.NextUChar)(queue)) return -1;
        }
        const int ch = queue[index].first;
        return ch == '\n' || ch == '\r' ? -1 : ch;
    }
};

inline std::unique_ptr<MadLexer> MadLexer::Create(const wxString &name, MadSyntax &syntax)
{
    // An embedded definition supplies a palette and keyword tables only.
    // Even a personal definition pointing to itself cannot load more children.
    static thread_local bool loading = false;
    if (loading) return {};
    struct Guard
    {
        bool &flag;
        ~Guard() { flag = false; }
    } guard{loading};
    loading = true;
    if (name == "script")
    {
        std::unique_ptr<MadLexer> scanner(new MadLexer(syntax, ScriptBlock));
        scanner->Load(JavaScript, "JavaScript");
        return scanner;
    }
    if (name == "rust") return std::unique_ptr<MadLexer>(new MadLexer(syntax, Rust));
    if (name == "go") return std::unique_ptr<MadLexer>(new MadLexer(syntax, Go));
    return {};
}

inline void MadLexer::Load(Child id, const wxString &title)
{
    if (!MadSyntax::GetSyntaxFileByTitle(title).empty())
        definitions[id].reset(MadSyntax::GetSyntaxByTitle(title));
}

inline void MadLexer::Start(const MadLineState &line)
{
    child = static_cast<Child>(line.LineComment);
    mode = line.StringId;
    level = line.CommentId;
    pending.length = 0;
    continuation = aeNone;
}

inline MadLineState MadLexer::Finish() const
{
    static_assert(sizeof(MadLineState) == 6, "Preserve the existing six-byte line state");
    MadLineState line;
    line.RangeId = 1; // Stream definitions have no user-defined ranges.
    line.LineComment = child;
    if (mode == Raw || mode == Block || (mode == String && language == Rust))
    {
        line.StringId = mode;
        line.CommentId = level;
    }
    return line;
}

inline MadLexer::Token MadLexer::Next(MadLines &lines, MadUCQueue &input, bool paint)
{
    Input at{lines, input};
    palette = definitions[child].get();
    if (language == ScriptBlock) return Script(at, paint);
    return Scan(at, paint);
}

inline MadLexer::Token MadLexer::Script(Input &at, bool paint)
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
        palette = nullptr;
        return {9, aeDirective};
    }
    return Scan(at, paint);
}

inline MadLexer::Token MadLexer::Scan(Input &at, bool paint)
{
    const int c = at();
    if (continuation != aeNone)
    {
        Token tail{1, continuation};
        while (tail.length < limit && identifier(at(tail.length))) ++tail.length;
        if (!identifier(at(tail.length))) continuation = aeNone;
        return tail;
    }
    if (mode == Comment)
    {
        size_t n = 1;
        while (n < limit && at(n) >= 0) ++n;
        return {n, aeComment};
    }
    if (mode == Block)
    {
        size_t n = 0;
        while (n < limit && at(n) >= 0)
        {
            if (at(n) == '*' && at(n + 1) == '/')
            {
                n += 2;
                if (!--level) { mode = Code; break; }
            }
            else if (language == Rust && at(n) == '/' && at(n + 1) == '*' && level < 255)
            {
                ++level;
                n += 2;
            }
            else ++n;
        }
        return {n, aeComment};
    }
    if (mode == Raw || mode == String || mode == Rune)
    {
        const int quote = mode == Rune ? '\'' : mode == Raw && language != Rust ? 96 : '"';
        size_t n = 0;
        while (n < limit && at(n) >= 0)
        {
            int ch = at(n++);
            if (ch == '\\' && (mode != Raw || child == JavaScript) && at(n) >= 0) ++n;
            else if (ch == quote)
            {
                size_t count = 0;
                while (count < level && at(n + count) == '#') ++count;
                if (count == level)
                {
                    mode = Code;
                    level = 0;
                    n += count;
                    break;
                }
            }
        }
        return {n, aeString};
    }
    if (c == '/' && at(1) == '/') { mode = Comment; return {2, aeComment}; }
    if (c == '/' && at(1) == '*') { mode = Block; level = 1; return {2, aeComment}; }
    if (c == '"') { mode = String; return {1, aeString}; }
    if (language == Go || child == JavaScript)
    {
        if (c == 96) { mode = Raw; return {1, aeString}; }
        if (c == '\'') { mode = Rune; return {1, aeString}; }
    }
    if (language == Rust)
    {
        size_t prefix = c == 'b' || c == 'c' ? 1 : 0;
        if (at(prefix) == 'r')
        {
            size_t n = ++prefix;
            while (n - prefix < 255 && at(n) == '#') ++n;
            if (at(n) == '"')
            {
                mode = Raw;
                level = n - prefix;
                return {n + 1, aeString};
            }
        }
        if (c == '\'')
        {
            // Only a single scalar or escape followed by a quote is a
            // character. A lifetime must not consume the next string.
            size_t n = 2;
            if (at(1) == '\\')
            {
                n = 3;
                if (at(2) == 'x') n = 5;
                if (at(2) == 'u' && at(3) == '{')
                {
                    n = 4;
                    while (n < 18 && identifier(at(n))) ++n;
                    if (at(n) == '}') ++n;
                }
            }
            if (at(n) == '\'') return {n + 1, aeString};
            // A missing apostrophe must not turn the quoted character
            // into an opening multiline string or comment on the next edit.
            if (at(1) == '\\') return {at(2) >= 0 ? 3u : 2u, aeString};
            if (at(1) >= 0 && !identifier(at(1))) return {2, aeString};
            n = 1;
            while (n < limit && identifier(at(n))) ++n;
            if (identifier(at(n))) continuation = aeSpecialWord;
            return {n, aeSpecialWord};
        }
    }
    if (syntax.IsSpace(c))
    {
        size_t n = 1;
        while (n < limit && syntax.IsSpace(at(n))) ++n;
        return {n, aeSpace};
    }
    if (!identifier(c)) return {1, aeDelimiter};
    size_t n = 1;
    while (n < limit && identifier(at(n))) ++n;
    const bool number = c >= '0' && c <= '9';
    if (identifier(at(n))) continuation = number ? aeNumber : aeText;
    if (number) return {n, aeNumber};
    if (paint && n < limit)
    {
        wxString word;
        for (size_t i = 0; i < n; ++i) word += wxUniChar(static_cast<unsigned int>(at(i)));
        for (const auto &group : (palette ? *palette : syntax).m_CustomKeyword)
            if (group.m_Keywords.count(group.m_CaseSensitive ? word : word.Lower()))
                return {n, aeSpecialWord, &group};
    }
    return {n, aeText};
}

#endif
