#include "MadSyntaxFamily.h"
#include "MadSettings.h"
#include "MadUtils.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/filename.h>
#include <wx/stattext.h>
#include <wx/sizer.h>

namespace
{
using Scope = MadSettingScope;
using Values = MadSettings::Values;
const wxString languageRoot = "/EditingLanguages/";

// Restrict inherited editing behavior (especially trim-on-save) to
// filenames which used the old language before the definition split.
wxString PreviousLanguage(MadEdit &edit)
{
    const auto title = edit.GetSyntaxTitle();
    const auto base = MadPreviousSyntax(title);
    if (base.empty() || edit.GetFileName().empty()) return base;
    wxFileName file(edit.GetFileName());
    const auto name = file.GetFullName().Lower(), ext = file.GetExt().Lower();
    if ((title == "Makefile" && name != "makefile" && ext != "mak") ||
        (title == "CMake" && name != "cmakelists.txt") ||
        (title == "JSONC" && name != "tsconfig.json" && name != "jsconfig.json") ||
        (title == "INI" && ext != "ini") ||
        (title == "JSX" && ext != "jsx") || (title == "TSX" && ext != "tsx") ||
        (title == "TypeScript" && ext != "ts" && ext != "tsx"))
        return {};
    return base;
}

Values ReadValues(wxConfigBase &config, const wxString &prefix)
{
    Values values;
    for (size_t i = 0; i < values.size(); ++i)
    {
        wxString text;
        long value;
        if (config.Read(prefix + MadSettings::Key(i), &text) && MadSettings::Parse(text, i, value))
            values[i] = value;
    }
    return values;
}

void WriteValues(wxConfigBase &config, const wxString &prefix, const Values &before, const Values &after)
{
    for (size_t i = 0; i < after.size(); ++i)
    {
        if (before[i] == after[i]) continue;
        const auto key = prefix + MadSettings::Key(i);
        if (after[i]) config.Write(key, *after[i]);
        else config.DeleteEntry(key);
    }
}
}

wxString MadSettings::SyntaxKey(wxString name)
{
    // A syntax title such as C/C++ must remain a single config group.
    name.Replace("%", "%25");
    name.Replace("/", "%2F");
    name.Replace("\\", "%5C");
    return name;
}

const MadSettings::Definition &MadSettings::Describe(size_t field)
{
    static constexpr Definition fields[] = {
        {"TabColumns", wxTRANSLATE("Tab width"), 8, 1, 80},
        {"IndentColumns", wxTRANSLATE("Indent width"), 8, 1, 80},
        {"InsertSpacesInsteadOfTab", wxTRANSLATE("Insert spaces for tabs"), 0, 0, 1},
        {"AutoIndent", wxTRANSLATE("Auto Indent"), 1, 0, 1},
        {"AutoCompletePair", wxTRANSLATE("Auto complete character pair"), 0, 0, 1},
        {"TrimTrailingSpacesOnSave", wxTRANSLATE("Trim trailing spaces on save"), 0, 0, 2}
    };
    static_assert(std::size(fields) == Count);
    return fields[field];
}

wxString MadSettings::SourceLabel(Scope scope)
{
    const wxString names[] = {_("Default"), _("User"), _("Language"), _("Project"), _("Document")};
    return names[size_t(scope)];
}

wxString MadSettings::ValueLabel(size_t field, long value)
{
    if (field < Spaces) return wxString::Format("%ld", value);
    if (!value) return _("Off");
    if (field == TrimOnSave) return value == 1 ? _("Modified lines only") : _("Whole document");
    return _("On");
}

bool MadSettings::Parse(const wxString &text, size_t field, long &value)
{
    if (field >= Count) return false;
    if (field < Spaces) return text.IsNumber() && text.ToLong(&value) && Describe(field).Valid(value);
    if (text.CmpNoCase("true") == 0) value = 1;
    else if (text.CmpNoCase("false") == 0) value = 0;
    else return text.size() == 1 && text.ToLong(&value) && Describe(field).Valid(value);
    return true;
}

MadSettings::Resolved MadSettings::Layers::Resolve() const
{
    Resolved result;
    for (size_t i = 0; i < result.size(); ++i)
    {
        result[i] = MadSetting<long>(Describe(i).fallback);
        result[i].Set(Scope::User, user[i]);
        result[i].Set(Scope::Language, language[i] ? language[i] : inheritedLanguage[i]);
        if (member) result[i].Set(Scope::Project, project[i]);
        result[i].Set(Scope::Document, document[i]);
    }
    return result;
}

