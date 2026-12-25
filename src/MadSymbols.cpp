#include "MadSymbols.h"
#include <algorithm>
#include <map>
#include <set>

namespace
{
using Text = std::string_view;
using Role = MadSymbolRole;
using Kind = MadSymbolKind;

bool Word(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool Keyword(Text word)
{
    static const std::set<Text> words{
        "alignas","alignof","asm","auto","bool","break","case","catch","char","char16_t",
        "char32_t","class","const","constexpr","const_cast","continue","decltype","default",
        "delete","do","double","dynamic_cast","else","enum","explicit","export","extern",
        "false","float","for","friend","goto","if","inline","int","long","mutable","namespace",
        "new","noexcept","nullptr","operator","override","private","protected","public","register",
        "reinterpret_cast","return","short","signed","sizeof","static","static_assert","static_cast",
        "struct","switch","template","this","thread_local","throw","true","try","typedef","typeid",
        "typename","union","unsigned","using","virtual","void","volatile","wchar_t","while"
    };
    return words.count(word);
}

}

// Produce one ASCII placeholder per code unit. A DBCS trail byte may
// otherwise act as a brace or escape the closing quote in a string.
unsigned MadSymbols::NormalizeSource(std::string &text, Text encoding)
{
    Text bytes(text);
    const bool wide32 = encoding.substr(0, 6) == "UTF-32" ||
        bytes.substr(0, 4) == Text("\xff\xfe\0\0", 4) || bytes.substr(0, 4) == Text("\0\0\xfe\xff", 4);
    const bool wide16 = encoding.substr(0, 6) == "UTF-16" ||
        bytes.substr(0, 2) == "\xff\xfe" || bytes.substr(0, 2) == "\xfe\xff";
    if (wide32 || wide16)
    {
        const unsigned width = wide32 ? 4 : 2;
        const bool big = encoding.find("BE") != Text::npos ||
            bytes.substr(0, 2) == "\xfe\xff" || bytes.substr(0, 4) == Text("\0\0\xfe\xff", 4);
        if (text.size() % width) return 0;
        for (size_t i = 0; i < text.size(); i += width)
        {
            unsigned value = 0;
            for (unsigned j = 0; j < width; ++j)
                value = value * 256 + (unsigned char)text[i + (big ? j : width - 1 - j)];
            if (!value) return 0;
            text[i / width] = value < 128 ? char(value) : value == 0xfeff ? ' ' : char(0x80);
        }
        text.resize(text.size() / width);
        return width;
    }
    if (text.find('\0') != Text::npos) return 0;
    const bool utf8 = bytes.substr(0, 3) == "\xef\xbb\xbf" || encoding == "UTF-8";
    if (bytes.substr(0, 3) == "\xef\xbb\xbf") text.replace(0, 3, "   ");
    for (size_t i = 0; i < text.size(); ++i)
    {
        const unsigned char c = text[i];
        if (c < 128) continue;
        text[i] = char(0x80);
        if (!utf8 && i + 1 < text.size() && (unsigned char)text[i+1] >= 0x40 &&
            (encoding == "BIG5" || encoding == "GBK" || encoding == "SHIFT-JIS" || encoding.empty()))
            text[++i] = char(0x80);
    }
    return 1;
}

namespace
{
struct Token
{
    Text text;
    uint32_t offset, line, close = 0;
};

// Match parentheses once so nested calls don't require repeated scans.
bool Lex(Text text, std::vector<Token> &tokens, MadSymbols::Language language = MadSymbols::Language::Cxx)
{
    const bool python = language == MadSymbols::Language::Python;
    const bool js = language == MadSymbols::Language::JavaScript;
    std::vector<size_t> opens;
    uint32_t line = 1;
    for (size_t i = 0; i < text.size(); )
    {
        if (tokens.size() >= 250000) return false;
        const auto start = i;
        const char c = text[i++];
        if (c == '\n' || c == '\r')
        {
            if (c == '\r' && i < text.size() && text[i] == '\n') ++i;
            ++line;
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\f' || c == '\v') continue;
        const auto pair = text.substr(start, 2);
        if ((!python && pair == "//") || (!js && c == '#'))
        {
            while (i < text.size())
            {
                if (text[i] == '\r' || text[i] == '\n')
                {
                    if (text[i-1] != '\\') break;
                    if (text[i] == '\r' && i+1 < text.size() && text[i+1] == '\n') ++i;
                    ++line;
                }
                ++i;
            }
            continue;
        }
        // Recognize encoding prefixes before the identifier scanner.
        if (!python && !js && (c == 'L' || c == 'u' || c == 'U'))
        {
            size_t literal = i + (c == 'u' && i < text.size() && text[i] == '8');
            if (text.substr(literal, 2) == "R\"" || text.substr(literal, 1) == "\"" ||
                text.substr(literal, 1) == "'")
            {
                i = literal;
                continue;
            }
        }
        const bool triple = python && (c == '"' || c == '\'') &&
                            i + 1 < text.size() && text[i] == c && text[i + 1] == c;
        const bool raw = !python && !js && pair == "R\"";
        if ((!python && pair == "/*") || raw || c == '"' || c == '\'' || (js && c == '`'))
        {
            if (triple)
            {
                i += 2;
                while (i < text.size())
                {
                    if (text.substr(i, 3) == text.substr(start, 3)) { i += 3; break; }
                    if (text[i++] == '\\' && i < text.size()) ++i;
                }
            }
            else if (pair == "/*")
            {
                const auto end = text.find("*/", i + 1);
                i = end == Text::npos ? text.size() : end + 2;
            }
            else if (raw)
            {
                const auto open = text.find('(', i + 1);
                if (open == Text::npos || open - i > 17) break;
                const auto delimiter = ")" + std::string(text.substr(i + 1, open - i - 1)) + "\"";
                const auto end = text.find(delimiter, open + 1);
                i = end == Text::npos ? text.size() : end + delimiter.size();
            }
            else
            {
                while (i < text.size())
                {
                    if (text[i++] == c) break;
                    if (text[i-1] == '\\' && i < text.size()) ++i;
                }
            }
            for (size_t j = start; j < i; ++j)
                if (text[j] == '\r' || (text[j] == '\n' && text[j-1] != '\r')) ++line;
            continue;
        }
        const auto digit = [](char value) { return value >= '0' && value <= '9'; };
        if (Word(c) || digit(c) || c == char(0x80))
        {
            bool ascii = c != char(0x80);
            while (i < text.size())
            {
                if (text[i] == char(0x80)) ascii = false;
                else if (digit(c) && text[i] == '\'' && i+1 < text.size() &&
                         (digit(text[i+1]) || Word(text[i+1]))) ++i;
                else if (!Word(text[i]) && !digit(text[i])) break;
                ++i;
            }
            // Unsupported names must not create partial ASCII matches.
            if (!ascii) continue;
        }
        else if (pair == "::" || pair == "->" || (js && pair == "=>")) ++i;
        if (i - start > 256) return false;
        if (c == '(') opens.push_back(tokens.size());
        else if (c == ')' && !opens.empty())
        {
            tokens[opens.back()].close = uint32_t(tokens.size());
            opens.pop_back();
        }
        tokens.push_back({text.substr(start, i - start), uint32_t(start), line});
    }
    return true;
}

std::string Join(const std::string &outer, Text inner)
{
    return outer.empty() ? std::string(inner) : outer + "::" + std::string(inner);
}

bool Append(MadSymbols &result, size_t &remaining, Text bytes, Text text, unsigned width,
            const Token &token, const std::string &scope, Role role, Kind kind,
            MadScope binding, const std::string &enclosing = {})
{
    const auto name = token.text;
    const auto pos = token.offset;
    size_t start = pos, end = pos + name.size();
    while (start && pos - start < 40 && text[start-1] != '\r' && text[start-1] != '\n') --start;
    while (end < text.size() && end - pos < 64 && text[end] != '\r' && text[end] != '\n') ++end;
    // Trim incomplete multibyte sequences at the context boundaries.
    if (pos - start == 40)
        while (start < pos && text[start] == char(0x80)) ++start;
    if (end - pos >= 64)
        while (end > pos && text[end-1] == char(0x80)) --end;
    size_t cost = 448 + name.size() + scope.size() + enclosing.size() + (end - start) * width;
    if (cost > remaining) return false;
    remaining -= cost;
    std::string context(bytes.substr(start * width, (end - start) * width));
    result.entries.push_back({std::string(name), scope, std::move(context),
                              role, kind, binding, pos * width,
                              uint32_t(pos + name.size()) * width, token.line, enclosing});
    return true;
}

struct Block
{
    std::string scope;
    bool type = false, function = false;
    std::map<Text, std::string> objects;
};
}

MadSymbols MadSymbols::Cpp(Text bytes, Text encoding)
{
    if (bytes.size() > MaxBytes) return {Limit, {}};
    std::string text(bytes);
    const unsigned width = MadSymbols::NormalizeSource(text, encoding);
    if (!width) return {Binary, {}};
    std::vector<Token> tokens;
    if (!Lex(text, tokens)) return {Limit, {}};
    const auto at = [&](size_t i) -> Text { return i < tokens.size() ? tokens[i].text : Text{}; };
    const auto word = [&](size_t i) { return !at(i).empty() && Word(at(i)[0]); };
    const auto qualifier = [&](size_t &start) {
        size_t first = start;
        while (start - first < 128 && at(first - 1) == "::" && word(first - 2) && !Keyword(at(first - 2)))
            first -= 2;
        std::string result;
        for (size_t j = first; j < start && result.size() < 512; j += 2)
            result = Join(result, at(j));
        start = first;
        return result;
    };

    MadSymbols result;
    std::vector<Block> blocks(1);
    std::map<size_t, Block> bodies;
    std::set<std::string> types;
    size_t remaining = 8 * 1024 * 1024;
    for (size_t i = 0; i < tokens.size(); ++i)
    {
        auto &block = blocks.back();
        const auto name = at(i), prev = at(i-1), next = at(i+1);
        if (name == "{")
        {
            if (blocks.size() > 128) return {Limit, {}};
            auto it = bodies.find(i);
            blocks.push_back(it == bodies.end() ? Block{block.scope, block.type, block.function} :
                             std::move(it->second));
            continue;
        }
        if (name == "}" && blocks.size() > 1) { blocks.pop_back(); continue; }
        if (!word(i) || Keyword(name)) continue;
        size_t first = i;
        auto scope = qualifier(first);
        if (at(first-1) == "namespace")
        {
            if (block.scope.size() > 512) return {Limit, {}};
            if (next == "{") bodies[i+1] = {Join(block.scope, Join(scope, name))};
            continue;
        }
        const bool absolute = at(first-1) == "::";
        if (!absolute && !scope.empty() && !block.scope.empty() && !block.function)
            scope = Join(block.scope, scope);
        auto binding = absolute ? MadScope::Global : scope.empty() ? MadScope::Lexical : MadScope::Explicit;
        if (!absolute && scope.empty()) scope = block.scope;
        if (scope.size() > 512) return {Limit, {}};
        auto role = Role::Reference;
        auto kind = Kind::Identifier;
        const bool member = prev == "." || prev == "->";
        if (member && at(i-2) != "this")
        {
            scope.clear();
            if (at(i-2) == ")" && at(i-3) == "(" && word(i-4))
                scope = at(i-4);
            else for (auto it = blocks.rbegin(); it != blocks.rend(); ++it)
            {
                auto obj = it->objects.find(at(i-2));
                if (obj != it->objects.end()) { scope = obj->second; break; }
            }
            binding = scope.empty() ? MadScope::Unknown : MadScope::Explicit;
        }
        if ((prev == "class" || prev == "struct" || prev == "union") &&
            (next == "{" || next == ":" || next == "final" || next == ";"))
        {
            kind = Kind::Type;
            role = next == ";" ? Role::Declaration : Role::Definition;
            auto type = Join(scope, name);
            types.insert(type);
            size_t j = i + 1;
            while (j < tokens.size() && j - i < 256 && at(j) != ";" && at(j) != "{") ++j;
            if (at(j) == "{") bodies[j] = {type, true};
        }
        else if (next == "(")
        {
            kind = member || block.type || types.count(scope) ? Kind::Method : Kind::Function;
            const auto prefix = at(first-1);
            const auto close = tokens[i+1].close;
            const bool typed = (word(first-1) && prefix != "return" && prefix != "throw" &&
                                prefix != "new" && prefix != "delete") || prefix == "*" ||
                                prefix == "&" || prefix == ">" || prefix == "~";
            if (close && !block.function && !member &&
                (typed || (!scope.empty() && (scope == name || at(i-2) == name))))
            {
                size_t j = close + 1;
                while (at(j) == "const" || at(j) == "override" || at(j) == "final" ||
                       at(j) == "noexcept" || at(j) == "&" || at(j) == "volatile") ++j;
                if (at(j) == "->" || at(j) == ":")
                    while (j < tokens.size() && j - close < 256 && at(j) != "{" && at(j) != ";") ++j;
                if (at(j) == "{")
                {
                    role = Role::Definition;
                    bodies[j] = {scope, block.type || types.count(scope) != 0, true};
                }
                else if (at(j) == ";" || at(j) == "=") role = Role::Declaration;
            }
        }
        else if (!member)
        {
            // Infer simple local object and pointer receivers, e.g. A a; a.run().
            size_t type = i - 1;
            while (at(type) == "*" || at(type) == "&") --type;
            if (word(type) && !Keyword(at(type)))
            {
                const auto base = at(type);
                block.objects[name] = Join(qualifier(type), base);
            }
        }
        if (role != Role::Reference) binding = MadScope::Explicit;
        const auto &token = tokens[i];
        const auto enclosing = role == Role::Reference && binding == MadScope::Explicit &&
                               (member || block.function) ? block.scope : std::string();
        if (!Append(result, remaining, bytes, text, width, token, scope, role, kind, binding, enclosing))
            return {Limit, {}};
    }
    return result;
}

MadSymbols MadSymbols::Parse(Language language, Text bytes, Text encoding)
{
    if (language == Language::Cxx) return Cpp(bytes, encoding);
    if (language == Language::Unsupported) return {};
    if (bytes.size() > MaxBytes) return {Limit, {}};
    std::string text(bytes);
    const auto width = MadSymbols::NormalizeSource(text, encoding);
    if (!width) return {Binary, {}};
    std::vector<Token> tokens;
    if (!Lex(text, tokens, language)) return {Limit, {}};
    const bool python = language == Language::Python;
    auto at = [&](size_t i) { return i < tokens.size() ? tokens[i].text : Text{}; };
    auto identifier = [&](size_t i) { return !at(i).empty() && Word(at(i)[0]); };
    static const std::set<Text> common{"class","return","if","else","for","while","in",
        "try","finally","break","continue","import","from","async","await","yield"};
    static const std::set<Text> pyKeywords{"def","self","cls","pass","None","True","False",
        "and","or","not","is","as","except","with","raise","lambda","elif","del"};
    static const std::set<Text> jsKeywords{"function","var","let","const","new","export","default",
        "interface","extends","implements","this","true","false","null","undefined","switch",
        "case","throw","catch","typeof","public","private","static","type","void","as"};

    MadSymbols result;
    size_t remaining = 8 * 1024 * 1024;
    // A class lasts until dedent in Python or its matching brace in JS/TS.
    struct Class { std::string name; int depth; };
    std::vector<Class> classes;
    std::string pending;
    int braces = 0, indent = 0;
    uint32_t lastLine = 0;
    for (size_t i = 0; i < tokens.size(); ++i)
    {
        const auto &token = tokens[i];
        const auto name = token.text;
        if (python && token.line != lastLine)
        {
            lastLine = token.line;
            size_t pos = token.offset;
            while (pos && text[pos-1] != '\r' && text[pos-1] != '\n') --pos;
            if (!pos && bytes.substr(0, 3) == "\xef\xbb\xbf") pos = 3;
            indent = 0;
            for (; pos < token.offset && (text[pos] == ' ' || text[pos] == '\t'); ++pos)
                indent += text[pos] == '\t' ? 8 - indent % 8 : 1;
            while (!classes.empty() && indent <= classes.back().depth) classes.pop_back();
        }
        if (!python)
        {
            if (name == "{")
            {
                ++braces;
                if (!pending.empty()) classes.push_back({pending, braces});
                pending.clear();
            }
            if (name == "}")
            {
                if (!classes.empty() && classes.back().depth == braces) classes.pop_back();
                if (braces) --braces;
            }
            if (name == ";") pending.clear();
        }
        if (!identifier(i) || common.count(name) || (python ? pyKeywords : jsKeywords).count(name)) continue;
        const auto prev = at(i-1), next = at(i+1);
        const bool type = prev == "class" || (!python && prev == "interface");
        const bool property = prev == ".";
        const bool method = !python && !classes.empty() && classes.back().depth == braces &&
                            next == "(" && !property && prev != "=";
        const bool function = python ? prev == "def" :
            prev == "function" || (prev == "*" && at(i-2) == "function") || method;
        const bool variable = python ? (!property && next == "=" && at(i+2) != "=" &&
            (i == 0 || tokens[i-1].line != token.line)) :
            (prev == "const" || prev == "let" || prev == "var" || prev == "type");
        const bool defined = type || function || variable;
        const bool arrow = !python && variable && next == "=" &&
            (at(i+2) == "function" || at(i+2) == "async" || at(i+3) == "=>" ||
             (at(i+2) == "(" && at(tokens[i+2].close + 1) == "=>"));
        std::string scope = classes.empty() ? "" : classes.back().name;
        auto binding = MadScope::Lexical;
        if (property)
        {
            const auto owner = at(i-2);
            if (owner == "self" || owner == "cls" || owner == "this")
                binding = MadScope::Explicit;
            else if (identifier(i-2) && owner.front() >= 'A' && owner.front() <= 'Z')
            {
                binding = MadScope::Explicit;
                scope = std::string(owner);
            }
            else
            {
                binding = MadScope::Unknown;
                scope.clear();
            }
        }
        auto kind = Kind::Identifier;
        if (type) kind = Kind::Type;
        else if (function || arrow || next == "(")
            kind = property || !scope.empty() ? Kind::Method : Kind::Function;
        if (type)
        {
            const auto qualified = Join(scope, name);
            if (qualified.size() > 512) return {Limit, {}};
            if (python) classes.push_back({qualified, indent});
            else pending = qualified;
        }
        if (!defined && !property && next == "(" && name.front() >= 'A' && name.front() <= 'Z')
            kind = Kind::Identifier; // allow a class constructor or a function
        if (!Append(result, remaining, bytes, text, width, token, scope,
                    defined ? Role::Definition : Role::Reference, kind, binding))
            return {Limit, {}};
    }
    return result;
}
