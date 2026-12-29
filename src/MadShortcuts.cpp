#include "MadSyntaxFamily.h"
#include "MadShortcuts.h"
#include "MadUtils.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/tokenzr.h>
#include <algorithm>

namespace
{
constexpr unsigned Text = 1, Column = 2, Hex = 4, Mode = Text | Column | Hex;
constexpr unsigned Selection = 8, Split = 16, Project = 32;
constexpr int TimeoutMs = 1500;
const char *const ConfigKey = "/ContextShortcuts/Bindings";

wxString Trim(wxString value) { return value.Trim().Trim(false); }

// Restrict both strokes to explicit Ctrl combinations. Ordinary typing,
// composition, AltGr, navigation keys and function keys stay with the editor.
MadEditShortCut ParseStroke(wxString stroke)
{
    stroke.MakeUpper();
    stroke.Replace("+", "-");
    wxString key;
    int flags = wxACCEL_CTRL;
    if (stroke.StartsWith("CTRL-SHIFT-", &key)) flags |= wxACCEL_SHIFT;
    else if (!stroke.StartsWith("CTRL-", &key)) return 0;
    if (key.size() != 1 || stroke == "CTRL-SHIFT-U") return 0;
    const int code = key[0];
    if (!(code >= 'A' && code <= 'Z') && !(code >= '0' && code <= '9')) return 0;
    return ShortCut(flags, code);
}
}

bool MadShortcuts::Context::Parse(const wxString &text)
{
    if (text == "any") return true;
    if (text.empty()) return false;
    wxStringTokenizer conditions(text, ",", wxTOKEN_RET_EMPTY_ALL);
    while (conditions.HasMoreTokens())
    {
        const auto name = Trim(conditions.GetNextToken());
        if (name == "selection") flags |= Selection;
        else if (name == "split") flags |= Split;
        else if (name == "project") flags |= Project;
        else if (name.StartsWith("syntax=") && syntax.empty() && name.size() > 7) syntax = name.Mid(7);
        else if (flags & Mode) return false;
        else if (name == "text") flags |= Text;
        else if (name == "column") flags |= Column;
        else if (name == "hex") flags |= Hex;
        else return false;
    }
    return true;
}

bool MadShortcuts::Context::Overlaps(const Context &other) const
{
    if ((flags & Mode) && (other.flags & Mode) && !(flags & other.flags & Mode)) return false;
    return syntax.empty() || other.syntax.empty() || syntax == other.syntax;
}

bool MadShortcuts::Context::Matches(const Context &active) const
{
    return (flags & active.flags) == flags && (syntax.empty() || syntax == active.syntax);
}

MadShortcuts::Context MadShortcuts::Current(MadEdit &editor) const
{
    const auto mode = editor.GetEditMode();
    Context active{mode == emHexMode ? Hex : mode == emColumnMode ? Column : Text, editor.GetSyntaxTitle()};
    if (editor.IsSelected()) active.flags |= Selection;
    if (editor.IsSplit()) active.flags |= Split;
    if (frame.Settings().IsMember(editor.Document().Id())) active.flags |= Project;
    return active;
}

