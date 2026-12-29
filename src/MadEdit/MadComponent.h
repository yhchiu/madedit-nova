#pragma once

#include "MadEmbedded.h"

class MadComponent final : public MadEmbedded
{
    const bool vue;
    enum Region { Text, HtmlTag, ScriptTag, StyleTag, TemplateTag, InScript, InStyle, UnknownTemplate };
    enum { RegionMask = 15, LanguageValue = 16, HtmlComment = 32 };
    // The low bits of extra may hold a pending language during an expression.
    static constexpr wxByte value = 128;

    static bool Name(int c)
    {
        return identifier(c) || c == '-' || c == ':' || c == '.' || c == '@' || c == '#';
    }
    static wxString NameAt(Input &at, size_t offset, size_t &n)
    {
        wxString word;
        for (n = 0; n < limit && Name(at(offset + n)); ++n)
            word += wxUniChar(static_cast<unsigned int>(at(offset + n)));
        return word.Lower();
    }
    static Child Language(int region, const wxString &word)
    {
        if (region == ScriptTag)
        {
            if (word == "js" || word == "javascript") return JavaScript;
            if (word == "ts" || word == "typescript") return TypeScript;
        }
        else if (region == StyleTag)
        {
            if (word == "css") return CSS;
            if (word == "scss") return SCSS;
            if (word == "sass") return Sass;
            if (word == "less") return Less;
        }
        return Outer;
    }
    Token Style(Input &at, bool paint)
    {
        if (mode == Url)
        {
            if (at() == '"' || at() == '\'')
            {
                mode = Code;
                return Script(at, paint);
            }
            size_t n = 0;
            while (n < limit && at(n) >= 0)
            {
                if (n && (at.matches("</", n) || at(n) == '"' || at(n) == '\'')) break;
                const int c = at(n++);
                if (c == ')') { mode = Code; break; }
                if (c == '\\' && at(n) >= 0) ++n;
            }
            return {n, aeString};
        }
        // In preprocessors // is a comment outside unquoted url(...).
        if (child != CSS && mode == Code && (at() | 32) == 'u' && (at(1) | 32) == 'r' &&
            (at(2) | 32) == 'l' && at(3) == '(')
        {
            size_t n = 4;
            while (n < limit && space(at(n))) ++n;
            if (at(n) != '"' && at(n) != '\'') mode = Url;
            return Word<true>(at, paint);
        }
        if (mode != Code || at.matches("/*") || (child != CSS && at.matches("//")) ||
            at() == '"' || at() == '\'') return Script(at, paint);
        if (at() < 128 && palette->m_SpecialWordPrefix.Find(wxChar(at())) != wxNOT_FOUND)
        {
            size_t n = 1;
            while (n < limit && (identifier(at(n)) || at(n) == '-')) ++n;
            return {n, aeSpecialWord};
        }
        return Word<true>(at, paint);
    }
    Token Expression(Input &at, bool paint)
    {
        if (mode == Code && (extra & value))
        {
            // A postfix operator leaves a value on the left of a division.
            if (at.matches("++") || at.matches("--")) return {2, aeDelimiter};
            if (child == TypeScript && at() == '!' && at(1) != '=') return {1, aeDelimiter};
        }
        if (mode == Code && at() == '/' && !(extra & value))
            if (const auto length = RegexLength(at))
            {
                // A tentative regex must not borrow its closing slash
                // from the component's script end tag.
                size_t n;
                if (at(length - 2) != '<' || NameAt(at, length, n) != "script")
                {
                    extra |= value;
                    return {length, aeString};
                }
            }
        auto token = Script(at, paint);
        if (token.style != aeComment && token.style != aeSpace)
        {
            if (EndsValue(at, token)) extra |= value;
            else extra &= ~value;
        }
        return token;
    }
    Token Inside(Input &at, bool paint)
    {
        if (mode == Url && at.matches("</")) mode = Code;
        if (mode == Code && at.matches("</"))
        {
            size_t n;
            const auto name = NameAt(at, 2, n);
            const auto expected = flags == InScript ? "script" : flags == InStyle ? "style" : "template";
            if (name == expected && (at(n + 2) == '>' || space(at(n + 2)) || at(n + 2) < 0))
            {
                flags = HtmlTag;
                extra = 0;
                child = Outer;
                palette = &syntax;
                return {n + 2, aeSpecialWord};
            }
        }
        if (child == Outer)
        {
            size_t n = 1;
            while (n < limit && at(n) >= 0 && at(n) != '<') ++n;
            return {n, aeText};
        }
        return flags == InStyle ? Style(at, paint) : Expression(at, paint);
    }

