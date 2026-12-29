#include "MadGoto.h"
#include "MadEdit/MadEdit.h"
#include "MadEditFrame.h"
#include <wx/filename.h>
#include <set>

namespace
{
MadSymbols::Language SyntaxLanguage(MadEdit *editor)
{
    const auto title = editor->GetSyntaxTitle();
    if (title == "C/C++") return MadSymbols::Language::Cxx;
    if (title == "Python") return MadSymbols::Language::Python;
    if (title == "JavaScript" || title == "TypeScript" || title == "JSX" || title == "TSX")
        return MadSymbols::Language::JavaScript;
    return MadSymbols::Language::Unsupported;
}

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
           editor->GetEncodingName() == symbolEncoding && SyntaxLanguage(editor) == language &&
           editor->IsTextFile() && editor->GetEditMode() == emTextMode;
}

bool MadGotoSource::ReadSymbols()
{
    auto *editor = frame.FindDocument(origin.id);
    if (!editor || !editor->IsTextFile() || editor->GetEditMode() != emTextMode ||
        SyntaxLanguage(editor) == MadSymbols::Language::Unsupported)
    {
        status = _("Symbols require C/C++, Python, JavaScript or TypeScript syntax in text mode.");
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
        language = SyntaxLanguage(editor);
        symbols = MadSymbols::Parse(language, {reinterpret_cast<const char *>(snapshot.bytes.data()), snapshot.bytes.size()},
                                  snapshot.encoding.utf8_string());
    }
    if (symbols->status == MadSymbols::Binary) status = _("Binary content cannot be indexed.");
    else if (symbols->status == MadSymbols::Limit) status = _("Symbol scan limit reached.");
    else if (symbols->entries.empty()) status = _("No recognizable symbols.");
    else return true;
    return false;
}

