#include "MadCompare.h"
#include "MadDiff.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"

#include <algorithm>
#include <wx/sizer.h>
#include <wx/choice.h>
#include <wx/timer.h>

namespace
{
constexpr size_t inputLimit = 4 * 1024 * 1024;
constexpr size_t displayLimit = 4 * 1024 * 1024;

// Capture editor state on the UI thread. The worker sees only UTF-8 strings.
struct Source
{
    MadViewState target;
    wxString label;
    MadDiskBaseline disk;
    uint64_t version = 0;
    bool modified = false;

    bool Current(MadEditFrame &frame) const
    {
        if (target.id)
        {
            auto *editor = frame.FindDocument(target.id);
            return editor && editor->Document().Version() == version &&
                   editor->GetFileName() == target.path && editor->IsModified() == modified;
        }
        int page;
        return !frame.GetEditByFileName(target.path, page) && disk.Matches(target.path);
    }

    wxString Capture(MadEditFrame &frame, wxWindow *parent, std::string &text)
    {
        wxLogNull quiet;
        int page;
        auto *editor = target.id ? frame.FindDocument(target.id)
                                 : frame.GetEditByFileName(target.path, page);
        std::unique_ptr<MadEdit> temporary;
        const auto limit = std::min<long>({inputLimit,
            frame.m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000),
            frame.m_Config->ReadLong("/MadEdit/MaxTextFileSize", 10000000)});
        if (editor)
        {
            target.id = editor->Document().Id();
            target.path = editor->GetFileName();
            version = editor->Document().Version();
            modified = editor->IsModified();
        }
        else
        {
            if (target.id) return _("Source tab was closed.");
            const auto size = wxFileName::GetSize(target.path);
            if (size == wxInvalidSize || !wxFile::Access(target.path, wxFile::read))
                return _("Cannot read file.");
            if (limit <= 0 || size.GetValue() > size_t(limit)) return _("File too large to compare.");
            wxString error;
            temporary = frame.LoadPreview(parent, target.path, error);
            if (!temporary) return _("Cannot compare binary or unreadable files.");
            editor = temporary.get();
            disk = editor->DiskBaseline();
            if (!disk.valid) return _("Cannot read a complete copy within the memory limit.");
        }
        if (!editor->IsTextFile() || editor->GetEditMode() == emHexMode)
            return _("Cannot compare binary files or Hex views.");
        if (limit <= 0 || editor->GetFileSize() > limit) return _("File too large to compare.");
        wxString decoded;
        editor->GetText(decoded);
        if (decoded.find(wxChar(0)) != wxString::npos) return _("Cannot compare binary files.");
        text = decoded.utf8_string();
        if (!decoded.empty() && text.empty()) return _("Cannot decode text.");
        label = target.path;
        if (label.empty())
            label = wxString::Format(_("Untitled tab %llu"), static_cast<unsigned long long>(target.id));
        label += "  [" + editor->GetEncodingName() + "]  ";
        label += !target.id ? _("Disk") : modified ? _("Modified tab") : _("Open tab");
        return {};
    }
};

struct Row
{
    int left, right;
};

struct Comparison
{
    std::string a, b, text;
    std::vector<Row> rows;
    std::vector<int> changes;

    MadTaskStatus Calculate(const MadTask &task)
    {
        auto result = MadCompareLines(a, b, [&] { return task.Cancelled(); });
        if (result.status == MadDiffStatus::Limit) return MadTaskStatus::Limit;
        if (result.status == MadDiffStatus::Cancelled) return MadTaskStatus::Cancelled;
        if (result.Identical()) return MadTaskStatus::Ok;
        const char *ending[] = {"no EOL", "LF", "CR", "CRLF"};
        for (const auto &block : result.blocks)
        {
            const auto x = block.left, y = block.right;
            const bool same = block.kind == MadDiffKind::Equal;
            if (!same)
            {
                changes.push_back(int(rows.size()));
                rows.push_back({x.count ? int(x.first + 1) : 0, y.count ? int(y.first + 1) : 0});
                text += "@@ -" + std::to_string(x.first + !!x.count) + "," + std::to_string(x.count) +
                        " +" + std::to_string(y.first + !!y.count) + "," + std::to_string(y.count) + " @@\n";
            }
            for (unsigned side = 0; side < (same ? 1u : 2u); ++side)
            {
                auto range = side ? y : x;
                for (uint32_t i = 0; i < range.count; ++i)
                {
                    if (task.Cancelled()) return MadTaskStatus::Cancelled;
                    int l = i < x.count ? int(x.first + i + 1) : 0;
                    int r = i < y.count ? int(y.first + i + 1) : 0;
                    rows.push_back({l, r});
                    const auto &line = (side ? result.right : result.left)[range.first + i];
                    auto content = line.Text(side ? b : a);
                    if (rows.size() > 50000 || text.size() + content.size() + 64 > displayLimit)
                        return MadTaskStatus::Limit;
                    text += same ? ' ' : side ? '+' : '-';
                    text += side ? "\t" : std::to_string(l) + "\t";
                    text += same || side ? std::to_string(r) + "\t" : "\t";
                    text.append(content);
                    if (!same) text += std::string("  [") + ending[int(line.ending)] + "]";
                    text += '\n';
                }
            }
        }
        return MadTaskStatus::Ok;
    }
};

