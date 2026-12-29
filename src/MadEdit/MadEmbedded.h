#pragma once

#include "MadLexer.h"
#include <array>

// Only embedded formats own this object. The formatter and the painter
// each start at a physical line boundary and use the same streaming API.
class MadEmbedded
{
public:
    using Token = MadLexer::Token;
    enum Child : wxByte { Outer, JavaScript, TypeScript, CSS, SCSS, Sass, Less, Cpp, Python, Count };
    virtual ~MadEmbedded() = default;
    static std::unique_ptr<MadEmbedded> Create(const wxString &name, MadSyntax &syntax);
    std::array<std::unique_ptr<MadSyntax>, Count> definitions;
    Token pending{0, aeText};
    MadSyntax *palette = nullptr;

    MadSyntax &Definition() const { return definitions[child] ? *definitions[child] : syntax; }
    MadAttributeElement Background() const
    {
        if (mode == Block || mode == Comment) return aeComment;
        return mode == Code ? aeText : aeString;
    }

    // The six bytes have a distinct interpretation in embedded formats.
    // RangeId selects the streaming renderer. The other five bytes are
    // the lexical context that must agree before incremental work stops.
    void Start(const MadLineState &line)
    {
        mode = line.StringId;
        child = static_cast<Child>(line.LineComment);
        depth = line.CommentId;
        flags = line.Directive;
        extra = line.CommentOff;
        pending.length = column = 0;
        escaped = false;
        continuation = aeNone;
    }

    MadLineState Finish() const
    {
        MadLineState state;
        state.RangeId = 1;
        state.LineComment = child;
        state.CommentId = depth;
        state.Directive = flags;
        state.CommentOff = extra;
        if (mode >= Backtick || escaped)
            state.StringId = mode;
        return state;
    }

    Token Next(MadLines &lines, MadUCQueue &input, bool paint)
    {
        Input at{lines, input};
        palette = &Definition();
        auto token = Read(at, paint);
        wxASSERT(token.length && token.length <= input.size());
        column += token.length;
        return token;
    }

protected:
    explicit MadEmbedded(MadSyntax &outer) : syntax(outer) {}
    void Load(Child id, const wxString &title)
    {
        if (!MadSyntax::GetSyntaxFileByTitle(title).empty())
            definitions[id].reset(MadSyntax::GetSyntaxByTitle(title));
    }

    struct Input
    {
        MadLines &lines;
        MadUCQueue &queue;

        int operator()(size_t index = 0)
        {
            while (index >= queue.size())
            {
                if (!queue.empty() && (queue.back().first == '\n' || queue.back().first == '\r')) return -1;
                if (!(lines.*lines.NextUChar)(queue)) return -1;
            }
            const int c = queue[index].first;
            return c == '\n' || c == '\r' ? -1 : c;
        }

        bool matches(const char *s, size_t offset = 0)
        {
            for (; *s; ++s)
                if ((*this)(offset++) != *s) return false;
            return true;
        }
    };

    static constexpr size_t limit = 256;
    static bool identifier(int c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9') || c == '_' || c == '$' || c >= 128;
    }
    static bool space(int c) { return c == ' ' || c == '\t'; }
    virtual Token Read(Input &at, bool paint) = 0;
    // Call only where a JS expression can start. A slash inside a
    // character class cannot start a comment or terminate the literal.
    static size_t RegexLength(Input &at)
    {
        if (at(1) == '/' || at(1) == '*') return 0;
        bool inClass = false;
        for (size_t i = 1; i < limit && at(i) >= 0; ++i)
        {
            if (at(i) == '\\') ++i;
            else if (at(i) == '[') inClass = true;
            else if (at(i) == ']') inClass = false;
            else if (at(i) == '/' && !inClass) return i + 1;
        }
        return 0;
    }
    static bool EndsValue(Input &at, const Token &token)
    {
        if ((token.length == 6 && (at.matches("return") || at.matches("typeof") || at.matches("delete"))) ||
            (token.length == 7 && at.matches("default")) ||
            (token.length == 5 && (at.matches("yield") || at.matches("await") || at.matches("throw"))) ||
            (token.length == 4 && (at.matches("void") || at.matches("case") || at.matches("else"))) ||
            (token.length == 2 && (at.matches("in") || at.matches("of"))) ||
            (token.length == 10 && at.matches("instanceof"))) return false;
        return identifier(at()) || token.style == aeString || at() == ')' || at() == ']';
    }
    Token AttributeText(Input &at)
    {
        const int quote = mode == AttributeDouble ? '"' : '\'';
        size_t n = 0;
        while (n < limit && at(n) >= 0)
            if (at(n++) == quote) { mode = Code; break; }
        return {n, aeString};
    }
    Token Script(Input &at, bool paint);
    template<bool Style = false> Token Word(Input &at, bool paint);

    // Modes from Backtick onwards persist even across empty lines.
    enum Mode { Code, String, Single, Comment, Backtick, Block, Url, AttributeSingle, AttributeDouble,
                TripleSingle, TripleDouble };
    MadSyntax &syntax;
    Child child = Outer;
    wxByte mode = Code, depth = 0, flags = 0, extra = 0;
    bool escaped = false;
    size_t column = 0;
    MadAttributeElement continuation = aeNone;
};
