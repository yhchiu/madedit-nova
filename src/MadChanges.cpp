#include "MadChanges.h"
#include "MadEditFrame.h"
#include "MadSideBar.h"
#include "MadEdit/MadEdit.h"
#include <wx/filename.h>

extern MadEdit *g_ActiveMadEdit;

namespace
{
struct Reports
{
    MadGit::Status workspace, active;
};

wxString CurrentFile()
{
    return g_ActiveMadEdit ? g_ActiveMadEdit->GetFileName() : wxString();
}

wxString Summary(const MadGit::Status &report, const wxString &file)
{
    using namespace MadGit;
    if (report.result == Result::Outside) return {};
    if (report.result == Result::Unavailable) return _("Git unavailable");
    if (report.result == Result::Limit) return _("Git status limit reached");
    if (report.result != Result::Ok) return _("Git status unavailable");
    wxString label = "Git " + wxString::FromUTF8(report.repo.branch);
    if (report.repo.detached) label += _(" (detached)");
    label += wxString::Format("  %zu", report.changed);
    if (file.empty()) return label;
    wxFileName name(file);
    if (!name.MakeRelativeTo(wxString::FromUTF8(report.repo.root))) return label;
    const auto code = report.Code(name.GetFullPath(wxPATH_UNIX).utf8_string());
    if (code.empty()) return label + _("  Clean");
    if (code == "!!") return label + _("  Ignored");
    if (code == "??") return label + _("  Untracked");
    if (Classify(code) == Kind::Conflict) return label + _("  Conflict");
    wxString xy = wxString::FromUTF8(code);
    xy.Replace(" ", ".");
    return label + "  " + xy;
}
}

MadChanges::MadChanges(MadEditFrame &owner, MadTaskQueue &queue)
    : frame(owner), tasks(queue), enabled(frame.m_Config->ReadBool("/MadEdit/GitStatus", true))
{
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        if (event.GetId() == menuGitStatus) event.Check(enabled);
        else event.Enable(enabled && (!CurrentFile().empty() || !frame.Workspace().Root().empty()));
    }, menuGitStatus, menuRefreshGit);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        if (event.GetId() == menuGitStatus)
        {
            enabled = !enabled;
            frame.m_Config->Write("/MadEdit/GitStatus", enabled);
        }
        Refresh();
    }, menuGitStatus, menuRefreshGit);
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) { Scan(); }, delay.GetId());
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) {
        if (!delay.IsRunning() && !gitRequest.Pending()) Scan();
    }, poll.GetId());
    poll.Start(3000);
}

void MadChanges::ShowStatus(const wxString &text)
{
    auto *bar = frame.GetStatusBar();
    if (bar->GetFieldsCount() == 8 && bar->GetStatusText(7) == text) return;
    if (text.empty())
    {
        const int widths[] = {-3, -5, -5, -3, -3, -2, -1};
        if (bar->GetFieldsCount() != 7) bar->SetFieldsCount(7, widths);
        return;
    }
    if (bar->GetFieldsCount() != 8)
    {
        const int widths[] = {-3, -5, -5, -3, -3, -2, -1, -6};
        bar->SetFieldsCount(8, widths);
    }
    bar->SetStatusText(text, 7);
}

void MadChanges::Stop()
{
    poll.Stop();
    delay.Stop();
    gitRequest.Cancel();
}

void MadChanges::Refresh()
{
    if (frame.Previewing()) return;
    gitRequest.Cancel();
    delay.Stop();
    const auto path = CurrentFile();
    if (!enabled) frame.SideBar()->SetGit({});
    if (!enabled || path != file || frame.Workspace().Root() != folder) ShowStatus({});
    file = path;
    folder = frame.Workspace().Root();
    if (enabled) delay.StartOnce(120);
}

void MadChanges::Scan()
{
    if (!enabled || frame.Previewing()) return;
    if (file != CurrentFile() || folder != frame.Workspace().Root()) { Refresh(); return; }
    if (file.empty() && folder.empty()) return;
    auto reports = std::make_shared<Reports>();
    auto state = tasks.Submit(gitRequest, 20 * 1024 * 1024,
        [reports, root = folder.utf8_string(), dir = wxFileName(file).GetPath().utf8_string()]
        (const MadTask &task) {
            auto stop = [&] { return task.Cancelled(); };
            reports->workspace = MadGit::Inspect(root, stop);
            if (!dir.empty() && root != dir)
                reports->active = MadGit::Inspect(dir, stop, &reports->workspace);
            else reports->active = reports->workspace;
            return MadTaskStatus::Ok;
        },
        [this, reports](MadTaskStatus result) {
            if (frame.Previewing() || file != CurrentFile() || folder != frame.Workspace().Root()) return;
            if (result == MadTaskStatus::Ok) frame.SideBar()->SetGit(reports->workspace);
            ShowStatus(result == MadTaskStatus::Ok ? Summary(reports->active, file) : _("Git status unavailable"));
        });
    if (state != MadTaskStatus::Ok) ShowStatus(_("Git status busy"));
}