wxString MadShortcuts::Compile(const wxString &text, Table &result) const
{
    if (text.size() > 65536) return _("Shortcut definitions exceed 65536 characters.");
    wxStringTokenizer lines(text, "\n", wxTOKEN_RET_EMPTY_ALL);
    int line = 0, count = 0;
    wxString error;
    while (lines.HasMoreTokens())
    {
        ++line;
        const auto row = Trim(lines.GetNextToken());
        if (row.empty()) continue;
        if (++count > 256) return _("At most 256 shortcut rules are allowed.");
        const auto fields = wxSplit(row, '|', 0);
        Rule rule;
        rule.line = line;
        auto parse = [&]() -> wxString {
            if (fields.size() != 3 || !rule.when.Parse(Trim(fields[0])))
                return _("Expected conditions | keys | command ID.");
            rule.command = Trim(fields[2]);
            if (!MadEditFrame::FindCommandById(rule.command) &&
                !(rule.command.StartsWith("external:") && rule.command.size() > 9 &&
                  rule.command.size() <= 73)) return _("Unknown command ID.");
            const auto keys = Trim(fields[1]);
            const auto first = ParseStroke(keys.BeforeFirst(' '));
            if (keys.Contains(" ")) rule.second = ParseStroke(Trim(keys.AfterFirst(' ')));
            if (!first || (keys.Contains(" ") && !rule.second))
                return _("Use one or two Ctrl or Ctrl-Shift combinations with letters or digits. Ctrl-Shift-U is reserved.");
            if (MadEdit::ms_KeyBindings.Assigned(first))
                return _("The first key already has a shortcut.");
            auto &bucket = result[first];
            for (const auto &other : bucket)
                if ((!rule.second || !other.second || rule.second == other.second) && rule.when.Overlaps(other.when))
                    return wxString::Format(_("Conflicts with line %d."), other.line);
            rule.label = keys + " [" + Trim(fields[0]) + "]";
            bucket.push_back(std::move(rule));
            return {};
        };
        const auto problem = parse();
        if (error.empty() && !problem.empty())
            error = wxString::Format(_("Line %d"), line) + "  " + problem;
    }
    return error;
}

void MadShortcuts::Reload()
{
    Cancel();
    table.clear();
    source.clear();
    frame.m_Config->Read(ConfigKey, &source);
    // An existing shortcut may have been reassigned in Options. Keep the
    // original text for repair and continue to use independent valid rules.
    warning = Compile(source, table);
    if (!warning.empty()) frame.SetStatusText(_("Context Shortcuts") + "  " + warning);
}

wxString MadShortcuts::Save(const wxString &text)
{
    Table draft;
    const auto problem = Compile(text, draft);
    if (!problem.empty()) return problem;
    auto &config = *frame.m_Config;
    if (text.empty() ? (config.HasEntry(ConfigKey) && !config.DeleteEntry(ConfigKey))
                     : !config.Write(ConfigKey, text))
        return _("Could not save context shortcuts.");
    Cancel();
    source = text;
    table = std::move(draft);
    warning.clear();
    return {};
}

void MadShortcuts::AppendKeys(const wxString &id, wxArrayString &keys) const
{
    for (const auto &bucket : table)
        for (const auto &rule : bucket.second)
            if (rule.command == id) keys.Add(rule.label);
}

std::optional<wxString> MadShortcuts::Lookup(MadEdit &editor, MadEditShortCut first, MadEditShortCut second) const
{
    const auto found = table.find(first);
    if (found == table.end()) return {};
    auto active = Current(editor);
    auto match = [&]() -> std::optional<wxString> {
        for (const auto &rule : found->second)
        {
            if (second && second != rule.second) continue;
            if (!rule.when.Matches(active)) continue;
            if (rule.command.StartsWith("external:") && !frame.External().Available(rule.command)) continue;
            if (!second && rule.second) return wxString();
            return rule.command;
        }
        return {};
    };
    auto result = match();
    if (result) return result;
    active.syntax = MadPreviousSyntax(active.syntax);
    if (active.syntax.empty()) return {};
    return match();
}

void MadShortcuts::Cancel()
{
    if (!Pending()) return;
    Stop();
    prefix = 0;
    if (frame.GetStatusBar() && frame.GetStatusBar()->GetStatusText() == hint)
        frame.SetStatusText(previous);
}