    Token Tag(Input &at)
    {
        const int region = flags & RegionMask;
        const int c = at();
        if (c == '>' || at.matches("/>"))
        {
            flags = Text;
            if (c == '>')
            {
                if (region == ScriptTag) flags = InScript;
                if (region == StyleTag) flags = InStyle;
                if (region == TemplateTag && extra) flags = UnknownTemplate;
                if (flags == InScript || flags == InStyle) child = static_cast<Child>(extra);
            }
            extra = 0;
            return {c == '>' ? 1u : 2u, aeDelimiter};
        }
        if (space(c)) return {1, aeSpace};
        const bool quote = c == '"' || c == '\'';
        if ((flags & LanguageValue) && (quote || Name(c)))
        {
            size_t n;
            auto word = NameAt(at, quote ? 1 : 0, n);
            if (quote && at(n + 1) != c) word.clear();
            extra = region == TemplateTag ? wxByte(word != "html") : wxByte(Language(region, word));
            flags = region;
            if (!quote) return {n, aeString};
        }
        if (quote)
        {
            mode = c == '"' ? AttributeDouble : AttributeSingle;
            return {1, aeString};
        }
        if (Name(c))
        {
            size_t n;
            if (NameAt(at, 0, n) == "lang" && region != HtmlTag) flags |= LanguageValue;
            return {n, aeDirective};
        }
        return {1, aeDelimiter};
    }

public:
    MadComponent(MadSyntax &outer, bool isVue) : MadEmbedded(outer), vue(isVue)
    {
        Load(JavaScript, "JavaScript");
        Load(TypeScript, "TypeScript");
        Load(CSS, "CSS");
        Load(SCSS, "SCSS");
        Load(Sass, "Sass");
        Load(Less, "Less");
    }

    Token Read(Input &at, bool paint) override
    {
        if (flags == HtmlComment)
        {
            size_t n = 0;
            while (n < limit && at(n) >= 0)
            {
                if (at.matches("-->", n))
                {
                    flags = Text;
                    mode = Code;
                    n += 3;
                    break;
                }
                ++n;
            }
            return {n, aeComment};
        }
        if (depth)
        {
            if (mode == Code)
            {
                if (at() == '{' && depth < 255) ++depth;
                if (at() == '}' && (depth > 1 || !vue || at(1) == '}') && !--depth)
                {
                    extra &= ~value;
                    child = Outer;
                    palette = &syntax;
                    return {vue ? 2u : 1u, aeDelimiter};
                }
            }
            return Expression(at, paint);
        }
        if (mode == AttributeSingle || mode == AttributeDouble) return AttributeText(at);
        if (flags == InScript || flags == InStyle || flags == UnknownTemplate) return Inside(at, paint);
        if (at() == '{' && (!vue || at(1) == '{'))
        {
            depth = 1;
            child = JavaScript;
            return {vue ? 2u : 1u, aeDelimiter};
        }
        if (flags != Text) return Tag(at);
        if (at.matches("<!--"))
        {
            flags = HtmlComment;
            mode = Block;
            return {4, aeComment};
        }
        if (at() == '<')
        {
            const bool closing = at(1) == '/';
            const size_t offset = closing ? 2 : 1;
            size_t n;
            const auto name = NameAt(at, offset, n);
            if (n)
            {
                flags = HtmlTag;
                if (!closing)
                {
                    if (name == "script") { flags = ScriptTag; extra = JavaScript; }
                    if (name == "style") { flags = StyleTag; extra = CSS; }
                    if (name == "template") flags = TemplateTag;
                }
                return {offset + n, aeSpecialWord};
            }
        }
        size_t n = 1;
        while (n < limit && at(n) >= 0 && at(n) != '<' && at(n) != '{') ++n;
        return {n, aeText};
    }
};
