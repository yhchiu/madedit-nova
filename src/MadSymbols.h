#ifndef MAD_SYMBOLS_H
#define MAD_SYMBOLS_H

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

enum class MadSymbolRole { Definition, Declaration, Reference };
enum class MadSymbolKind { Type, Method, Function, Identifier };
enum class MadScope { Explicit, Global, Lexical, Unknown };

struct MadSymbol
{
    std::string name, scope, context;
    MadSymbolRole role;
    MadSymbolKind kind;
    MadScope binding;
    uint32_t begin, end, line; // Half-open original byte offsets, one-based line.

    std::string enclosing; // Lexical context for a relative qualifier.

    std::string Qualified() const { return scope.empty() ? name : scope + "::" + name; }
};

struct MadSymbols
{
    static constexpr size_t MaxBytes = 4 * 1024 * 1024;
    static unsigned NormalizeSource(std::string &text, std::string_view encoding);
    enum Status { Ok, Binary, Limit } status = Ok;
    std::vector<MadSymbol> entries;

    // A lexical C/C++ provider. Identifiers use the ASCII subset and source
    // positions never refer to the decoded display string.
    static MadSymbols Cpp(std::string_view bytes, std::string_view encoding = {});
    enum class Language { Unsupported, Cxx, Python, JavaScript };
    static MadSymbols Parse(Language language, std::string_view bytes, std::string_view encoding = {});
};

#endif
