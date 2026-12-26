#include "MadBuild.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include "MadDisplay.h"
#include "MadProcess.h"
#include <wx/choice.h>
#include <wx/filename.h>
#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <algorithm>
#include <chrono>
#include <mutex>

extern MadEdit *g_ActiveMadEdit;

namespace
{
constexpr size_t MaxOutput = 256 * 1024;
constexpr int MaxRows = 4096;

wxString Trim(wxString value) { return value.Trim().Trim(false); }

struct Target
{
    wxString name, command, root, directory;
    bool invalid = false;
};

// Deferred parsing leaves unknown project fields and other sections intact.
std::vector<Target> Targets(const wxString &definition)
{
    std::vector<Target> result;
    Target *target = nullptr;
    for (auto line : wxSplit(definition, '\n', 0))
    {
        line = Trim(line);
        if (line.StartsWith("[") && line.EndsWith("]"))
        {
            target = nullptr;
            if (line != "[Build]" && !line.StartsWith("[Build:")) continue;
            if (result.size() == 64) return {};
            target = &result.emplace_back();
            target->name = line == "[Build]" ? _("Build") : Trim(line.Mid(7, line.size() - 8));
            if (target->name.empty()) target->invalid = true;
        }
        else if (target && line.Contains("="))
        {
            const auto key = Trim(line.BeforeFirst('='));
            auto *field = key == "Command" ? &target->command : key == "Root" ? &target->root :
                          key == "WorkingDir" ? &target->directory : nullptr;
            if (field)
            {
                if (!field->empty()) target->invalid = true;
                *field = Trim(line.AfterFirst('='));
                if (field->empty()) target->invalid = true;
            }
        }
    }
    return result;
}

// Tokenize before substitution so spaces and quotes in a path cannot add
// arguments. Backslashes are literal, including in Windows paths.
bool Arguments(const wxString &line, std::vector<wxString> &args)
{
    wxString word;
    wxChar quote = 0;
    bool started = false;
    for (auto c : line)
    {
        if (!quote && (c == ' ' || c == '\t'))
        {
            if (started) args.push_back(word);
            started = false;
            word.clear();
            continue;
        }
        started = true;
        if (quote && c == quote) quote = 0;
        else if (!quote && (c == '"' || c == '\'')) quote = c;
        else word += c;
    }
    if (started) args.push_back(word);
    return !quote && !args.empty() && !args.front().empty() && args.size() <= 512;
}

struct Command
{
    wxString directory;
    std::vector<std::string> args;
    wxString Describe() const
    {
        wxString text = _("Working directory") + "\n" + directory + "\n\n" + _("Program and arguments");
        for (const auto &arg : args) text += "\n  " + wxString::FromUTF8(arg);
        return text;
    }
};

bool Resolve(const Target &target, const MadProject &project, const wxString &active, Command &command)
{
    std::vector<wxString> words;
    if (target.invalid || !Arguments(target.command, words)) return false;
    wxFileName file(active);
    const auto base = wxFileName(project.file).GetPath();
    auto root = base;
    if (!target.root.empty())
    {
        auto it = std::find_if(project.roots.begin(), project.roots.end(),
                               [&](const MadRoot &r) { return r.name == target.root; });
        if (it == project.roots.end()) return false;
        root = it->path;
    }
    auto expand = [&](const wxString &value, wxString &out) {
        for (size_t i = 0; i < value.size(); )
        {
            if (value[i] != '$' || i + 1 == value.size() || value[i + 1] != '{')
            {
                out += value[i++];
                continue;
            }
            auto end = value.find('}', i + 2);
            if (end == wxString::npos) return false;
            auto key = value.Mid(i + 2, end - i - 2);
            if (key == "root") out += root;
            else if (key == "project_dir") out += base;
            else if (active.empty()) return false;
            else if (key == "file") out += active;
            else if (key == "file_dir") out += file.GetPath();
            else if (key == "file_name") out += file.GetFullName();
            else if (key == "file_base_name") out += file.GetName();
            else return false;
            if (out.size() > 32768) return false;
            i = end + 1;
        }
        return out.find_first_of("\r\n") == wxString::npos;
    };
    wxString cwd;
    if (!expand(target.directory, cwd)) return false;
    auto dir = wxFileName::DirName(cwd.empty() ? root : cwd);
    if (!dir.Normalize(wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE, root)) return false;
    command.directory = dir.GetPath();
    size_t size = 0;
    for (const auto &word : words)
    {
        wxString expanded;
        if (!expand(word, expanded)) return false;
        command.args.push_back(expanded.utf8_string());
        size += command.args.back().size() + 1;
        if (size > 32768) return false;
    }
    return !command.args.front().empty();
}

// Accept path:line[:column]: and path(line[,column]):, including drive
// letters, spaces, and parentheses in file names. Never probe files here.
bool Location(const wxString &line, wxString &path, int &number, int &column)
{
    auto read = [&](size_t &pos, int &value) {
        value = 0;
        while (pos < line.size() && line[pos] >= '0' && line[pos] <= '9')
        {
            if (value > 10000000) return false;
            value = value * 10 + int(line[pos++] - '0');
        }
        return value > 0;
    };
    if (line.size() > 8192) return false;
    for (size_t i = 1; i < line.size(); ++i)
    {
        const bool paren = line[i] == '(';
        if (!paren && line[i] != ':') continue;
        size_t pos = i + 1;
        if (!read(pos, number)) continue;
        column = 0;
        if (pos < line.size() && line[pos] == (paren ? ',' : ':'))
        {
            size_t next = pos + 1;
            int col;
            if (read(next, col) && next < line.size() && line[next] == (paren ? ')' : ':'))
            {
                column = col;
                pos = next;
            }
        }
        if (paren)
        {
            if (pos == line.size() || line[pos++] != ')') continue;
            while (pos < line.size() && line[pos] == ' ') ++pos;
        }
        if (pos == line.size() || line[pos] != ':') continue;
        path = Trim(line.Left(i));
        return !path.empty();
    }
    return false;
}

struct Stream
{
    std::mutex mutex;
    std::string data;
    int code = MadProcess::Failed;
    bool overflow = false;
    std::string Take()
    {
        std::lock_guard<std::mutex> lock(mutex);
        std::string batch;
        batch.swap(data);
        return batch;
    }
};
}