bool MadShortcuts::Handle(MadEdit &editor, const wxKeyEvent &event)
{
    if (table.empty()) return false;
    const int key = event.GetKeyCode();
    if (key == WXK_CONTROL || key == WXK_SHIFT) return false;
    if (Pending() && Clock::now() >= deadline) Cancel();
    if (Pending() && key == WXK_ESCAPE)
    {
        Cancel();
        return true;
    }
    if (!event.ControlDown() || event.AltDown() || event.MetaDown() ||
        (!(key >= 'A' && key <= 'Z') && !(key >= '0' && key <= '9')))
    {
        Cancel();
        return false;
    }
    const auto stroke = ShortCut(wxACCEL_CTRL | (event.ShiftDown() ? wxACCEL_SHIFT : 0), key);
    const auto first = prefix;
    if (first)
    {
        Cancel();
        const auto active = Current(editor);
        if (document != editor.Document().Id() || initial.flags != active.flags || initial.syntax != active.syntax)
            return false;
    }
    const auto match = first ? Lookup(editor, first, stroke) : Lookup(editor, stroke, 0);
    if (!match) return false;
    if (!match->empty())
    {
        // The selected command can replace the bindings or close the editor.
        frame.ExecuteCommand(*match);
        return true;
    }
    if (!StartOnce(TimeoutMs)) return false;
    prefix = stroke;
    document = editor.Document().Id();
    initial = Current(editor);
    deadline = Clock::now() + std::chrono::milliseconds(TimeoutMs);
    hint = ShortCutToString(prefix) + "  " + _("Waiting for the second key. Esc cancels.");
    previous = frame.GetStatusBar()->GetStatusText();
    frame.SetStatusText(hint);
    return true;
}

void MadShortcuts::Show()
{
    Cancel();
    wxDialog dialog(&frame, wxID_ANY, _("Context Shortcuts"), wxDefaultPosition, wxDefaultSize,
                    wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
    auto *layout = new wxBoxSizer(wxVERTICAL);
    const int gap = dialog.FromDIP(8);
    auto label = [&](const wxString &message) {
        layout->Add(new wxStaticText(&dialog, wxID_ANY, message), 0, wxALL, gap);
    };
    label(_("One rule per line. Combine conditions with commas.") +
          "\nany  /  text, column, hex, selection, split, project, syntax=Python\n"
          "text | Ctrl-K Ctrl-D | menuDuplicateLines");
    if (!warning.empty()) label(warning);
    auto *rules = new wxTextCtrl(&dialog, wxID_ANY, source, wxDefaultPosition,
                                 dialog.FromDIP(wxSize(570, 210)), wxTE_MULTILINE | wxHSCROLL);
    rules->SetName("ShortcutRules");
    layout->Add(rules, 1, wxLEFT | wxRIGHT | wxEXPAND, gap);
    auto *row = new wxBoxSizer(wxHORIZONTAL);
    auto *commands = new wxChoice(&dialog, wxID_ANY);
    auto items = frame.ListCommands();
    std::sort(items.begin(), items.end(), [](const auto &a, const auto &b) { return a.title < b.title; });
    for (const auto &item : items) commands->Append(item.title + "  (" + item.id + ")");
    commands->SetSelection(0);
    commands->SetMinSize(dialog.FromDIP(wxSize(260, -1)));
    row->Add(commands, 1, wxRIGHT | wxALIGN_CENTER_VERTICAL, gap);
    auto *insert = new wxButton(&dialog, wxID_ANY, _("Insert command ID"));
    insert->Bind(wxEVT_BUTTON, [&](wxCommandEvent &) {
        rules->WriteText(items[commands->GetSelection()].id);
        rules->SetFocus();
    });
    row->Add(insert);
    layout->Add(row, 0, wxALL | wxEXPAND, gap);
    layout->Add(dialog.CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0, wxALL | wxEXPAND, gap);
    dialog.SetSizerAndFit(layout);
    const auto initial = rules->GetValue();
    MadDialog::GuardUnsaved(dialog, [rules, initial] { return rules->GetValue() != initial; });
    while (dialog.ShowModal() == wxID_OK)
    {
        const auto text = rules->GetValue();
        if (text == initial) return;
        if (!source.empty() && !MadDialog::Confirm(&frame, Trim(text).empty() ?
            _("Remove all saved context shortcuts?") :
            _("Replace the saved context shortcut rules with these edits?"))) continue;
        const auto error = Save(text);
        if (error.empty()) return;
        wxMessageBox(error, dialog.GetTitle(), wxOK | wxICON_WARNING, &frame);
    }
}
