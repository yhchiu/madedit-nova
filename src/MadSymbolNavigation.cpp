#include "MadGoto.h"
#include "MadEdit/MadEdit.h"
#include "MadEditFrame.h"
#include <wx/filename.h>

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
    return editor && symbols && editor->GetFileName() == origin.path &&
           editor->Document().Version() == symbolVersion &&
           editor->GetEncodingName() == symbolEncoding && editor->GetSyntaxTitle() == "C/C++" &&
           editor->IsTextFile() && editor->GetEditMode() == emTextMode;
}

bool MadGotoSource::ReadSymbols()
{
    auto *editor = frame.FindDocument(origin.id);
    if (!editor || !editor->IsTextFile() || editor->GetEditMode() != emTextMode ||
        editor->GetSyntaxTitle() != "C/C++")
    {
        status = _("Symbols require C/C++ syntax in text mode.");
        return false;
    }
    if (!SymbolsCurrent())
    {
        MadDocumentSnapshot snapshot;
        const auto limit = MadSymbolIndex::Limit(frame);
        if (limit <= 0 || editor->ReadSnapshot(limit, snapshot) != MadReadResult::Success)
        {
            status = _("Document exceeds the symbol scan limit.");
            return false;
        }
        symbolVersion = snapshot.version;
        symbolEncoding = snapshot.encoding;
        symbols = MadSymbols::Cpp({reinterpret_cast<const char *>(snapshot.bytes.data()), snapshot.bytes.size()},
                                  snapshot.encoding.utf8_string());
    }
    if (symbols->status == MadSymbols::Binary) status = _("Binary content cannot be indexed.");
    else if (symbols->status == MadSymbols::Limit) status = _("Symbol scan limit reached.");
    else if (symbols->entries.empty()) status = _("No recognizable C/C++ symbols.");
    else return true;
    return false;
}

MadQuickCandidates MadGotoSource::Symbols(const wxString &filter)
{
    MadQuickCandidates result{filter};
    if (!ReadSymbols()) return result;
    status = _("C/C++ lexical matches (ASCII identifiers).");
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
    if (mode == Mode::Definition && !SymbolsCurrent()) return false;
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
        AddSymbol(result, hit);
    }
    return result;
}

void MadEditFrame::OnProjectSymbols(wxCommandEvent &)
{
    MadGotoSource source(*this, MadGotoSource::Mode::Project);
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

void MadGotoSource::AddSymbol(MadQuickCandidates &result, const MadSymbolHit &hit)
{
    const auto &rev = *hit.file;
    const auto &symbol = *hit.symbol;
    const auto key = wxString::Format("project:%llu:%llu:%u:%u:",
        (unsigned long long)rev.id, (unsigned long long)rev.version, rev.disk.checksum, symbol.begin) + rev.path;
    revisions[key] = hit.file;
    auto &target = targets[key];
    target.id = rev.id;
    target.path = rev.path;
    target.caret.pos = symbol.begin;
    result.items.push_back({key, wxString::FromUTF8(symbol.Qualified()),
                            wxString::Format("%u  ", symbol.line) + rev.relative, {}});
}

namespace
{
using Role = MadSymbolRole;
using Kind = MadSymbolKind;

// Prefer the nearest enclosing scope for unqualified names. Unknown
// receivers and unresolved qualifications must remain choices.
int ScopeRank(const MadSymbol &use, const MadSymbol &decl)
{
    if (use.kind == Kind::Type && decl.kind != Kind::Type) return -1;
    if ((use.kind == Kind::Method || use.kind == Kind::Function) && decl.kind == Kind::Type)
        return -1;
    if (use.binding == MadScope::Unknown)
        return decl.scope.empty() ? -1 : 0;
    if (use.binding == MadScope::Explicit && !use.enclosing.empty())
    {
        auto outer = use.enclosing;
        for (;;)
        {
            if (outer + "::" + use.scope == decl.scope) return 1000 + int(outer.size());
            const auto parent = outer.rfind("::");
            if (parent == std::string::npos) break;
            outer.resize(parent);
        }
    }
    if (use.scope == decl.scope) return 1000;
    if (use.binding == MadScope::Global) return -1;
    if (use.binding == MadScope::Explicit)
    {
        const auto tail = "::" + use.scope;
        return !use.scope.empty() && decl.scope.size() > tail.size() &&
               decl.scope.compare(decl.scope.size()-tail.size(), tail.size(), tail) == 0 ? 0 : -1;
    }
    if (decl.scope.empty()) return 1;
    if (use.scope.find(decl.scope + "::") == 0) return int(decl.scope.size()) + 1;
    return 0;
}
}

MadQuickCandidates MadGotoSource::LookupSymbol(const wxString &filter)
{
    reliable = false;
    MadQuickCandidates result{filter};
    if (symbols && !SymbolsCurrent())
    {
        status = _("Source changed. Run the command again.");
        return result;
    }
    if (!ReadSymbols()) return result;
    auto at = std::find_if(symbols->entries.begin(), symbols->entries.end(), [&](const MadSymbol &symbol) {
        return origin.caret.pos >= symbol.begin && origin.caret.pos <= symbol.end;
    });
    if (at == symbols->entries.end())
    {
        status = _("Place the caret on a C/C++ identifier.");
        return result;
    }

    auto &index = frame.SymbolIndex();
    indexing = true;
    scanning = index.Pending();
    indexVersion = index.Version();
    auto hits = index.Lookup(frame, temporary, at->name);
    status = index.Status();
    // Include a standalone tab or untitled document outside the workspace.
    if (std::none_of(hits.begin(), hits.end(), [&](const auto &hit) { return hit.file->id == origin.id; }))
    {
        auto local = std::make_shared<MadSymbolFile>();
        local->id = origin.id;
        local->path = origin.path;
        local->relative = origin.path.empty() ? _("Current document") : wxFileName(origin.path).GetFullName();
        local->version = symbolVersion;
        local->encoding = symbolEncoding;
        for (const auto &symbol : symbols->entries)
            if (symbol.name == at->name && symbol.role != Role::Reference)
                hits.push_back({local, &symbol});
    }
    int best = -1;
    for (const auto &hit : hits) best = std::max(best, ScopeRank(*at, *hit.symbol));
    bool declared = false;
    for (const auto &hit : hits)
    {
        if (best < 0 || ScopeRank(*at, *hit.symbol) != best) continue;
        if (hit.symbol->role == Role::Declaration) { declared = true; continue; }
        if (!MadQuickMatches(wxString::FromUTF8(hit.symbol->Qualified()), filter)) continue;
        if (result.items.size() == 2000)
        {
            status = _("Showing first 2000 matches. Narrow the search.");
            break;
        }
        AddSymbol(result, hit);
    }
    if (result.items.empty() && !scanning)
    {
        const auto message = declared ? _("Only declarations found.") : _("No definition found.");
        status = status.empty() ? message : message + " " + status;
    }
    reliable = best > 0 && !scanning && result.items.size() == 1;
    return result;
}

void MadGotoSource::RunSymbolLookup()
{
    auto result = Query({});
    if (result.items.empty())
    {
        frame.SetStatusText(status);
        return;
    }
    if (reliable && Current(result.items.front().id))
    {
        Confirm(result.items.front().id);
        return;
    }
    MadQuickPanel panel(&frame, _("Goto Definition"), *this);
    panel.Run();
}

void MadEditFrame::OnGotoDefinition(wxCommandEvent &)
{
    MadGotoSource source(*this, MadGotoSource::Mode::Definition);
    source.RunSymbolLookup();
}