void MadBuild::BindCommands()
{
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        bool enabled = !diagnostics.empty();
        switch (event.GetId())
        {
        case menuBuild: enabled = !Running() && !frame.Project().file.empty(); break;
        case menuCancelBuild: enabled = Running(); break;
        case menuBuildOutput: enabled = !directory.empty(); break;
        }
        event.Enable(enabled && !frame.Previewing());
    }, menuBuild, menuPreviousBuildError);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        switch (event.GetId())
        {
        case menuBuild: Choose(); break;
        case menuCancelBuild:
            if (Running())
            {
                request.Cancel();
                Append({}, true);
                Finish(_("Build cancelled."));
            }
            break;
        case menuBuildOutput: Show(); break;
        case menuNextBuildError: Visit(current + 1); break;
        case menuPreviousBuildError: Visit(current <= 0 ? int(diagnostics.size()) - 1 : current - 1); break;
        }
    }, menuBuild, menuPreviousBuildError);
}

void MadBuild::Choose()
{
    if (Running() || frame.Project().file.empty()) return;
    const auto &project = frame.Project();
    auto targets = Targets(project.extra);
    if (targets.empty())
    {
        frame.SetStatusText(_("Add a [Build] section with Command to the project, then refresh the folder."));
        return;
    }
    const auto active = g_ActiveMadEdit ? g_ActiveMadEdit->GetFileName() : wxString();
    wxDialog dialog(&frame, wxID_ANY, _("Build Project"), wxDefaultPosition, wxDefaultSize,
                    wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
    auto *layout = new wxBoxSizer(wxVERTICAL);
    const int gap = dialog.FromDIP(10);
    auto *choice = new wxChoice(&dialog, wxID_ANY);
    choice->SetName("BuildTarget");
    for (auto &target : targets) choice->Append(target.name);
    choice->SetSelection(0);
    layout->Add(choice, 0, wxALL | wxEXPAND, gap);
    auto *details = new wxTextCtrl(&dialog, wxID_ANY, {}, wxDefaultPosition, dialog.FromDIP(wxSize(540, 190)),
                                   wxTE_READONLY | wxTE_MULTILINE | wxHSCROLL);
    details->SetName("BuildCommand");
    layout->Add(details, 1, wxLEFT | wxRIGHT | wxEXPAND, gap);
    layout->Add(new wxStaticText(&dialog, wxID_ANY,
        _("Run only trusted project commands. Unsaved changes are not written to disk.")), 0, wxALL, gap);
    layout->Add(dialog.CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0, wxALL | wxEXPAND, gap);
    auto *ok = dialog.FindWindow(wxID_OK);
    ok->SetLabel(_("Build"));
    Command selected;
    auto preview = [&] {
        selected = {};
        const bool valid = Resolve(targets[choice->GetSelection()], project, active, selected);
        details->ChangeValue(valid ? selected.Describe() :
            _("Invalid command, folder or variable. File variables require a named tab."));
        ok->Enable(valid);
    };
    choice->Bind(wxEVT_CHOICE, [&](wxCommandEvent &) { preview(); });
    preview();
    dialog.SetSizerAndFit(layout);
    if (dialog.ShowModal() == wxID_OK && ok->IsEnabled() && !Running())
        Start(selected.args, selected.directory, targets[choice->GetSelection()].name);
}

void MadBuild::Start(const std::vector<std::string> &args, const wxString &cwd, const wxString &name)
{
    Reset();
    directory = cwd;
    output = new wxTextCtrl(frame.m_InfoNotebook, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                            wxTE_MULTILINE | wxTE_READONLY | wxHSCROLL | wxTE_RICH2);
    output->SetName("BuildOutput");
    output->SetMaxLength(MaxOutput + 65536);
    MadDisplay::PanelColours(*output);
    output->Bind(wxEVT_LEFT_DCLICK, [this](wxMouseEvent &event) {
        long col, row;
        if (output->HitTest(event.GetPosition(), &col, &row) >= wxTE_HT_ON_TEXT) VisitRow(row);
        else event.Skip();
    });
    output->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent &event) {
        long col, row;
        if ((event.GetKeyCode() == WXK_RETURN || event.GetKeyCode() == WXK_NUMPAD_ENTER) &&
            output->PositionToXY(output->GetInsertionPoint(), &col, &row)) VisitRow(row);
        else event.Skip();
    });
    frame.m_InfoNotebook->AddPage(output, _("Build Output"), true);
    Show();
    output->AppendText("[" + name + "] " + cwd + "\n");
    rows = 1;
    auto stream = std::make_shared<Stream>();
    const auto submitted = tasks.Submit(request, 8 * 1024 * 1024,
        [args, path = cwd.utf8_string(), stream](const MadTask &task) {
            // Continue draining after the display limit to avoid blocking
            // a compiler or changing the outcome of an otherwise valid build.
            using Clock = std::chrono::steady_clock;
            auto update = Clock::now();
            size_t total = 0;
            stream->code = MadProcess::Run(args, path, true, [&] { return task.Cancelled(); },
                [&](const char *bytes, size_t n) {
                    if (n > MaxOutput - total) stream->overflow = true;
                    if (total == MaxOutput) return true;
                    n = std::min(n, MaxOutput - total);
                    {
                        std::lock_guard<std::mutex> lock(stream->mutex);
                        stream->data.append(bytes, n);
                    }
                    total += n;
                    if (Clock::now() >= update)
                    {
                        task.Progress(total);
                        update = Clock::now() + std::chrono::milliseconds(60);
                    }
                    return true;
                });
            return MadTaskStatus::Ok;
        },
        [this, stream](MadTaskStatus status) {
            Append(stream->Take(), true);
            truncated |= stream->overflow;
            const int code = stream->code;
            if (status != MadTaskStatus::Ok || code == MadProcess::Failed)
                Finish(_("Build process failed."));
            else if (code == MadProcess::Unavailable)
                Finish(_("Cannot launch the build program. Check the command and working directory."));
            else if (code) Finish(wxString::Format(_("Build failed with exit code %d."), code));
            else Finish(_("Build succeeded."));
        },
        [this, stream](size_t) { Append(stream->Take(), false); }, MadTaskPriority::Interactive);
    if (submitted == MadTaskStatus::Ok) frame.SetStatusText(_("Building..."));
    else Finish(_("Cannot schedule the build. Try again later."));
}

