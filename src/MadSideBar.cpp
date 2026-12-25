#include "MadSideBar.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include <wx/sizer.h>
#include <wx/dcmemory.h>
#include <wx/filename.h>
#include <wx/imaglist.h>
#include <wx/settings.h>
#include <wx/textctrl.h>
#include <algorithm>

extern MadEdit *g_ActiveMadEdit;

namespace
{
// Letters distinguish states even without colour. Order follows MadGit::Kind.
const char badges[] = " AMD?i!";
wxColour Colour(MadGit::Kind kind, bool dark)
{
    static const char *light[] = {"", "#177244", "#1757AB", "#A72D36", "#7A4A9C", "#6A7077", "#AB4908"};
    static const char *night[] = {"", "#6BDA98", "#80B9FA", "#FF8E92", "#D6A3F7", "#A7AAB1", "#FFBC72"};
    return wxColour((dark ? night : light)[int(kind)]);
}

struct Entry : wxTreeItemData
{
    wxString path; // Directory keys end in '/' except the empty root.
    explicit Entry(const wxString &key) : path(key) {}
};
wxString Path(wxTreeCtrl *tree, wxTreeItemId item)
{
    return static_cast<Entry *>(tree->GetItemData(item))->path;
}
}

MadSideBar::MadSideBar(MadEditFrame &owner)
    : wxPanel(&owner), frame(owner)
{
    tree = new wxTreeCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                          wxTR_DEFAULT_STYLE | wxTR_MULTIPLE);
    tree->SetName("WorkspaceTree");
    preview = new wxTextCtrl(this, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                             wxTE_READONLY | wxTE_MULTILINE | wxTE_DONTWRAP);
    preview->SetName("WorkspacePreview");
    preview->Hide();
    auto *sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(tree, 3, wxEXPAND);
    sizer->Add(preview, 2, wxEXPAND);
    SetSizer(sizer);

    tree->Bind(wxEVT_TREE_ITEM_EXPANDING, [this](wxTreeEvent &event) { Populate(event.GetItem()); });
    tree->Bind(wxEVT_TREE_ITEM_ACTIVATED, [this](wxTreeEvent &event) { Activate(event.GetItem()); });
    tree->Bind(wxEVT_TREE_SEL_CHANGED, [this](wxTreeEvent &) {
        if (!updating) delay.StartOnce(120);
    });
    tree->Bind(wxEVT_TREE_ITEM_MENU, [this](wxTreeEvent &) {
        wxMenu menu;
        FileMenu(menu);
        tree->PopupMenu(&menu);
    });
    tree->Bind(wxEVT_KEY_DOWN, &MadSideBar::Key, this);
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) { if (g_MainFrame && IsShownOnScreen()) Preview(); }, delay.GetId());
}

bool MadSideBar::Missing(const wxString &key) const
{
    return std::binary_search(deleted.begin(), deleted.end(), key);
}

void MadSideBar::Decorate(const wxString &key, wxTreeItemId item)
{
    if (key.empty()) return;
    auto kind = MadGit::Kind::Clean;
    auto path = key;
    while (!path.empty())
    {
        auto it = states.find(path);
        if (it != states.end()) { kind = it->second; break; }
        if (path.EndsWith("/")) path.RemoveLast();
        const auto slash = path.rfind('/');
        if (slash == wxString::npos) break;
        path.resize(slash + 1);
    }
    const auto image = int(kind) - 1;
    tree->SetItemImage(item, image);
    tree->SetItemImage(item, image, wxTreeItemIcon_Selected);
    tree->SetItemTextColour(item, image < 0 ? tree->GetForegroundColour() :
        Colour(kind, tree->GetBackgroundColour().GetLuminance() < 0.45));
}

void MadSideBar::SetGit(const std::vector<MadGit::Status> &reports)
{
    using namespace MadGit;
    std::map<wxString, Kind> next;
    std::vector<wxString> missing;
    const auto &workspace = frame.Workspace();
    for (const auto &status : reports)
    {
        if (status.result != Result::Ok || root.empty() || root != workspace.Identity()) continue;
        const auto base = wxString::FromUTF8(status.repo.root) + "/";
        for (const auto &[name, code] : status.entries)
        {
            auto absolute = base + wxString::FromUTF8(name);
#ifdef __WXMSW__
            absolute.Replace("/", "\\");
#endif
            auto key = workspace.Relative(absolute);
            if (key.empty()) continue;
            const auto kind = Classify(code);
            next[key] = kind;
            if (kind != Kind::Deleted || workspace.Scanning() || workspace.Status() != MadTaskStatus::Ok ||
                std::binary_search(workspace.Paths().begin(), workspace.Paths().end(), key)) continue;
            // A deleted path can be shown in the tree, but must never be
            // published as an available workspace file or a search target.
            bool hide = false;
            const auto local = workspace.Roots().front().name.empty() ? key : key.AfterFirst('/');
            for (auto &part : wxSplit(local, '/', '\0'))
                if (workspace.Exclusions().Matches(part)) { hide = true; break; }
            if (!hide) missing.push_back(key);
        }
    }
    std::sort(missing.begin(), missing.end());
    if (next == states && deleted == missing) return;
    states.swap(next);
    if (!states.empty() && !tree->GetImageList())
    {
        const int side = FromDIP(16);
        auto *images = new wxImageList(side, side, false);
        for (int i = 1; badges[i]; ++i)
        {
            wxBitmap bitmap(side, side);
            wxMemoryDC dc(bitmap);
            dc.SetBackground(wxBrush(tree->GetBackgroundColour()));
            dc.Clear();
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(Colour(Kind(i), false)));
            dc.DrawRoundedRectangle(0, 0, side, side, 3);
            dc.SetFont(tree->GetFont().Bold().Smaller());
            dc.SetTextForeground(*wxWHITE);
            const wxString letter(badges[i]);
            auto size = dc.GetTextExtent(letter);
            dc.DrawText(letter, (side - size.x) / 2, (side - size.y) / 2);
            dc.SelectObject(wxNullBitmap);
            images->Add(bitmap);
        }
        tree->AssignImageList(images);
    }
    if (deleted != missing)
    {
        deleted.swap(missing);
        UpdateFolder();
        return;
    }
    RefreshColours();
}

