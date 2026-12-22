#include "MadGoto.h"
#include "MadEdit/MadEdit.h"
#include "MadEditFrame.h"

namespace
{
wxString Label(const MadSymbol &symbol)
{
    const auto kind = symbol.kind == MadSymbolKind::Type ? _("Type") :
                      symbol.kind == MadSymbolKind::Method ? _("Method") :
                      symbol.kind == MadSymbolKind::Function ? _("Function") : _("Identifier");
    const auto role = symbol.role == MadSymbolRole::Definition ? _("Definition") :
                      symbol.role == MadSymbolRole::Declaration ? _("Declaration") : _("Candidate reference");
    return role + " / " + kind + wxString::Format("  %u", symbol.line);
}
}

bool MadGotoSource::SymbolsCurrent() const
{
    auto *editor = frame.FindDocument(origin.id);
    return editor && symbols && editor->Document().Version() == symbolVersion &&
           editor->GetEncodingName() == symbolEncoding && editor->GetSyntaxTitle() == "C/C++" &&
           editor->IsTextFile() && editor->GetEditMode() == emTextMode;
}

MadQuickCandidates MadGotoSource::Symbols(const wxString &filter)
{
    MadQuickCandidates result{filter};
    auto *editor = frame.FindDocument(origin.id);
    if (!editor || !editor->IsTextFile() || editor->GetEditMode() != emTextMode ||
        editor->GetSyntaxTitle() != "C/C++")
    {
        status = _("Symbols require C/C++ syntax in text mode.");
        return result;
    }
    if (!SymbolsCurrent())
    {
        MadDocumentSnapshot snapshot;
        const auto limit = std::min<long>({MadSymbols::MaxBytes,
            frame.m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000),
            frame.m_Config->ReadLong("/MadEdit/MaxTextFileSize", 10000000)});
        if (limit <= 0 || editor->ReadSnapshot(limit, snapshot) != MadReadResult::Success)
        {
            status = _("Document exceeds the symbol scan limit.");
            return result;
        }
        symbolVersion = snapshot.version;
        symbolEncoding = snapshot.encoding;
        symbols = MadSymbols::Cpp({reinterpret_cast<const char *>(snapshot.bytes.data()), snapshot.bytes.size()},
                                  snapshot.encoding.utf8_string());
    }
    if (symbols->status == MadSymbols::Binary) status = _("Binary content cannot be indexed.");
    else if (symbols->status == MadSymbols::Limit) status = _("Symbol scan limit reached.");
    else if (symbols->entries.empty()) status = _("No recognizable C/C++ symbols.");
    else status = _("C/C++ lexical matches (ASCII identifiers).");
    for (const auto &symbol : symbols->entries)
    {
        const auto id = wxString::Format("symbol:%llu:%u", (unsigned long long)symbolVersion, symbol.begin);
        auto &target = targets[id];
        target.id = origin.id;
        target.caret.pos = symbol.begin;
        result.items.push_back({id, wxString::FromUTF8(symbol.Qualified()), Label(symbol), {}});
    }
    return result;
}