void MadBuild::Show()
{
    if (!output) return;
    if (frame.InFocusMode()) frame.ExecuteCommand("menuFocusMode");
    frame.m_InfoNotebook->SetSelection(frame.m_InfoNotebook->FindPage(output));
    frame.m_AuiManager.GetPane(frame.m_InfoNotebook).Show();
    frame.m_AuiManager.Update();
}

void MadBuild::Append(const std::string &bytes, bool finish)
{
    if (truncated) return;
    pending += bytes;
    wxString batch;
    size_t start = 0;
    while (start < pending.size())
    {
        const auto end = pending.find('\n', start);
        if (end == std::string::npos && !finish) break;
        if (rows > MaxRows) { truncated = true; break; }
        auto raw = pending.substr(start, end - start);
        if (!raw.empty() && raw.back() == '\r') raw.pop_back();
        for (char &c : raw) if (!c || c == '\r') c = ' ';
        wxString line = wxString::FromUTF8(raw);
        if (line.empty() && !raw.empty()) line = wxString(raw.data(), wxConvISO8859_1, raw.size());
        Diagnostic diagnostic;
        diagnostic.row = rows++;
        if (Location(line, diagnostic.path, diagnostic.line, diagnostic.column))
            diagnostics.push_back(std::move(diagnostic));
        batch += line + "\n";
        if (end == std::string::npos) { start = pending.size(); break; }
        start = end + 1;
    }
    pending.erase(0, start);
    if (!batch.empty()) output->AppendText(batch);
}

