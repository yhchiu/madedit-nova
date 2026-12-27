#include "MadExternalCommands.h"
#include "MadUtils.h"
#include "MadEditFrame.h"
#include "MadPaths.h"
#include "MadEdit/MadEdit.h"
#include "MadDisplay.h"
#include "MadProcess.h"
#include <wx/base64.h>
#include <wx/choicdlg.h>
#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <chrono>
#include <climits>

extern MadEdit *g_ActiveMadEdit;

namespace
{
constexpr size_t MaxBytes = 256 * 1024;
constexpr size_t MaxSettings = 65536;
const char *const ConfigKey = "/ExternalCommands/Definitions";

wxString Trim(wxString text) { return text.Trim().Trim(false); }

bool SelectedText(MadEditFrame &frame)
{
    auto *edit = g_ActiveMadEdit;
    return edit && !frame.Previewing() && edit->GetEditMode() == emTextMode &&
           edit->IsSelected() && !edit->MultipleSelections() &&
           edit->GetSelectionSize() > 0 && edit->GetSelectionSize() <= wxFileOffset(MaxBytes) &&
           frame.Performance().AllowsText(edit->GetFileSize(), edit->IsTextFile(), false, LONG_MAX);
}

// A completed job owns only detached bytes and a description of the
// selection. An editor pointer could be invalid by the time it returns.
struct Selection
{
    MadDocumentId id;
    uint64_t version;
    wxFileOffset begin, end, caret;
    wxString encoding;

    explicit Selection(MadEdit &edit)
        : id(edit.Document().Id()), version(edit.Document().Version()),
          begin(edit.GetSelectionBeginPos()), end(edit.GetSelectionEndPos()), caret(edit.GetCaretPosition()),
          encoding(edit.GetEncodingName()) {}

    bool Current(MadEditFrame &frame) const
    {
        auto *edit = g_ActiveMadEdit;
        return SelectedText(frame) && edit->Document().Id() == id && edit->Document().Version() == version &&
               edit->GetSelectionBeginPos() == begin && edit->GetSelectionEndPos() == end &&
               edit->GetCaretPosition() == caret && edit->GetEncodingName() == encoding;
    }
};

struct Result
{
    std::string bytes;
    int code = MadProcess::Failed;
    bool timeout = false, overflow = false;
};
}

wxString MadExternalCommands::Parse(const wxString &text, Commands &result)
{
    if (text.size() > MaxSettings || text.find(wxChar(0)) != wxString::npos)
        return _("Invalid or oversized command definitions.");
    wxString name;
    std::map<wxString, wxString> fields;
    auto finish = [&] {
        if (name.empty()) return true;
        auto &command = result["external:" + name];
        if (!fields.count("Executable") || !fields.count("Output")) return false;
        command.args.push_back(fields["Executable"].utf8_string());
        if (fields.count("Arguments"))
        {
            std::vector<wxString> words;
            if (!MadCommandArguments(fields["Arguments"], words) || words.size() >= 512) return false;
            for (const auto &word : words) command.args.push_back(word.utf8_string());
        }
        if (fields.count("Timeout") && (!fields["Timeout"].IsNumber() ||
            !fields["Timeout"].ToLong(&command.timeout) || command.timeout < 1 || command.timeout > 60000))
            return false;
        const auto &out = fields["Output"];
        if (out == "NewDocument") command.destination = Destination::Document;
        else if (out == "OutputPanel") command.destination = Destination::Panel;
        else if (out != "ReplaceSelection") return false;
        return true;
    };
    int lineNumber = 0;
    for (auto line : wxSplit(text, '\n', 0))
    {
        ++lineNumber;
        line = Trim(line);
        if (line.empty() || line.StartsWith("#")) continue;
        if (line.StartsWith("[Command:") && line.EndsWith("]"))
        {
            if (!finish()) return _("Invalid command or missing Executable or Output.") + "  " + name;
            name = Trim(line.Mid(9, line.size() - 10));
            if (name.empty() || name.size() > 64 || name.find_first_of("[]|\r\t") != wxString::npos ||
                result.count("external:" + name) || result.size() >= 64)
                return wxString::Format(_("Invalid or duplicate command name on line %d."), lineNumber);
            fields.clear();
            continue;
        }
        auto key = Trim(line.BeforeFirst('='));
        auto value = Trim(line.AfterFirst('='));
        if (name.empty() || value.empty() || value.Contains("\r") || value.utf8_string().size() > 8192 ||
            !(key == "Executable" || key == "Arguments" || key == "Output" || key == "Timeout" ||
              (key == "Input" && value == "Selection") || (key == "Encoding" && value == "UTF-8")) ||
            !fields.emplace(key, value).second)
            return wxString::Format(_("Invalid command setting on line %d."), lineNumber);
    }
    if (!finish()) return _("Invalid command or missing Executable or Output.") + "  " + name;
    return {};
}

