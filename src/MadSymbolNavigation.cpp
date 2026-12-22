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
        const auto limit = MadSymbolIndex::Limit(frame);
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

bool MadGotoSource::Current(const wxString &id)
{
    if (id.StartsWith("symbol:")) return SymbolsCurrent();
    auto it = revisions.find(id);
    if (it == revisions.end()) return true;
    if (folderVersion == frame.Workspace().Version() && it->second->Current(frame, temporary))
        return true;
    status = _("Source changed. Updating symbols...");
    if (!frame.SymbolIndex().Pending()) frame.RefreshSymbols();
    retry = true;
    scanning = true;
    return false;
}

MadQuickCandidates MadGotoSource::Project(const wxString &file, const wxString &filter)
{
    auto &index = frame.SymbolIndex();
    indexing = true;
    scanning = index.Pending();
    indexVersion = index.Version();
    MadQuickCandidates result{filter};
    auto hits = index.Lookup(frame, temporary);
    status = index.Status();
    wxString previous;
    bool match = false;
    for (const auto &hit : hits)
    {
        const auto &rev = *hit.file;
        if (rev.relative != previous)
        {
            previous = rev.relative;
            match = MadQuickMatches(previous, file);
        }
        if (!match) continue;
        const auto &symbol = *hit.symbol;
        const auto title = wxString::FromUTF8(symbol.Qualified());
        if (!MadQuickMatches(title, filter)) continue;
        if (result.items.size() == 2000)
        {
            status = _("Showing first 2000 matches. Narrow the search.");
            break;
        }
        const auto key = wxString::Format("project:%llu:%llu:%u:%u:",
            (unsigned long long)rev.id, (unsigned long long)rev.version, rev.disk.checksum, symbol.begin) + rev.path;
        revisions[key] = hit.file;
        auto &target = targets[key];
        target.id = rev.id;
        target.path = rev.path;
        target.caret.pos = symbol.begin;
        result.items.push_back({key, title, rev.relative + "  " + Label(symbol), {}});
    }
    return result;
}

void MadEditFrame::OnProjectSymbols(wxCommandEvent &)
{
    MadGotoSource source(*this, true);
    MadQuickPanel panel(this, _("Goto Symbol in Project"), source);
    panel.Run();
}

void MadEditFrame::OnCancelIndex(wxCommandEvent &)
{
    m_SymbolIndex.Cancel();
    SetStatusText(m_SymbolIndex.Status());
}

void MadEditFrame::OnUpdateIndex(wxUpdateUIEvent &event)
{
    event.Enable(m_SymbolIndex.Pending() && !m_Workspace.Scanning());
}