using Revision = MadRevision::Source;
struct VersionPair
{
    MadRevision::Input input;
    Revision side[2];
    wxString encoding;
    std::string bytes[2];
    MadRevision::Result status[2]{};

    MadTaskStatus Read(const MadTask &task)
    {
        for (int i : {0, 1})
        {
            if (side[i] == Revision::Buffer) continue;
            status[i] = input.Read(side[i], bytes[i], [&] { return task.Cancelled(); });
            if (status[i] != MadRevision::Result::Ok) break;
        }
        return MadTaskStatus::Ok;
    }

    bool Unchanged(const MadTask &task) const
    {
        for (int i : {0, 1})
        {
            if (side[i] == Revision::Buffer) continue;
            std::string now;
            if (input.Read(side[i], now, [&] { return task.Cancelled(); }) != MadRevision::Result::Ok ||
                now != bytes[i]) return false;
        }
        return true;
    }
};

class DiffDialog final : public wxDialog
{
    MadEditFrame &frame;
    MadTaskQueue &tasks;
    Source left, right;
    wxChoice *choices[2]{};
    std::shared_ptr<VersionPair> versions;
    MadRequest request;
    wxTimer watch{this};
    std::shared_ptr<Comparison> result;
    size_t change = 0;
    wxStaticText *status, *sources[2];
    MadEdit *view;
    wxButton *previous, *next, *jumpLeft, *jumpRight;

    void Message(const wxString &text)
    {
        status->SetLabelText(text);
        Layout();
    }

    void Reset()
    {
        request.Cancel();
        watch.Stop();
        result.reset();
        versions.reset();
        previous->Disable();
        next->Disable();
        jumpLeft->Disable();
        jumpRight->Disable();
        view->SetReadOnlyText({});
    }

    bool Current()
    {
        if (versions)
        {
            auto *editor = frame.FindDocument(left.target.id);
            if (editor && editor->GetFileName() == left.target.path &&
                editor->GetEncodingName() == versions->encoding && editor->GetEditMode() == emTextMode &&
                (versions->side[0] != Revision::Buffer || left.Current(frame)) &&
                (versions->side[1] != Revision::Buffer || right.Current(frame))) return true;
        }
        else if (left.Current(frame) && right.Current(frame)) return true;
        Reset();
        Message(_("Source changed. Recompare to see the current text."));
        return false;
    }

    void CheckSources()
    {
        if (!Current() || !versions || request.Pending()) return;
        tasks.Submit(request, 8 * 1024 * 1024, [pair = versions](const MadTask &task) {
            return pair->Unchanged(task) ? MadTaskStatus::Ok : MadTaskStatus::Failed;
        }, [this](MadTaskStatus status) {
            if (status == MadTaskStatus::Ok) return;
            Reset();
            Message(_("Source changed. Recompare to see the current text."));
        }, {}, MadTaskPriority::Normal);
    }

    void Move(int direction)
    {
        if (!result || result->changes.empty()) return;
        const auto size = result->changes.size();
        if (direction) change = (change + size + direction) % size;
        else change = 0;
        MadViewState location;
        location.line = result->changes[change] + 1;
        view->Visit(location);
        Message(wxString::Format(_("Difference %zu of %zu"), change + 1, size));
    }

