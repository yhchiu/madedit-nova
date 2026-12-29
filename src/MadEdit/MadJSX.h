#pragma once

#include "MadEmbedded.h"

class MadJSX final : public MadEmbedded
{
    // Four five-bit frames alternate between an element depth and a
    // brace depth. Expressions also remember if they return to attributes.
    // Pack only the continuation into the existing three spare bytes.
    enum { Tag = 1, Closing = 2, Name = 4, Value = 8, Attribute = 16 };
    unsigned Stack() const { return (unsigned(flags >> 4) << 16) | (unsigned(depth) << 8) | extra; }
    void Save(unsigned stack, unsigned bits)
    {
        flags = wxByte(((stack >> 16) << 4) | bits);
        depth = wxByte(stack >> 8);
        extra = wxByte(stack);
    }
    static bool TagChar(int c)
    {
        return identifier(c) || c == '-' || c == ':' || c == '.';
    }
    static bool Opens(Input &at)
    {
        if (at(1) == '>') return true; // fragment
        if (!identifier(at(1)) || (at(1) >= '0' && at(1) <= '9')) return false;
        size_t n = 1;
        while (n < limit && TagChar(at(n))) ++n;
        while (n < limit && space(at(n))) ++n;
        // Generic arrow parameters. Calls like f<T>() are excluded by
        // the preceding value, independently of whitespace.
        if (at(n) == ',' || at.matches("extends ", n)) return false;
        if (at(n) == '>' && at(n + 1) == '(')
        {
            n += 2;
            while (n < limit && at(n) >= 0 && at(n) != ')') ++n;
            if (at(n) == ')')
            {
                ++n;
                while (n < limit && space(at(n))) ++n;
                if (at.matches("=>", n)) return false;
            }
        }
        return true;
    }

public:
    explicit MadJSX(MadSyntax &outer) : MadEmbedded(outer) {}

    Token Read(Input &at, bool paint) override
    {
        unsigned stack = Stack(), bits = flags & 15;
        const int c = at();
        const bool markup = (stack && stack < 32) || (stack >= 1024 && stack < 32768);
        if (mode == AttributeSingle || mode == AttributeDouble) return AttributeText(at);
        if (mode != Code) return Script(at, paint);
        if (space(c)) return Word(at, paint);
        if (bits & Tag)
        {
            if (c == '"' || c == '\'')
            {
                mode = c == '"' ? AttributeDouble : AttributeSingle;
                return {1, aeString};
            }
            // The first angle pair after a component name can be a
            // TypeScript type argument. Keep the enclosing tag open.
            if (bits & Value)
            {
                if (c == '>') Save(stack, Tag);
                return Word(at, paint);
            }
            if (c == '<' && !(bits & (Closing | Name)) && identifier(at(1)))
            {
                Save(stack, Tag | Value);
                return {1, aeDelimiter};
            }
            if (c == '>' || at.matches("/>"))
            {
                if ((bits & Closing) || c == '/')
                    stack = (stack & 31) == 1 ? stack >> 5 : stack - 1;
                Save(stack, Value);
                return {c == '/' ? 2u : 1u, aeDelimiter};
            }
            if (TagChar(c))
            {
                size_t n = 1;
                while (n < limit && TagChar(at(n))) ++n;
                Save(stack, Tag | (bits & Closing));
                return {n, bits & Name ? aeSpecialWord : aeDirective};
            }
        }
        if (markup && c == '{')
        {
            Save((stack << 5) | (bits & Tag ? Attribute : 0) | 1, 0);
            return {1, aeDelimiter};
        }
        if (markup && at.matches("</"))
        {
            Save(stack, Tag | Closing | Name);
            return {2, aeDelimiter};
        }
        if (!markup && at.matches("<<"))
        {
            Save(stack, 0);
            return {2, aeDelimiter};
        }
        if (!markup && c == '/' && !(bits & Value) && at(1) != '/' && at(1) != '*')
        {
            bool inClass = false;
            for (size_t i = 1; i < limit && at(i) >= 0; ++i)
            {
                if (at(i) == '\\') ++i;
                else if (at(i) == '[') inClass = true;
                else if (at(i) == ']') inClass = false;
                else if (at(i) == '/' && !inClass)
                {
                    Save(stack, Value);
                    return {i + 1, aeString};
                }
            }
        }
        if (c == '<' && (markup || !(bits & Value) || column == 0) && Opens(at))
        {
            if (!markup && stack < 1024) stack = (stack << 5) | 1;
            else if (markup && (stack & 31) < 31) ++stack;
            else return {1, aeDelimiter};
            Save(stack, Tag | Name);
            return {1, aeDelimiter};
        }
        if (bits & Tag) return {1, aeDelimiter};
        if (markup)
        {
            size_t n = 1;
            while (n < limit && at(n) >= 0 && at(n) != '{' && at(n) != '<') ++n;
            return {n, aeText};
        }
        if (stack && c == '}')
        {
            if ((stack & 15) == 1) Save(stack >> 5, stack & Attribute ? Tag : 0);
            else Save(stack - 1, Value);
            return {1, aeDelimiter};
        }
        if (stack && c == '{' && (stack & 15) != 15) ++stack;
        auto token = Script(at, paint);
        if (token.style != aeComment)
        {
            const bool prefix = (token.length == 6 && at.matches("return")) ||
                                (token.length == 7 && at.matches("default")) ||
                                (token.length == 5 && at.matches("yield"));
            const bool value = identifier(c) || token.style == aeString || c == ')' || c == ']';
            Save(stack, value && !prefix ? Value : 0);
        }
        return token;
    }
};
