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

struct MadChanges::Comparison
{
    MadDocumentSnapshot snapshot{};
    MadRevision::Input input;
    MadRevision::Source source;
    MadRevision::Result status = MadRevision::Result::Ok;
    MadDiff diff{};
    std::string baseline;

    bool Current(MadEdit *edit) const
    {
        return edit && edit->Document().Id() == snapshot.id &&
               edit->Document().Version() == snapshot.version &&
               edit->GetFileName() == snapshot.path && edit->GetEncodingName() == snapshot.encoding &&
               edit->IsTextFile() && edit->GetEditMode() == emTextMode;
    }
};

MadChanges::MadChanges(MadEditFrame &owner, MadTaskQueue &queue)
    : frame(owner), tasks(queue), enabled(frame.m_Config->ReadBool("/MadEdit/GitStatus", true))
{
    incremental = frame.m_Config->ReadBool("/MadEdit/IncrementalDiff", true);
    source = MadRevision::Source(std::clamp(frame.m_Config->ReadLong("/MadEdit/DiffBase", 0), 0L, 2L));
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        event.Check(event.GetId() == menuIncrementalDiff ? incremental :
                    incremental && event.GetId() - menuDiffDisk == int(source));
    }, menuIncrementalDiff, menuDiffIndex);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        if (event.GetId() == menuIncrementalDiff) incremental = !incremental;
        else
        {
            incremental = true;
            source = MadRevision::Source(event.GetId() - menuDiffDisk);
        }
        frame.m_Config->Write("/MadEdit/IncrementalDiff", incremental);
        frame.m_Config->Write("/MadEdit/DiffBase", long(source));
        lastError.clear();
        Edited();
    }, menuIncrementalDiff, menuDiffIndex);
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) { Compare(); }, diffDelay.GetId());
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
        if (!diffDelay.IsRunning() && !diffRequest.Pending()) Compare();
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
    diffDelay.Stop();
    diffRequest.Cancel();
    delay.Stop();
    gitRequest.Cancel();
}

void MadChanges::Refresh()
{
    if (frame.Previewing()) return;
    if (comparison && !comparison->Current(g_ActiveMadEdit)) Edited();
    else if (incremental) diffDelay.StartOnce(180);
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

void MadChanges::ClearDiff()
{
    if (comparison)
    {
        if (auto *edit = frame.FindDocument(comparison->snapshot.id)) edit->SetDiffMarks({});
        comparison.reset();
    }
}

void MadChanges::Edited()
{
    diffRequest.Cancel();
    diffDelay.Stop();
    ClearDiff();
    if (incremental) diffDelay.StartOnce(180);
}

void MadChanges::DiffError(const wxString &text)
{
    ClearDiff();
    if (text != lastError) frame.SetStatusText(text);
    lastError = text;
}

void MadChanges::Compare()
{
    using namespace MadRevision;
    auto *edit = g_ActiveMadEdit;
    if (frame.Previewing()) return;
    if (!incremental || !edit || edit->GetEditMode() != emTextMode || !edit->IsTextFile() ||
        edit->GetFileName().empty())
    {
        ClearDiff();
        return;
    }
    const auto limit = Limit(frame);
    if (!limit || edit->GetFileSize() > wxFileOffset(limit))
    {
        DiffError(Error(Result::Limit, source));
        return;
    }
    auto data = std::make_shared<Comparison>();
    data->source = source;
    data->input = {edit->GetFileName().utf8_string(), edit->GetEncodingName().Upper().utf8_string(), limit};
    // Poll the baseline without copying the open document again when only
    // the filesystem or Git index may have changed.
    if (comparison && !comparison->Current(edit)) ClearDiff();
    auto known = comparison;
    if (!known && edit->ReadSnapshot(limit, data->snapshot) != MadReadResult::Success) return;
    auto state = tasks.Submit(diffRequest, 36 * 1024 * 1024,
        [data, known](const MadTask &task) {
            const auto stop = [&] { return task.Cancelled(); };
            data->status = data->input.Read(data->source, data->baseline, stop);
            if (data->status != Result::Ok) return MadTaskStatus::Ok;
            if (known && known->baseline == data->baseline) return MadTaskStatus::Ok;
            if (known) data->snapshot = known->snapshot;
            const auto &bytes = data->snapshot.bytes;
            std::string_view current(bytes.empty() ? "" : reinterpret_cast<const char *>(bytes.data()), bytes.size());
            if (!data->input.Valid(current)) { data->status = Result::Binary; return MadTaskStatus::Ok; }
            auto base = std::string_view(data->baseline);
            current.remove_prefix(data->input.Bom(current));
            base.remove_prefix(data->input.Bom(base));
            data->diff = MadCompareLines(base, current, stop, data->input.Format());
            if (data->diff.status == MadDiffStatus::Limit) data->status = Result::Limit;
            return MadTaskStatus::Ok;
        },
        [this, data, known](MadTaskStatus result) {
            auto *edit = g_ActiveMadEdit;
            if (frame.Previewing() || !(known ? known : data)->Current(edit) || source != data->source) return;
            if (result != MadTaskStatus::Ok) { DiffError(_("Comparison failed.")); return; }
            if (data->status != Result::Ok) { DiffError(Error(data->status, source)); return; }
            if (known && !data->snapshot.id) return; // unchanged baseline
            if (!lastError.empty() && frame.GetStatusBar()->GetStatusText() == lastError) frame.SetStatusText({});
            lastError.clear();
            comparison = data;
            std::vector<MadDiffKind> marks;
            for (const auto &block : data->diff.blocks)
            {
                if (block.kind == MadDiffKind::Equal) continue;
                if (marks.empty()) marks.resize(edit->GetLineCount(), MadDiffKind::Equal);
                size_t start = std::min<size_t>(block.right.first, marks.size() - 1);
                auto count = std::max(1u, block.right.count);
                std::fill_n(marks.begin() + start, std::min<size_t>(count, marks.size() - start), block.kind);
            }
            edit->SetDiffMarks(std::move(marks));
        });
    if (state != MadTaskStatus::Ok) diffDelay.StartOnce(500);
}