    void Jump(bool useRight)
    {
        if (!result || result->changes.empty() || !Current()) return;
        const auto row = size_t(view->GetLineByPos(view->GetCaretPosition()));
        if (row >= result->rows.size()) return;
        auto pos = result->rows[row];
        int line = useRight ? pos.right : pos.left;
        if (!line)
        {
            Message(_("This line exists only on the other side."));
            return;
        }
        destination = (useRight ? right : left).target;
        destination.line = line;
        EndModal(wxID_OK);
    }

    void LoadVersions(const std::shared_ptr<Comparison> &data)
    {
        auto *editor = frame.FindDocument(left.target.id);
        if (!editor || editor->GetFileName() != left.target.path ||
            !editor->IsTextFile() || editor->GetEditMode() != emTextMode)
        {
            Message(_("Text source unavailable."));
            return;
        }
        auto pair = std::make_shared<VersionPair>();
        pair->encoding = editor->GetEncodingName();
        pair->input = {left.target.path.utf8_string(), pair->encoding.Upper().utf8_string(),
                       MadRevision::Limit(frame)};
        for (int i : {0, 1})
        {
            pair->side[i] = Revision(choices[i]->GetSelection());
            if (pair->side[i] == Revision::Buffer)
            {
                auto error = (i ? right : left).Capture(frame, this, i ? data->b : data->a);
                if (!error.empty()) { Message(error); return; }
            }
            sources[i]->SetLabelText(wxString(i ? "+++ " : "--- ") + MadRevision::Label(pair->side[i]) +
                "  [" + pair->encoding + "]  " + left.target.path);
        }
        if (pair->side[0] == pair->side[1]) { Message(_("Choose two different versions.")); return; }
        versions = pair;
        Message(_("Comparing..."));
        auto submitted = tasks.Submit(request, 16 * 1024 * 1024,
            [pair](const MadTask &task) { return pair->Read(task); },
            [this, pair, data](MadTaskStatus status) {
                if (status != MadTaskStatus::Ok) { Message(_("Cannot load versions.")); return; }
                if (!Current()) return;
                for (int i : {0, 1})
                {
                    if (pair->side[i] == Revision::Buffer) continue;
                    if (pair->status[i] != MadRevision::Result::Ok)
                    {
                        Message(MadRevision::Error(pair->status[i], pair->side[i]));
                        return;
                    }
                    auto bytes = std::string_view(pair->bytes[i]);
                    bytes.remove_prefix(pair->input.Bom(bytes));
                    wxString text;
                    if (!MadRevision::Decode(bytes, pair->encoding, text))
                    {
                        Message(_("Cannot decode this version in the current encoding."));
                        return;
                    }
                    (i ? data->b : data->a) = text.utf8_string();
                }
                Calculate(data);
            }, {}, MadTaskPriority::Interactive);
        if (submitted != MadTaskStatus::Ok) Message(_("Comparison busy. Try again."));
    }

    void Compare()
    {
        Reset();
        sources[0]->SetLabelText(left.target.path);
        sources[1]->SetLabelText(right.target.path);
        auto data = std::make_shared<Comparison>();
        if (choices[0]) { LoadVersions(data); return; }
        auto error = left.Capture(frame, this, data->a);
        if (error.empty()) error = right.Capture(frame, this, data->b);
        if (!error.empty()) { Message(error); return; }
        sources[0]->SetLabelText("--- " + left.label);
        sources[1]->SetLabelText("+++ " + right.label);
        Calculate(data);
    }