void MadSideBar::RefreshColours()
{
    tree->Freeze();
    for (const auto &[key, item] : nodes) Decorate(key, item);
    tree->Thaw();
}

void MadSideBar::FileMenu(wxMenu &menu)
{
    menu.Append(menuDiffFiles, _("Diff Files"))->Enable(SelectedFiles().size() == 2);
    menu.Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        event.SetEventObject(this);
        frame.ProcessWindowEvent(event);
    }, menuDiffFiles);
}

void MadSideBar::Key(wxKeyEvent &event)
{
    auto item = tree->GetFocusedItem();
    const int key = event.GetKeyCode();
    if (key == WXK_MENU || (key == WXK_F10 && event.ShiftDown()))
    {
        wxMenu menu;
        FileMenu(menu);
        tree->PopupMenu(&menu);
    }
    else if (key == WXK_ESCAPE)
    {
        delay.Stop();
        preview->Hide();
        Layout();
        if (g_ActiveMadEdit) g_ActiveMadEdit->SetFocus();
    }
    else if (item.IsOk() && (key == WXK_RETURN || key == WXK_NUMPAD_ENTER))
        Activate(item);
    else if (item.IsOk() && key == WXK_RIGHT && !tree->IsExpanded(item))
        tree->Expand(item);
    else if (item.IsOk() && key == WXK_LEFT && tree->IsExpanded(item))
        tree->Collapse(item);
    else if (key == WXK_SPACE && !event.HasAnyModifiers())
        Preview();
    else event.Skip();
}

void MadSideBar::FocusTree()
{
    tree->SetFocus();
    if (!tree->GetFocusedItem().IsOk() && tree->GetRootItem().IsOk())
        tree->SetFocusedItem(tree->GetRootItem());
}

void MadSideBar::Activate(wxTreeItemId item)
{
    if (!item.IsOk() || frame.Workspace().Scanning()) return;
    auto key = Path(tree, item);
    if (key.empty() || key.EndsWith("/"))
    {
        tree->Toggle(item);
        return;
    }
    if (Missing(key))
    {
        frame.SetStatusText(_("Deleted from the working tree"));
        return;
    }
    MadViewState target;
    target.path = frame.Workspace().Absolute(key);
    if (!frame.Navigate(target)) frame.SetStatusText(_("Cannot open the selected file."));
}

std::vector<wxString> MadSideBar::SelectedFiles() const
{
    if (frame.Workspace().Scanning()) return {};
    wxArrayTreeItemIds items;
    tree->GetSelections(items);
    std::vector<wxString> files;
    for (auto item : items)
    {
        const auto path = Path(tree, item);
        if (path.empty() || path.EndsWith("/") || Missing(path)) return {};
        files.push_back(frame.Workspace().Absolute(path));
    }
    return files;
}

void MadSideBar::Preview()
{
    delay.Stop();
    const auto files = SelectedFiles();
    if (files.size() != 1)
    {
        preview->Hide();
        Layout();
        return;
    }
    int page;
    wxString text;
    auto *editor = frame.GetEditByFileName(files.front(), page);
    std::unique_ptr<MadEdit> temporary;
    if (!editor)
    {
        temporary = frame.LoadPreview(this, files.front(), text);
        editor = temporary.get();
    }
    if (editor && editor->IsTextFile() && editor->GetEditMode() != emHexMode)
    {
        for (int i = 0; i < std::min(50, editor->GetLineCount()); ++i)
        {
            if (i) text += "\n";
            wxString line;
            if (!editor->GetLine(line, i, 256)) line += L"…";
            text += line;
        }
    }
    else if (editor) text = _("Text preview unavailable. Press Enter to open.");
    preview->ChangeValue(text);
    preview->Show();
    Layout();
}