MadSettings::Values MadSettings::ReadUser(wxConfigBase &config)
{
    return ReadValues(config, "/MadEdit/");
}

void MadSettings::Load(wxConfigBase &config)
{
    user = ReadUser(config);
    languages.clear();
    const auto saved = config.GetPath();
    if (config.HasGroup("/EditingLanguages"))
    {
        config.SetPath("/EditingLanguages");
        long cookie;
        wxString name;
        for (bool more = config.GetFirstGroup(name, cookie); more; more = config.GetNextGroup(name, cookie))
            languages[name] = ReadValues(config, languageRoot + name + "/");
        config.SetPath(saved);
    }
}

MadSettings::Layers MadSettings::Get(MadEditFrame &frame, MadEdit &editor) const
{
    Layers result;
    result.user = user;
    auto lang = languages.find(SyntaxKey(editor.GetSyntaxTitle()));
    if (lang != languages.end()) result.language = lang->second;
    const auto previous = PreviousLanguage(editor);
    if (!previous.empty())
    {
        auto base = languages.find(SyntaxKey(previous));
        if (base != languages.end()) result.inheritedLanguage = base->second;
    }
    const auto doc = documents.find(editor.Document().Id());
    if (doc != documents.end())
    {
        result.member = doc->second.member;
        result.document = doc->second.local;
        if (result.member) result.project = frame.Project().settings;
    }
    return result;
}

void MadSettings::Update(MadEditFrame &frame, MadEdit &editor, bool force)
{
    auto [entry, added] = documents.try_emplace(editor.Document().Id());
    auto &doc = entry->second;
    if (!force && !added && doc.syntax == editor.GetSyntaxTitle() && doc.path == editor.GetFileName()) return;
    doc.syntax = editor.GetSyntaxTitle();
    doc.path = editor.GetFileName();
    doc.member = !frame.Project().file.empty() && !frame.Workspace().Relative(doc.path).empty();
    auto values = Get(frame, editor).Resolve();
    // Only notebook editors are registered here. Temporary views never
    // participate. Applying an override must not change the user layer.
    editor.SetStorePropertiesToGlobalConfig(false);
    editor.SetTabColumns(values[TabColumns].Value());
    editor.SetIndentColumns(values[IndentColumns].Value());
    editor.SetInsertSpacesInsteadOfTab(values[Spaces].Value() != 0);
    editor.SetAutoIndent(values[AutoIndent].Value() != 0);
    editor.SetAutoCompletePair(values[CompletePair].Value() != 0);
    editor.SetTrimOnSave(MadEdit::TrimMode(values[TrimOnSave].Value()));
    editor.SetStorePropertiesToGlobalConfig(true);
    if (force && frame.Performance().Enabled(MadFeature::AutoFold)) frame.Folding().Refresh();
}

void MadSettings::WorkspaceChanged(MadEditFrame &frame)
{
    for (int i = 0; i < frame.OpenedFileCount(); ++i)
    {
        auto &edit = *frame.EditorAt(i);
        auto previous = documents.find(edit.Document().Id());
        if ((previous != documents.end() && previous->second.member) ||
            (!frame.Project().file.empty() && !frame.Workspace().Relative(edit.GetFileName()).empty()))
            Update(frame, edit, true);
    }
}

MadSettings::Draft MadSettings::Begin(MadEditFrame &frame, MadEdit *editor) const
{
    Draft draft;
    draft.layers.user = user;
    if (editor && !frame.Previewing())
    {
        draft.layers = Get(frame, *editor);
        draft.id = editor->Document().Id();
        draft.syntax = editor->GetSyntaxTitle();
        draft.project = frame.Project().file;
    }
    draft.original = draft.layers;
    return draft;
}

wxArrayString MadSettings::Draft::Warnings() const
{
    wxArrayString warnings;
    if (layers.member && original.project != layers.project)
        warnings.Add(_("Update the shared project file for everyone who uses it.") +
                     " (" + wxFileName(project).GetFullName() + ")");

    // Compare each layer, even if the active document masks the changed
    // default. Removing an Off override can also enable inherited cleanup.
    long before = 0, after = 0, expanded = 0;
    auto compare = [&](const Values &oldValues, const Values &newValues) {
        before = oldValues[TrimOnSave].value_or(before);
        after = newValues[TrimOnSave].value_or(after);
        if (after > before) expanded = std::max(expanded, after);
    };
    compare(original.user, layers.user);
    compare(original.inheritedLanguage, layers.inheritedLanguage);
    compare(original.language, layers.language);
    if (layers.member) compare(original.project, layers.project);
    compare(original.document, layers.document);
    if (expanded == 2)
        warnings.Add(_("Saving will trim trailing spaces and tabs throughout the document, including untouched lines. This can remove Markdown line breaks."));
    else if (expanded == 1)
        warnings.Add(_("Saving will trim trailing spaces and tabs on modified lines. This can remove Markdown line breaks."));
    return warnings;
}