    void Calculate(const std::shared_ptr<Comparison> &data)
    {
        Message(_("Comparing..."));
        auto done = [this, data](MadTaskStatus state) {
            if (state != MadTaskStatus::Ok)
            {
                Message(state == MadTaskStatus::Limit ? _("Comparison limit reached.") : _("Comparison failed."));
                return;
            }
            if (!Current()) return;
            watch.Start(2000);
            if (data->changes.empty())
            {
                Message(_("The files are identical."));
                return;
            }
            result = data;
            view->SetReadOnlyText(wxString::FromUTF8(result->text));
            previous->Enable();
            next->Enable();
            jumpLeft->Enable(!versions || versions->side[0] == Revision::Buffer);
            jumpRight->Enable(!versions || versions->side[1] == Revision::Buffer);
            Move(0);
            view->SetFocus();
        };
        const auto submitted = tasks.Submit(request, 48 * 1024 * 1024,
            [data](const MadTask &task) { return data->Calculate(task); }, done, {}, MadTaskPriority::Interactive);
        if (submitted != MadTaskStatus::Ok) done(submitted);
    }

public:
    MadViewState destination;
    DiffDialog(MadEditFrame &owner, MadTaskQueue &queue, const MadViewState &a, const MadViewState &b,
               std::optional<Revision> baseline = {})
        : wxDialog(&owner, wxID_ANY, baseline ? _("Compare Versions") : _("Diff Files"), wxDefaultPosition, wxDefaultSize,
                    wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
          frame(owner), tasks(queue)
    {
        left.target = a;
        right.target = b;
        auto *layout = new wxBoxSizer(wxVERTICAL);
        auto *buttons = new wxBoxSizer(wxHORIZONTAL);
        const int gap = FromDIP(6);
        if (baseline)
        {
            auto *row = new wxBoxSizer(wxHORIZONTAL);
            for (int i : {0, 1})
            {
                row->Add(new wxStaticText(this, wxID_ANY, i ? _("Right") : _("Left")),
                         0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, gap);
                choices[i] = new wxChoice(this, wxID_ANY);
                choices[i]->SetName(i ? "RightVersion" : "LeftVersion");
                for (auto source : {Revision::Disk, Revision::Head, Revision::Index, Revision::Buffer})
                    choices[i]->Append(MadRevision::Label(source));
                choices[i]->SetSelection(int(i ? Revision::Buffer : *baseline));
                choices[i]->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) { Compare(); });
                row->Add(choices[i], 1, wxRIGHT, gap);
            }
            layout->Add(row, 0, wxEXPAND | wxTOP, gap);
        }
        for (auto &source : sources)
        {
            source = new wxStaticText(this, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                                      wxST_ELLIPSIZE_MIDDLE | wxST_NO_AUTORESIZE);
            layout->Add(source, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, gap);
        }
        view = new MadEdit(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS);
        view->SetName("DiffView");
        view->SetStorePropertiesToGlobalConfig(false);
        view->SetEncoding("UTF-8");
        view->SetSyntax("diff/patch");
        view->SetReadOnly(true);
        view->SetDisplayLineNumber(false);
        view->SetShowEndOfLine(false);
        layout->Add(view, 1, wxEXPAND | wxALL, gap);
        status = new wxStaticText(this, wxID_ANY, {});
        status->SetName("DiffStatus");
        layout->Add(status, 0, wxEXPAND | wxLEFT | wxRIGHT, gap);
        auto button = [&](const wxString &label, auto action) {
            auto *control = new wxButton(this, wxID_ANY, label);
            buttons->Add(control, 0, wxRIGHT, gap);
            control->Bind(wxEVT_BUTTON, [action](wxCommandEvent &) { action(); });
            return control;
        };
        previous = button(_("Previous"), [this] { Move(-1); });
        next = button(_("Next"), [this] { Move(1); });
        jumpLeft = button(_("Go to Left"), [this] { Jump(false); });
        jumpRight = button(_("Go to Right"), [this] { Jump(true); });
        button(_("Recompare"), [this] { Compare(); });
        buttons->AddStretchSpacer();
        buttons->Add(new wxButton(this, wxID_CANCEL, _("Close")));
        layout->Add(buttons, 0, wxEXPAND | wxALL, gap);
        SetSizer(layout);
        SetMinSize(layout->GetMinSize());
        SetSize(FromDIP(wxSize(880, 560)));
        CentreOnParent();
        Bind(wxEVT_TIMER, [this](wxTimerEvent &) { CheckSources(); }, watch.GetId());
        Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent &event) {
            if (event.GetKeyCode() == WXK_ESCAPE) EndModal(wxID_CANCEL);
            else if (event.GetKeyCode() == WXK_F7) Move(event.ShiftDown() ? -1 : 1);
            else event.Skip();
        });
        Compare();
    }
};
}

void MadCompareFiles(MadEditFrame &frame, MadTaskQueue &tasks,
                     const MadViewState &left, const MadViewState &right)
{
    DiffDialog dialog(frame, tasks, left, right);
    if (dialog.ShowModal() == wxID_OK && !frame.Navigate(dialog.destination))
        frame.SetStatusText(_("The comparison source is no longer available."));
}

void MadCompareVersions(MadEditFrame &frame, MadTaskQueue &tasks,
                        const MadViewState &target, MadRevision::Source baseline)
{
    DiffDialog dialog(frame, tasks, target, target, baseline);
    if (dialog.ShowModal() == wxID_OK && !frame.Navigate(dialog.destination))
        frame.SetStatusText(_("The comparison source is no longer available."));
}
