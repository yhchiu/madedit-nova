#include "MadChanges.h"
#include "MadCompare.h"
#include "MadEditFrame.h"
#include "MadSideBar.h"
#include "MadEdit/MadEdit.h"
#include <wx/filename.h>
#include <wx/sizer.h>

extern MadEdit *g_ActiveMadEdit;

namespace
{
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

    struct Hunk
    {
        int first, last;
        MadRegion original, edited;
    };
    std::vector<Hunk> hunks;

    std::string_view CurrentBytes() const
    {
        const auto &bytes = snapshot.bytes;
        return {bytes.empty() ? "" : reinterpret_cast<const char *>(bytes.data()), bytes.size()};
    }

    void MapHunks()
    {
        auto span = [&](const auto &lines, MadDiffRange range, std::string_view text) {
            auto start = [&](size_t i) -> wxFileOffset {
                return i < lines.size() ? input.Bom(text) + lines[i].start : text.size();
            };
            return MadRegion{start(range.first), start(range.first + range.count)};
        };
        // Adjacent ending changes and insertions/deletions must be restored
        // together, particularly when adding or removing the final newline.
        for (size_t i = 0; i < diff.blocks.size(); ++i)
        {
            auto block = diff.blocks[i];
            if (block.kind == MadDiffKind::Equal) continue;
            while (i + 1 < diff.blocks.size() && diff.blocks[i + 1].kind != MadDiffKind::Equal)
            {
                const auto &next = diff.blocks[++i];
                block.left.count += next.left.count;
                block.right.count += next.right.count;
            }
            int first = int(block.right.first);
            hunks.push_back({first, first + std::max(1, int(block.right.count)) - 1,
                             span(diff.left, block.left, baseline), span(diff.right, block.right, CurrentBytes())});
        }
    }

    const Hunk *At(int line) const
    {
        auto it = std::lower_bound(hunks.begin(), hunks.end(), line,
            [](const Hunk &hunk, int value) { return hunk.last < value; });
        return it != hunks.end() && it->first <= line ? &*it : nullptr;
    }

    bool Current(MadEdit *edit) const
    {
        return edit && edit->Document().Id() == snapshot.id &&
               edit->Document().Version() == snapshot.version &&
               edit->GetFileName() == snapshot.path && edit->GetEncodingName() == snapshot.encoding &&
               edit->IsTextFile() && edit->GetEditMode() == emTextMode;
    }
};

MadChanges::MadChanges(MadEditFrame &owner, MadTaskQueue &queue)
    : frame(owner), tasks(queue)
{
    enabled = frame.Performance().Enabled(MadFeature::GitStatus);
    incremental = frame.Performance().Enabled(MadFeature::IncrementalDiff);
    source = MadRevision::Source(std::clamp(frame.m_Config->ReadLong("/MadEdit/DiffBase", 0), 0L, 2L));
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        event.Check(event.GetId() == menuIncrementalDiff ? incremental :
                    incremental && event.GetId() - menuDiffDisk == int(source));
    }, menuIncrementalDiff, menuDiffIndex);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        if (event.GetId() != menuIncrementalDiff)
            SetSource(MadRevision::Source(event.GetId() - menuDiffDisk));
        if (event.GetId() == menuIncrementalDiff || !incremental)
            frame.ToggleFeature(MadFeature::IncrementalDiff);
    }, menuIncrementalDiff, menuDiffIndex);
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) { Compare(); }, diffDelay.GetId());
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        const auto id = event.GetId();
        event.Enable(HasChange(id == menuPreviewChange || id == menuRevertChange) &&
            (id != menuRevertChange || (!g_ActiveMadEdit->IsReadOnly() && !restoreRequest.Pending())));
    }, menuNextChange, menuRevertChange);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        ChangeAction(event.GetId());
    }, menuNextChange, menuRevertChange);
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        if (event.GetId() == menuGitStatus) event.Check(enabled);
        else event.Enable(enabled && (!CurrentFile().empty() || !frame.Workspace().Identity().empty()));
    }, menuGitStatus, menuRefreshGit);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        if (event.GetId() == menuGitStatus) frame.ToggleFeature(MadFeature::GitStatus);
        else Refresh();
    }, menuGitStatus, menuRefreshGit);
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        auto *edit = g_ActiveMadEdit;
        event.Enable(!frame.Previewing() && edit && !edit->GetFileName().empty() &&
                     edit->IsTextFile() && edit->GetEditMode() == emTextMode);
    }, menuCompareVersions);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        if (g_ActiveMadEdit) MadCompareVersions(frame, tasks, g_ActiveMadEdit->CaptureView(), source);
    }, menuCompareVersions);
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) { Scan(); }, delay.GetId());
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) {
        if (enabled && !delay.IsRunning() && !gitRequest.Pending()) Scan();
        if (CanCompare() && !diffDelay.IsRunning() && !diffRequest.Pending()) Compare();
    }, poll.GetId());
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
    restoreRequest.Cancel();
    diffDelay.Stop();
    diffRequest.Cancel();
    delay.Stop();
    gitRequest.Cancel();
}