void MadSideBar::Populate(wxTreeItemId parent)
{
    if (frame.Workspace().Scanning() || tree->GetChildrenCount(parent, false)) return;
    const auto prefix = Path(tree, parent);
    const auto &paths = frame.Workspace().Paths();
    const auto &workspace = frame.Workspace();
    if (prefix.empty() && !workspace.Roots().empty() && !workspace.Roots().front().name.empty())
    {
        for (const auto &folder : workspace.Roots())
        {
            const auto key = folder.name + "/";
            const auto &missing = workspace.Missing();
            const bool unavailable = std::find(missing.begin(), missing.end(), folder.name) != missing.end();
            const auto label = unavailable ? folder.name + _(" (unavailable)") : folder.name;
            auto node = tree->AppendItem(parent, label, -1, -1, new Entry(key));
            nodes[key] = node;
            auto it = std::lower_bound(paths.begin(), paths.end(), key);
            auto gone = std::lower_bound(deleted.begin(), deleted.end(), key);
            if ((it != paths.end() && it->StartsWith(key)) || (gone != deleted.end() && gone->StartsWith(key)))
                tree->SetItemHasChildren(node);
        }
        return;
    }
    auto it = std::lower_bound(paths.begin(), paths.end(), prefix);
    auto gone = std::lower_bound(deleted.begin(), deleted.end(), prefix);
    while (it != paths.end() || gone != deleted.end())
    {
        const auto &path = gone == deleted.end() || (it != paths.end() && *it < *gone) ? *it++ : *gone++;
        if (!path.StartsWith(prefix)) break;
        auto name = path.Mid(prefix.size());
        const auto slash = name.find('/');
        const bool dir = slash != wxString::npos;
        if (dir) name = name.Left(slash);
        const auto key = prefix + name + (dir ? "/" : "");
        if (nodes.count(key)) continue;
        auto child = tree->AppendItem(parent, name, -1, -1, new Entry(key));
        nodes[key] = child;
        if (!states.empty()) Decorate(key, child);
        if (dir) tree->SetItemHasChildren(child);
    }
}

void MadSideBar::UpdateFolder()
{
    const auto &folder = frame.Workspace();
    const bool same = root == folder.Identity();
    if (!same) { states.clear(); deleted.clear(); }
    const bool initial = !same || !tree->GetRootItem().IsOk() || !tree->ItemHasChildren(tree->GetRootItem());
    if (same && folder.Scanning()) return;
    updating = true;
    delay.Stop();
    preview->Hide();
    tree->Freeze();
    std::vector<wxString> expanded, selected;
    if (same)
        for (const auto &[key, item] : nodes)
        {
            if (tree->IsExpanded(item)) expanded.push_back(key);
            if (tree->IsSelected(item)) selected.push_back(key);
        }
    root = folder.Identity();
    tree->DeleteAllItems();
    nodes.clear();
    wxString label = root;
    if (folder.Scanning()) label = _("Scanning folder...");
    else if (folder.Status() == MadTaskStatus::Limit) label = _("Folder limit reached");
    else if (folder.Status() != MadTaskStatus::Ok) label = _("Cannot read folder");
    auto top = tree->AddRoot(label, -1, -1, new Entry(wxString()));
    nodes[{}] = top;
    if (!folder.Scanning() && (!folder.Paths().empty() || !deleted.empty() ||
        (!folder.Roots().empty() && !folder.Roots().front().name.empty())))
    {
        tree->SetItemHasChildren(top);
        if (initial) tree->Expand(top);
        for (const auto &key : expanded)
            if (nodes.count(key)) tree->Expand(nodes.at(key));
        for (const auto &key : selected)
            if (nodes.count(key)) tree->SelectItem(nodes.at(key));
        if (initial && g_ActiveMadEdit) Reveal(g_ActiveMadEdit->GetFileName());
    }
    tree->Thaw();
    Layout();
    updating = false;
}

void MadSideBar::Reveal(const wxString &path)
{
    if (path.empty() || frame.Workspace().Scanning()) return;
    auto relative = frame.Workspace().Relative(path);
    if (relative.empty()) return;
#ifdef __WXMSW__
    // Only the single file being revealed may have user-typed case.
    if (!nodes.count(relative))
        for (const auto &key : frame.Workspace().Paths())
            if (key.CmpNoCase(relative) == 0) { relative = key; break; }
#endif
    if (!tree->GetRootItem().IsOk()) return;
    tree->Expand(tree->GetRootItem());
    for (size_t i = 0; i < relative.size(); ++i)
    {
        if (relative[i] != '/') continue;
        auto it = nodes.find(relative.Left(i + 1));
        if (it == nodes.end()) return;
        tree->Expand(it->second);
    }
    auto it = nodes.find(relative);
    if (it == nodes.end()) return;
    const bool previous = updating;
    updating = true;
    delay.Stop();
    preview->Hide();
    Layout();
    tree->UnselectAll();
    tree->SelectItem(it->second);
    tree->SetFocusedItem(it->second);
    tree->EnsureVisible(it->second);
    updating = previous;
}