void MadBuild::Finish(const wxString &message)
{
    if (truncated) output->AppendText(_("Build output truncated.") + "\n");
    output->AppendText("[" + message + "]\n");
    frame.SetStatusText(message);
    std::string().swap(pending);
}

void MadBuild::VisitRow(long row)
{
    for (size_t i = 0; i < diagnostics.size(); ++i)
        if (diagnostics[i].row == row) { Visit(int(i)); break; }
}

void MadBuild::Visit(int index)
{
    if (diagnostics.empty()) return;
    current = index % int(diagnostics.size());
    const auto &item = diagnostics[current];
    wxFileName file(item.path);
    MadViewState target;
    target.line = item.line;
    target.column = item.column;
    if (file.Normalize(wxPATH_NORM_ABSOLUTE | wxPATH_NORM_DOTS, directory))
        target.path = file.GetFullPath();
    long pos = output->XYToPosition(0, item.row);
    if (pos >= 0)
    {
        output->ShowPosition(pos);
        output->SetSelection(pos, pos + output->GetLineLength(item.row));
    }
    if (target.path.empty() || !frame.Navigate(target))
        frame.SetStatusText(_("Cannot open the file named in the build output."));
}

void MadBuild::Reset()
{
    request.Cancel();
    if (output)
    {
        frame.m_InfoNotebook->DeletePage(frame.m_InfoNotebook->FindPage(output));
        output = nullptr;
    }
    current = -1;
    truncated = false;
    directory.clear();
    std::string().swap(pending);
    std::vector<Diagnostic>().swap(diagnostics);
}