bool MadChanges::CanCompare() const
{
    auto *edit = g_ActiveMadEdit;
    return incremental && edit && edit->GetEditMode() != emColumnMode &&
        frame.Performance().AllowsText(edit->GetFileSize(), edit->IsTextFile(),
                                       edit->GetEditMode() == emHexMode, 4 * 1024 * 1024) &&
        !edit->GetFileName().empty();
}

void MadChanges::UpdatePoll()
{
    if ((enabled && (!file.empty() || !folder.empty())) || CanCompare())
    {
        if (!poll.IsRunning()) poll.Start(3000);
    }
    else poll.Stop();
}

void MadChanges::SetSource(MadRevision::Source value)
{
    source = value;
    frame.m_Config->Write("/MadEdit/DiffBase", long(source));
    if (incremental) Edited();
}

void MadChanges::Configure(bool limitsChanged)
{
    const bool wasEnabled = enabled;
    const bool wasIncremental = incremental;
    enabled = frame.Performance().Enabled(MadFeature::GitStatus);
    incremental = frame.Performance().Enabled(MadFeature::IncrementalDiff);
    if (wasEnabled && !enabled)
    {
        gitRequest.Cancel();
        delay.Stop();
        if (!file.empty() || !folder.empty())
        {
            frame.SideBar()->SetGit({});
            ShowStatus({});
        }
        file.clear();
        folder.clear();
    }
    if (wasIncremental != incremental || (incremental && limitsChanged))
    {
        if (!lastError.empty() && frame.GetStatusBar()->GetStatusText() == lastError) frame.SetStatusText({});
        lastError.clear();
        Edited();
    }
    if (!wasEnabled && enabled) Refresh();
    UpdatePoll();
}

void MadChanges::Refresh()
{
    if ((!enabled && !incremental) || frame.Previewing()) return;
    if (incremental)
    {
        if (!CanCompare() || (comparison && !comparison->Current(g_ActiveMadEdit))) Edited();
        else diffDelay.StartOnce(180);
    }
    if (enabled)
    {
        gitRequest.Cancel();
        delay.Stop();
        const auto path = CurrentFile();
        if (path != file || frame.Workspace().Identity() != folder) ShowStatus({});
        file = path;
        folder = frame.Workspace().Identity();
        if (!file.empty() || !folder.empty()) delay.StartOnce(120);
    }
    UpdatePoll();
}

void MadChanges::WorkspaceChanged()
{
    if (!enabled) return;
    gitRequest.Cancel();
    delay.Stop();
    if (!frame.Workspace().Scanning()) Refresh();
}