bool MadSettings::Save(MadEditFrame &frame, const Draft &draft)
{
    if (draft.id)
    {
        auto *editor = frame.FindDocument(draft.id);
        return editor && editor->GetSyntaxTitle() == draft.syntax && frame.Project().file == draft.project &&
               Commit(frame, *editor, draft.layers);
    }
    // Personal preferences are available even with no open documents.
    const auto &values = draft.layers.user;
    if (values == user) return true;
    for (size_t i = 0; i < Count; ++i)
        if (values[i] && !Describe(i).Valid(*values[i])) return false;
    WriteValues(*frame.m_Config, "/MadEdit/", user, values);
    user = values;
    for (int i = 0; i < frame.OpenedFileCount(); ++i) Update(frame, *frame.EditorAt(i), true);
    return true;
}

bool MadSettings::Commit(MadEditFrame &frame, MadEdit &editor, const Layers &layers)
{
    const auto before = Get(frame, editor);
    if (layers.member != before.member || layers.inheritedLanguage != before.inheritedLanguage) return false;
    for (const auto *layer : {&layers.user, &layers.language, &layers.project, &layers.document})
        for (size_t i = 0; i < layer->size(); ++i)
        {
            auto value = (*layer)[i];
            if (value && !Describe(i).Valid(*value)) return false;
        }
    if (layers == before) return true;
    const bool projectChanged = before.project != layers.project;
    if (projectChanged && (!before.member || !frame.m_Project.SaveSettings(layers.project))) return false;
    const auto syntax = editor.GetSyntaxTitle();
    if (before.user != layers.user)
    {
        WriteValues(*frame.m_Config, "/MadEdit/", user, layers.user);
        user = layers.user;
    }
    if (before.language != layers.language)
    {
        const auto key = SyntaxKey(syntax);
        WriteValues(*frame.m_Config, languageRoot + key + "/", before.language, layers.language);
        if (layers.language == Values{}) languages.erase(key);
        else languages[key] = layers.language;
    }
    documents[editor.Document().Id()].local = layers.document;
    for (int i = 0; i < frame.OpenedFileCount(); ++i)
    {
        auto &other = *frame.EditorAt(i);
        if (&other == &editor || before.user != layers.user ||
            (before.language != layers.language && (other.GetSyntaxTitle() == syntax ||
                syntax == PreviousLanguage(other))) ||
            (projectChanged && !frame.Workspace().Relative(other.GetFileName()).empty()))
            Update(frame, other, true);
    }
    return true;
}

void MadSettings::Show(MadEditFrame &frame, MadEdit &editor)
{
    auto draft = Begin(frame, &editor);
    if (draft.Edit(frame) && !Save(frame, draft))
        wxMessageBox(_("Settings could not be saved. Refresh the project and try again."),
                     _("Editing Settings"), wxOK | wxICON_WARNING, &frame);
}