bool MadExternalCommands::Enabled() const
{
    return frame.Performance().Enabled(MadFeature::ExternalCommands);
}

void MadExternalCommands::Load()
{
    if (loaded || !Enabled()) return;
    loaded = true;
    wxString encoded;
    if (!frame.m_Config->Read(ConfigKey, &encoded) || encoded.empty()) return;
    if (encoded.size() <= wxBase64EncodedSize(4 * MaxSettings))
    {
        const auto data = wxBase64Decode(encoded);
        if (data.GetDataLen())
        {
            source = wxString::FromUTF8(static_cast<const char *>(data.GetData()), data.GetDataLen());
            if (!source.empty() && Parse(source, commands).empty()) return;
        }
    }
    commands.clear();
    frame.SetStatusText(_("Invalid or oversized command definitions."));
}

wxString MadExternalCommands::Save(const wxString &text)
{
    if (!Enabled() || Running()) return _("Cannot change external commands now.");
    Commands draft;
    const auto error = Parse(text, draft);
    if (!error.empty()) return error;
    // The portable config disables escaping. Store the multiline definition
    // in a single value so that section headings cannot create config keys.
    const auto bytes = text.utf8_string();
    if (!frame.m_Config->Write(ConfigKey, wxBase64Encode(bytes.data(), bytes.size())))
        return _("Could not save external commands.");
    commands = std::move(draft);
    source = text;
    loaded = true;
    return {};
}

void MadExternalCommands::Configure()
{
    if (!Enabled() || Running()) return;
    Load();
    wxDialog dialog(&frame, wxID_ANY, _("Configure External Commands"), wxDefaultPosition, wxDefaultSize,
                    wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
    const int gap = dialog.FromDIP(10);
    auto *layout = new wxBoxSizer(wxVERTICAL);
    layout->Add(new wxStaticText(&dialog, wxID_ANY,
        _("Only configure trusted tools. Each receives the selection as UTF-8 on standard input.") +
        "\n[Command:Format JSON]\nExecutable=python\nArguments=-m json.tool\n"
        "Output=NewDocument\nTimeout=5000\n\nOutput = ReplaceSelection / NewDocument / OutputPanel"),
        0, wxALL, gap);
    auto *input = new wxTextCtrl(&dialog, wxID_ANY, source, wxDefaultPosition, dialog.FromDIP(wxSize(530, 210)),
                                 wxTE_MULTILINE | wxHSCROLL);
    input->SetName("ExternalDefinitions");
    input->SetMaxLength(MaxSettings);
    layout->Add(input, 1, wxLEFT | wxRIGHT | wxEXPAND, gap);
    layout->Add(dialog.CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0, wxALL | wxEXPAND, gap);
    dialog.SetSizerAndFit(layout);
    const auto initial = input->GetValue();
    MadDialog::GuardUnsaved(dialog, [input, initial] { return input->GetValue() != initial; });
    while (dialog.ShowModal() == wxID_OK)
    {
        const auto text = input->GetValue();
        if (text == initial) return;
        // A malformed definition can still exist even if Load found no usable text.
        wxString stored;
        if ((!source.empty() || (frame.m_Config->Read(ConfigKey, &stored) && !stored.empty())) &&
            !MadDialog::Confirm(&frame, Trim(text).empty() ?
                _("Remove all saved external commands?") :
                _("Replace the saved external command definitions with these edits?"))) continue;
        const auto problem = Save(text);
        if (problem.empty()) break;
        wxMessageBox(problem, dialog.GetTitle(), wxOK | wxICON_WARNING, &dialog);
    }
}

bool MadExternalCommands::Available(const wxString &id)
{
    if (!Enabled() || Running() || !SelectedText(frame)) return false;
    Load();
    auto found = commands.find(id);
    return found != commands.end() &&
           (found->second.destination != Destination::Replace || !g_ActiveMadEdit->IsReadOnly());
}

void MadExternalCommands::Append(std::vector<MadCommandInfo> &items)
{
    if (!Enabled()) return;
    Load();
    for (const auto &entry : commands)
    {
        const auto name = entry.first.Mid(9);
        items.push_back({entry.first, "External / " + name, _("External") + " / " + name, {},
                         Available(entry.first)});
    }
}

void MadExternalCommands::BindCommands()
{
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        bool enabled = Enabled() && !Running() && !frame.Previewing();
        switch (event.GetId())
        {
        case menuRunExternal: enabled = enabled && SelectedText(frame); break;
        case menuCancelExternal: enabled = Running(); break;
        case menuExternalOutput: enabled = output != nullptr; break;
        }
        event.Enable(enabled);
    }, menuConfigureExternal, menuExternalOutput);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        switch (event.GetId())
        {
        case menuConfigureExternal: Configure(); break;
        case menuRunExternal: Choose(); break;
        case menuCancelExternal:
            request.Cancel();
            frame.SetStatusText(_("External command cancelled."));
            break;
        case menuExternalOutput: ShowOutput(); break;
        }
    }, menuConfigureExternal, menuExternalOutput);
}