void MadChanges::Scan()
{
    if (!enabled || frame.Previewing()) return;
    if (file != CurrentFile() || folder != frame.Workspace().Identity()) { Refresh(); return; }
    if (file.empty() && folder.empty()) return;
    if (frame.Workspace().Scanning()) return;
    auto reports = std::make_shared<std::vector<MadGit::Status>>();
    std::vector<std::string> dirs;
    if (!file.empty()) dirs.push_back(wxFileName(file).GetPath().utf8_string());
    for (const auto &root : frame.Workspace().Roots())
        if (dirs.empty() || dirs.front() != root.path.utf8_string()) dirs.push_back(root.path.utf8_string());
    auto state = tasks.Submit(gitRequest, 20 * 1024 * 1024,
        [reports, dirs = std::move(dirs)](const MadTask &task) {
            *reports = MadGit::InspectAll(dirs, [&] { return task.Cancelled(); });
            return MadTaskStatus::Ok;
        },
        [this, reports, version = frame.Workspace().Version()](MadTaskStatus result) {
            if (frame.Previewing() || file != CurrentFile() || version != frame.Workspace().Version()) return;
            if (result == MadTaskStatus::Ok && !reports->empty())
            {
                frame.SideBar()->SetGit(*reports);
                ShowStatus(Summary(reports->front(), file));
            }
            else ShowStatus(_("Git status unavailable"));
        }, {}, MadTaskPriority::Background);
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
    restoreRequest.Cancel();
    diffRequest.Cancel();
    diffDelay.Stop();
    ClearDiff();
    UpdatePoll();
    if (CanCompare()) diffDelay.StartOnce(180);
    else if (incremental && g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode() == emTextMode &&
             g_ActiveMadEdit->IsTextFile() && !CurrentFile().empty())
        DiffError(MadRevision::Error(MadRevision::Result::Limit, source));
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
    const auto limit = frame.Performance().TextLimit(4 * 1024 * 1024);
    if (!limit || edit->GetFileSize() > wxFileOffset(limit))
    {
        DiffError(Error(Result::Limit, source));
        return;
    }
    auto data = std::make_shared<Comparison>();
    data->source = source;
    data->input = {edit->GetFileName().utf8_string(), edit->GetEncodingName().Upper().utf8_string(),
                   size_t(limit)};
    // Poll the baseline without copying the open document again when only
    // the filesystem or Git index may have changed.
    if (comparison && !comparison->Current(edit)) ClearDiff();
    auto known = comparison;
    if (!known && edit->ReadSnapshot(size_t(limit), data->snapshot) != MadReadResult::Success) return;
    auto state = tasks.Submit(diffRequest, 36 * 1024 * 1024,
        [data, known](const MadTask &task) {
            const auto stop = [&] { return task.Cancelled(); };
            data->status = data->input.Read(data->source, data->baseline, stop);
            if (data->status != Result::Ok) return MadTaskStatus::Ok;
            if (known && known->baseline == data->baseline) return MadTaskStatus::Ok;
            if (known) data->snapshot = known->snapshot;
            auto current = data->CurrentBytes();
            if (!data->input.Valid(current)) { data->status = Result::Binary; return MadTaskStatus::Ok; }
            auto base = std::string_view(data->baseline);
            current.remove_prefix(data->input.Bom(current));
            base.remove_prefix(data->input.Bom(base));
            data->diff = MadCompareLines(base, current, stop, data->input.Format());
            if (data->diff.status == MadDiffStatus::Limit) data->status = Result::Limit;
            else if (!stop()) data->MapHunks();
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
        }, {}, MadTaskPriority::Background);
    if (state != MadTaskStatus::Ok) diffDelay.StartOnce(500);
}

bool MadChanges::HasChange(bool atCaret) const
{
    auto *edit = g_ActiveMadEdit;
    if (frame.Previewing() || !comparison || !comparison->Current(edit) || comparison->hunks.empty())
        return false;
    return !atCaret || comparison->At(edit->GetLineByPos(edit->GetCaretPosition()));
}