bool MadSettings::Draft::Edit(wxWindow &parent)
{
    auto draft = layers;
    wxDialog dialog(&parent, wxID_ANY, _("Editing Settings"));
    const auto gap = dialog.FromDIP(8);
    auto *layout = new wxBoxSizer(wxVERTICAL);
    auto *scope = new wxChoice(&dialog, wxID_ANY);
    scope->SetName("EditingScope");
    std::vector<Values *> scopes;
    auto add = [&](const wxString &title, Values &values) {
        scope->Append(title);
        scopes.push_back(&values);
    };
    add(SourceLabel(Scope::User), draft.user);
    add(SourceLabel(Scope::Language) + " (" + syntax + ")", draft.language);
    if (draft.member) add(SourceLabel(Scope::Project) + " (" + wxFileName(project).GetFullName() + ")", draft.project);
    add(_("Document (this tab only)"), draft.document);
    scope->SetSelection(int(scopes.size() - 1));
    layout->Add(new wxStaticText(&dialog, wxID_ANY, _("Edit settings for")), 0, wxALL, gap);
    layout->Add(scope, 0, wxEXPAND | wxLEFT | wxRIGHT, gap);
    auto *table = new wxFlexGridSizer(4, gap, 2 * gap);
    for (const auto &title : {_("Setting"), _("Override"), _("Effective"), _("Source")})
        table->Add(new wxStaticText(&dialog, wxID_ANY, title));
    std::array<wxChoice *, Count> boxes;
    std::array<wxStaticText *, Count> effective, source;
    auto update = [&] {
        const auto values = draft.Resolve();
        const auto &current = *scopes[scope->GetSelection()];
        for (size_t i = 0; i < Count; ++i)
        {
            boxes[i]->SetSelection(current[i] ? int(*current[i]) + (i >= Spaces) : 0);
            const long value = values[i].Value();
            effective[i]->SetLabel(boxes[i]->GetString(value + (i >= Spaces)));
            source[i]->SetLabel(SourceLabel(values[i].Source()));
        }
        table->Layout();
    };
    for (size_t i = 0; i < Count; ++i)
    {
        table->Add(new wxStaticText(&dialog, wxID_ANY, wxGetTranslation(Describe(i).label)), 0, wxALIGN_CENTER_VERTICAL);
        auto *box = boxes[i] = new wxChoice(&dialog, wxID_ANY);
        box->SetName(Key(i));
        box->Append(_("Inherit"));
        for (long n = Describe(i).minimum; n <= Describe(i).maximum; ++n)
            box->Append(ValueLabel(i, n));
        box->Bind(wxEVT_CHOICE, [&, i](wxCommandEvent &) {
            int selection = boxes[i]->GetSelection();
            auto &entry = (*scopes[scope->GetSelection()])[i];
            if (selection) entry = selection - (i >= Spaces);
            else if (entry && MadDialog::Confirm(&dialog,
                     _("Remove this override and inherit the setting?") + "\n\n" +
                     scope->GetStringSelection() + " / " + wxGetTranslation(Describe(i).label)))
                entry.reset();
            update();
        });
        table->Add(box, 0, wxEXPAND);
        table->Add(effective[i] = new wxStaticText(&dialog, wxID_ANY, _("Off")), 0, wxALIGN_CENTER_VERTICAL);
        if (i == TrimOnSave) effective[i]->SetMinSize(wxSize(box->GetBestSize().x, -1));
        table->Add(source[i] = new wxStaticText(&dialog, wxID_ANY, _("Document")), 0, wxALIGN_CENTER_VERTICAL);
        source[i]->SetName(wxString(Key(i)) + "Source");
    }
    layout->Add(table, 0, wxALL | wxEXPAND, gap);
    scope->Bind(wxEVT_CHOICE, [&](wxCommandEvent &) { update(); });
    auto *reset = new wxButton(&dialog, wxID_ANY, _("Reset this layer"));
    reset->SetName("ResetLayer");
    reset->Bind(wxEVT_BUTTON, [&](wxCommandEvent &) {
        auto &current = *scopes[scope->GetSelection()];
        if (current == Values{} || !MadDialog::Confirm(&dialog,
            _("Reset all editing overrides in this layer?") + "\n\n" + scope->GetStringSelection())) return;
        current = {};
        update();
    });
    layout->Add(reset, 0, wxLEFT | wxRIGHT, gap);
    const bool nested = wxDynamicCast(&parent, wxDialog) != nullptr;
    if (draft.member)
        layout->Add(new wxStaticText(&dialog, wxID_ANY, nested ?
                    _("Confirm Options to save project changes in the shared project file.") :
                    _("OK saves project changes in the shared project file.")),
                    0, wxALL, gap);
    layout->Add(dialog.CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0, wxALL | wxEXPAND, gap);
    dialog.SetSizerAndFit(layout);
    // Compare with the layers on entry, including any pending outer edits.
    MadDialog::GuardUnsaved(dialog, [&] { return !(draft == layers); }, wxID_OK, nested);
    update();
    while (dialog.ShowModal() == wxID_OK)
    {
        // The enclosing Options dialog reviews all pending changes together.
        if (!nested)
        {
            auto candidate = *this;
            candidate.layers = draft;
            if (!MadDialog::ConfirmChanges(&parent, candidate.Warnings())) continue;
        }
        layers = draft;
        return true;
    }
    return false;
}