void MadExternalCommands::Choose()
{
    Load();
    wxArrayString names;
    for (const auto &entry : commands)
        if (Available(entry.first)) names.Add(entry.first.Mid(9));
    if (names.empty())
    {
        frame.SetStatusText(_("No applicable command. Check the definitions and read-only status."));
        return;
    }
    wxSingleChoiceDialog choose(&frame, _("Choose a command for the selection"), _("External Commands"), names);
    if (choose.ShowModal() == wxID_OK) Run("external:" + choose.GetStringSelection());
}

bool MadExternalCommands::Run(const wxString &id)
{
    if (!Available(id)) return false;
    const auto command = commands.at(id);
    const Selection selection(*g_ActiveMadEdit);
    wxString details = _("Run only trusted programs. The selection will be sent to this program.") +
                       "\n\n" + _("Working directory") + "\n" + MadPaths::Get().DataDir() +
                       "\n\n" + _("Program and arguments");
    for (const auto &word : command.args) details += "\n  " + wxString::FromUTF8(word);
    details += "\n\n" + (command.destination == Destination::Replace ? _("Replace selection") :
                         command.destination == Destination::Document ? _("New document") : _("Command Output"));
    wxDialog dialog(&frame, wxID_ANY, _("Run External Command") + " / " + id.Mid(9),
                    wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
    auto *layout = new wxBoxSizer(wxVERTICAL);
    const int gap = dialog.FromDIP(10);
    auto *preview = new wxTextCtrl(&dialog, wxID_ANY, details, wxDefaultPosition, dialog.FromDIP(wxSize(560, 230)),
                                   wxTE_READONLY | wxTE_MULTILINE | wxHSCROLL);
    layout->Add(preview, 1, wxALL | wxEXPAND, gap);
    layout->Add(dialog.CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0, wxALL | wxEXPAND, gap);
    dialog.FindWindow(wxID_OK)->SetLabel(_("Run"));
    dialog.SetSizerAndFit(layout);
    if (dialog.ShowModal() != wxID_OK) return true;
    if (!Available(id) || !selection.Current(frame)) return false;

    wxString selected;
    g_ActiveMadEdit->GetSelText(selected);
    auto input = selected.utf8_string();
    if (input.empty() || input.size() > MaxBytes || input.find('\0') != std::string::npos ||
        wxString::FromUTF8(input) != selected)
    {
        frame.SetStatusText(_("The selection must be valid text up to 256 KiB in UTF-8."));
        return false;
    }

    auto result = std::make_shared<Result>();
    const auto submitted = tasks.Submit(request, 8 * 1024 * 1024,
        [args = command.args, timeout = command.timeout, input = std::move(input),
         cwd = MadPaths::Get().DataDir().utf8_string(), result](const MadTask &task) {
            using Clock = std::chrono::steady_clock;
            const auto deadline = Clock::now() + std::chrono::milliseconds(timeout);
            result->code = MadProcess::Run(args, cwd, false, [&] {
                result->timeout = Clock::now() >= deadline;
                return task.Cancelled() || result->timeout;
            }, [&](const char *data, size_t count) {
                if (count > MaxBytes - result->bytes.size())
                {
                    result->overflow = true;
                    return false;
                }
                result->bytes.append(data, count);
                return true;
            }, input);
            return MadTaskStatus::Ok;
        },
        [this, result, selection, destination = command.destination](MadTaskStatus status) {
            if (result->timeout) frame.SetStatusText(_("External command timed out."));
            else if (result->overflow) frame.SetStatusText(_("Command output exceeds 256 KiB."));
            else if (status != MadTaskStatus::Ok || result->code < 0)
                frame.SetStatusText(_("Cannot run external command. Check the program and arguments."));
            else if (result->code)
                frame.SetStatusText(wxString::Format(_("External command failed with exit code %d."), result->code));
            else if (!Enabled() || !selection.Current(frame))
                frame.SetStatusText(_("Document or selection changed. Command output discarded."));
            else
            {
                const auto &bytes = result->bytes;
                const auto text = wxString::FromUTF8(bytes);
                if (text.empty() || bytes.find('\0') != std::string::npos || text.utf8_string() != bytes)
                    frame.SetStatusText(_("Command must return nonempty UTF-8 text."));
                else Deliver(destination, text);
            }
        }, {}, MadTaskPriority::Interactive);
    if (submitted != MadTaskStatus::Ok)
    {
        frame.SetStatusText(_("Cannot schedule external command. Try again later."));
        return false;
    }
    frame.SetStatusText(_("Running external command..."));
    return true;
}

void MadExternalCommands::Deliver(Destination destination, const wxString &text)
{
    switch (destination)
    {
    case Destination::Replace:
        if (!g_ActiveMadEdit->ReplaceSelectedText(text))
        {
            frame.SetStatusText(_("Cannot replace selection. Check the encoding and read-only status."));
            return;
        }
        break;
    case Destination::Document:
        frame.OpenFile({}, false);
        g_ActiveMadEdit->SetEncoding("UTF-8");
        g_ActiveMadEdit->SetText(text);
        break;
    case Destination::Panel:
        if (!output)
        {
            output = new wxTextCtrl(frame.m_InfoNotebook, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                                    wxTE_READONLY | wxTE_MULTILINE | wxHSCROLL | wxTE_RICH2);
            output->SetName("ExternalOutput");
            output->SetMaxLength(MaxBytes * 2);
            MadDisplay::PanelColours(*output);
            frame.m_InfoNotebook->AddPage(output, _("Command Output"), true);
        }
        output->ChangeValue(text);
        ShowOutput();
        break;
    }
    frame.SetStatusText(_("External command completed."));
}

void MadExternalCommands::ShowOutput()
{
    if (!output) return;
    if (frame.InFocusMode()) frame.ExecuteCommand("menuFocusMode");
    frame.m_InfoNotebook->SetSelection(frame.m_InfoNotebook->FindPage(output));
    frame.m_AuiManager.GetPane(frame.m_InfoNotebook).Show();
    frame.m_AuiManager.Update();
}

void MadExternalCommands::Reset()
{
    request.Cancel();
    if (output)
    {
        frame.m_InfoNotebook->DeletePage(frame.m_InfoNotebook->FindPage(output));
        output = nullptr;
    }
    commands.clear();
    source.clear();
    loaded = false;
}