void MadChanges::ChangeAction(int command)
{
    if (!HasChange(false)) return;
    auto data = comparison;
    auto *edit = g_ActiveMadEdit;
    const int line = edit->GetLineByPos(edit->GetCaretPosition());
    if (command == menuNextChange || command == menuPreviousChange)
    {
        const auto &items = data->hunks;
        int target;
        if (command == menuNextChange)
        {
            auto it = std::find_if(items.begin(), items.end(), [line](const auto &h) { return h.first > line; });
            target = (it == items.end() ? items.front() : *it).first;
        }
        else
        {
            auto it = std::find_if(items.rbegin(), items.rend(), [line](const auto &h) { return h.last < line; });
            target = (it == items.rend() ? items.back() : *it).first;
        }
        MadViewState location;
        location.id = edit->Document().Id();
        location.line = target + 1;
        frame.Navigate(location);
        return;
    }

    auto *hunk = data->At(line);
    if (!hunk) return;
    const auto original = hunk->original, edited = hunk->edited;
    const auto oldBytes = std::string_view(data->baseline).substr(original.begin, original.end - original.begin);
    const auto newBytes = data->CurrentBytes().substr(edited.begin, edited.end - edited.begin);
    wxString before, after;
    if (!MadRevision::Decode(oldBytes, data->snapshot.encoding, before) ||
        !MadRevision::Decode(newBytes, data->snapshot.encoding, after))
    {
        frame.SetStatusText(_("Cannot decode the changed lines."));
        return;
    }
    if (command == menuPreviewChange)
    {
        wxDialog dialog(&frame, wxID_ANY, _("Preview Change"), wxDefaultPosition, wxDefaultSize,
                        wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
        auto *layout = new wxBoxSizer(wxVERTICAL);
        auto side = [&](const wxString &label, const wxString &text, const wxString &name) {
            layout->Add(new wxStaticText(&dialog, wxID_ANY, label), 0, wxALL, 6);
            auto *view = new MadEdit(&dialog, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS);
            view->SetStorePropertiesToGlobalConfig(false);
            view->SetName(name);
            view->SetEncoding("UTF-8");
            view->SetDisplayLineNumber(false);
            view->SetShowEndOfLine(true);
            view->SetReadOnlyText(text);
            layout->Add(view, 1, wxEXPAND | wxLEFT | wxRIGHT, 6);
        };
        side(MadRevision::Label(source), before, "OriginalLines");
        side(MadRevision::Label(MadRevision::Source::Buffer), after, "EditedLines");
        auto *buttons = new wxBoxSizer(wxHORIZONTAL);
        auto *restore = new wxButton(&dialog, wxID_OK, _("Revert Change"));
        restore->Enable(!edit->IsReadOnly() && !restoreRequest.Pending());
        buttons->Add(restore, 0, wxRIGHT, 6);
        auto *close = new wxButton(&dialog, wxID_CANCEL, _("Close"));
        buttons->Add(close);
        close->SetDefault();
        layout->Add(buttons, 0, wxALL | wxALIGN_RIGHT, 6);
        dialog.SetSizer(layout);
        dialog.SetSize(frame.FromDIP(wxSize(740, 460)));
        dialog.CentreOnParent();
        if (dialog.ShowModal() != wxID_OK) return;
    }
    if (comparison != data || !data->Current(g_ActiveMadEdit) || edit != g_ActiveMadEdit ||
        edit->IsReadOnly() || restoreRequest.Pending()) return;
    // A baseline may have changed while the user was reading the preview.
    // Compare exact bytes before applying the captured block to the editor.
    auto submitted = tasks.Submit(restoreRequest, 8 * 1024 * 1024,
        [data](const MadTask &task) {
            std::string now;
            auto status = data->input.Read(data->source, now, [&] { return task.Cancelled(); });
            return status == MadRevision::Result::Ok && now == data->baseline ?
                MadTaskStatus::Ok : MadTaskStatus::Failed;
        },
        [this, data, original, edited, line](MadTaskStatus result) {
            auto *editor = g_ActiveMadEdit;
            if (result != MadTaskStatus::Ok || comparison != data || !data->Current(editor) ||
                frame.Previewing() || editor->GetLineByPos(editor->GetCaretPosition()) != line)
            {
                frame.SetStatusText(_("Change is out of date. The buffer was left unchanged."));
                Edited();
                return;
            }
            auto bytes = std::string_view(data->baseline).substr(original.begin, original.end - original.begin);
            if (!editor->RestoreChange(data->snapshot.version, edited, bytes))
                frame.SetStatusText(_("Cannot revert this change."));
        }, {}, MadTaskPriority::Interactive);
    if (submitted != MadTaskStatus::Ok) frame.SetStatusText(_("Comparison busy. Try again."));
}
