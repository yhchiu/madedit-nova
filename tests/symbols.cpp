#include "MadSymbols.h"

#include <stdexcept>
#include <algorithm>

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(#expr); } while (0)

int main()
{
    using Role = MadSymbolRole;
    using Kind = MadSymbolKind;
    for (bool py : {false, true})
    {
        const std::string source = py ?
            u8"\ufeff# run()\r\nclass A:\n    def run(self):\n        self.run()\n"
            "        \"\"\"run()\"\"\"\nclass B:\n    def run(self): pass\nrun()\n" :
            "/* run() */ class A { run(): void { this.run(); } }\n"
            "const str = `run()`; class B { run() {} } // run()\n"
            "const f = (v) => run(v);";
        using Lang = MadSymbols::Language;
        auto parsed = MadSymbols::Parse(py ? Lang::Python : Lang::JavaScript, source, "UTF-8");
        CHECK(parsed.status == MadSymbols::Ok);
        std::vector<MadSymbol> calls;
        for (const auto &entry : parsed.entries)
        {
            CHECK(source.substr(entry.begin, entry.end - entry.begin) == entry.name);
            if (entry.name == "run") calls.push_back(entry);
            if (entry.name == "f") CHECK(entry.kind == Kind::Function && entry.role == Role::Definition);
        }
        CHECK(calls.size() == 4 && calls[0].Qualified() == "A::run" && calls[0].role == Role::Definition);
        CHECK(calls[1].binding == MadScope::Explicit && calls[1].scope == "A");
        CHECK(calls[2].Qualified() == "B::run" && calls[3].scope.empty());
    }
    const std::string code = u8"\ufeff/*中文*/ namespace demo {\r\n"
        "struct A { int run(int); }; class B { void run() {} };\r"
        "int A::run(\n int n) const {\n"
        " // run()\n const char *s = \"\\\" run()\"; /* run() */\n"
        " auto r = u8R\"tag(\" run())tag\"; return run(n-1); }\n"
        "void test(){ A a; B *b; a.run(1); b->run(); } }";
    const auto result = MadSymbols::Cpp(code);
    CHECK(result.status == MadSymbols::Ok);
    std::vector<MadSymbol> hits;
    for (const auto &symbol : result.entries)
    {
        CHECK(code.substr(symbol.begin, symbol.end - symbol.begin) == symbol.name);
        if (symbol.name == "run") hits.push_back(symbol);
    }
    CHECK(hits.size() == 6);
    CHECK(hits[0].role == Role::Declaration && hits[0].kind == Kind::Method);
    CHECK(hits[1].role == Role::Definition && hits[1].Qualified() == "demo::B::run");
    CHECK(hits[2].role == Role::Definition && hits[2].Qualified() == "demo::A::run" && hits[2].line == 3);
    CHECK(hits[3].role == Role::Reference && hits[3].scope == "demo::A");
    CHECK(hits[4].role == Role::Reference && hits[4].scope == "A");
    CHECK(hits[5].role == Role::Reference && hits[5].scope == "B");
    for (const auto &prefix : {std::string("\xef\xbb\xbf//中文\r\n"), std::string("/*\xa4\xa4*/"),
                               std::string("\"\xa5\x5c\";")})
    {
        auto sample = MadSymbols::Cpp(prefix + "void work() {}");
        CHECK(sample.entries.size() == 1 && sample.entries[0].begin == prefix.size() + 5);
    }
    auto numeric = MadSymbols::Cpp(u8"int n = 1'000; int x = 0xA'B; char q = 'D';"
                                   "void work(){ work(); work中(); 中文work(); }", "UTF-8");
    CHECK(std::count_if(numeric.entries.begin(), numeric.entries.end(), [](const MadSymbol &item) {
        return item.name == "work";
    }) == 2);
    for (const auto &symbol : numeric.entries) CHECK(symbol.name != "D");
    auto wide = MadSymbols::Cpp(std::string("\xff\xfe" "A\0(\0)\0", 8));
    CHECK(wide.entries.size() == 1 && wide.entries[0].begin == 2 && wide.entries[0].end == 4);
    CHECK(MadSymbols::Cpp(std::string("a\0b", 3)).status == MadSymbols::Binary);
    CHECK(MadSymbols::Cpp(std::string(250001, ';')).status == MadSymbols::Limit);
    CHECK(MadSymbols::Cpp(std::string(MadSymbols::MaxBytes + 1, ' ')).status == MadSymbols::Limit);
}