MadQuickCandidates MadGotoSource::Symbols(const wxString &filter)
{
    MadQuickCandidates result{filter};
    if (!ReadSymbols()) return result;
    status = _("Source code lexical matches (ASCII identifiers).");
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
    if ((mode == Mode::Definition || mode == Mode::References) && !SymbolsCurrent()) return false;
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

void MadGotoSource::PrepareIndex()
{
    const auto &folder = frame.Workspace();
    if (!frame.Performance().Enabled(MadFeature::BackgroundIndex) &&
        !folder.Root().empty() && !folder.Scanning() && manualIndex != folder.Version())
    {
        manualIndex = folder.Version();
        frame.RefreshSymbols();
    }
    indexing = true;
    scanning = folder.Scanning() || frame.SymbolIndex().Pending();
    indexVersion = frame.SymbolIndex().Version();
}

MadQuickCandidates MadGotoSource::Project(const wxString &file, const wxString &filter)
{
    PrepareIndex();
    auto &index = frame.SymbolIndex();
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

void MadGotoSource::AddSymbol(MadQuickCandidates &result, const MadSymbolHit &hit, bool candidate)
{
    const auto &rev = *hit.file;
    const auto &symbol = *hit.symbol;
    const auto key = wxString::Format("project:%llu:%llu:%u:%u:",
        (unsigned long long)rev.id, (unsigned long long)rev.version, rev.disk.checksum, symbol.begin) + rev.path;
    auto title = wxString::FromUTF8(symbol.Qualified());
    auto detail = wxString::Format("%u  ", symbol.line) + rev.relative;
    if (mode == Mode::References)
    {
        const auto &raw = symbol.context;
        auto context = rev.encoding.empty() || rev.encoding == "UTF-8"
                     ? wxString::FromUTF8(raw) : wxString(raw.data(), wxCSConv(rev.encoding), raw.size());
        context.Trim().Trim(false);
        if (!context.empty()) title = context;
        if (candidate) detail = _("Candidate") + "  " + detail;
        if (!MadQuickMatches(title, result.filter)) return;
    }
    revisions[key] = hit.file;
    auto &target = targets[key];
    target.id = rev.id;
    target.path = rev.path;
    target.caret.pos = symbol.begin;
    result.items.push_back({key, title, detail, {}});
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

// Resolve each reference against the available scopes once, without
// comparing every pair of occurrences in a large overload set.
std::optional<std::string> Resolve(const MadSymbol &use, const std::set<std::string> &scopes)
{
    if (use.binding == MadScope::Unknown) return {};
    if (use.binding == MadScope::Global || use.role != Role::Reference) return use.scope;
    const bool qualified = use.binding == MadScope::Explicit;
    auto outer = qualified ? use.enclosing : use.scope;
    while (!outer.empty())
    {
        const auto key = qualified ? outer + "::" + use.scope : outer;
        if (scopes.count(key)) return key;
        const auto parent = outer.rfind("::");
        if (parent == std::string::npos) break;
        outer.resize(parent);
    }
    if (qualified) return use.scope;
    if (scopes.count("")) return std::string();
    return {};
}
}

std::vector<MadSymbolHit> MadGotoSource::Named(const std::string &name, bool references)
{
    auto hits = frame.SymbolIndex().Lookup(frame, temporary, name, references);
    hits.erase(std::remove_if(hits.begin(), hits.end(), [&](const auto &hit) {
        return MadSymbolIndex::LanguageFor(hit.file->path) != language;
    }), hits.end());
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
            if (symbol.name == name && (symbol.role == Role::Reference) == references)
                hits.push_back({local, &symbol});
    }
    return hits;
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
        status = _("Place the caret on an identifier.");
        return result;
    }

    PrepareIndex();
    auto &index = frame.SymbolIndex();
    auto hits = Named(at->name, false);
    status = index.Status();
    if (mode == Mode::References)
    {
        std::set<std::string> scopes;
        std::map<std::string, size_t> counts;
        for (const auto &hit : hits)
        {
            const auto &symbol = *hit.symbol;
            if ((at->kind == Kind::Type && symbol.kind != Kind::Type) ||
                (at->kind != Kind::Type && at->kind != Kind::Identifier && symbol.kind == Kind::Type)) continue;
            scopes.insert(symbol.scope);
            if (symbol.role == Role::Definition) ++counts[symbol.scope];
        }
        auto selected = Resolve(*at, scopes);
        const bool uncertain = !selected || counts[*selected] != 1;
        for (const auto &hit : Named(at->name, true))
        {
            const auto &use = *hit.symbol;
            if (at->kind == Kind::Type && use.kind != Kind::Identifier) continue;
            auto bound = Resolve(use, scopes);
            if (selected && bound && selected != bound) continue;
            AddSymbol(result, hit, uncertain || !bound);
            if (result.items.size() == 2000)
            {
                status = _("Showing first 2000 matches. Narrow the search.");
                break;
            }
        }
        if (result.items.empty() && !scanning) status = _("No references found. ") + status;
        return result;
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
    if (result.items.empty() && !scanning)
    {
        frame.SetStatusText(status);
        return;
    }
    if (reliable && Current(result.items.front().id))
    {
        Confirm(result.items.front().id);
        return;
    }
    MadQuickPanel panel(&frame, mode == Mode::References ? _("Goto References") : _("Goto Definition"), *this);
    panel.Run();
}

void MadEditFrame::OnLookupSymbol(wxCommandEvent &event)
{
    extern MadEdit *g_ActiveMadEdit;
    const bool references = event.GetId() == menuGotoReferences;
    if (references && g_ActiveMadEdit && SyntaxLanguage(g_ActiveMadEdit) == MadSymbols::Language::Unsupported &&
        g_ActiveMadEdit->GetEditMode() == emTextMode && g_ActiveMadEdit->IsTextFile())
    {
        wxMessageDialog prompt(this, _("Reference lookup is unavailable for this syntax. Open text search?"),
                               _("Goto References"), wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION);
        prompt.SetYesNoLabels(_("Find Text"), _("Cancel"));
        if (prompt.ShowModal() == wxID_YES) ExecuteCommand("menuFind");
        return;
    }
    MadGotoSource source(*this, references ? MadGotoSource::Mode::References : MadGotoSource::Mode::Definition);
    source.RunSymbolLookup();
}
