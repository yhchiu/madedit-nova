#include "MadSideBar.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <algorithm>

extern MadEdit *g_ActiveMadEdit;

namespace
{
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
    if (!item.IsOk()) return;
    auto key = Path(tree, item);
    if (key.empty() || key.EndsWith("/"))
    {
        tree->Toggle(item);
        return;
    }
    MadViewState target;
    target.path = frame.Workspace().Absolute(key);
    if (!frame.Navigate(target)) frame.SetStatusText(_("Cannot open the selected file."));
}

std::vector<wxString> MadSideBar::SelectedFiles() const
{
    wxArrayTreeItemIds items;
    tree->GetSelections(items);
    std::vector<wxString> files;
    for (auto item : items)
    {
        const auto path = Path(tree, item);
        if (path.empty() || path.EndsWith("/")) return {};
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
    auto it = std::lower_bound(paths.begin(), paths.end(), prefix);
    for (; it != paths.end() && it->StartsWith(prefix); ++it)
    {
        auto name = it->Mid(prefix.size());
        const auto slash = name.find('/');
        const bool dir = slash != wxString::npos;
        if (dir) name = name.Left(slash);
        const auto key = prefix + name + (dir ? "/" : "");
        if (nodes.count(key)) continue;
        auto child = tree->AppendItem(parent, name, -1, -1, new Entry(key));
        nodes[key] = child;
        if (dir) tree->SetItemHasChildren(child);
    }
}

void MadSideBar::UpdateFolder()
{
    const auto &folder = frame.Workspace();
    const bool same = root == folder.Root();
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
    root = folder.Root();
    tree->DeleteAllItems();
    nodes.clear();
    wxString label = root;
    if (folder.Scanning()) label = _("Scanning folder...");
    else if (folder.Status() == MadTaskStatus::Limit) label = _("Folder limit reached");
    else if (folder.Status() != MadTaskStatus::Ok) label = _("Cannot read folder");
    auto top = tree->AddRoot(label, -1, -1, new Entry(wxString()));
    nodes[{}] = top;
    if (!folder.Scanning() && !folder.Paths().empty())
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
    auto base = frame.Workspace().Absolute({});
#ifdef __WXMSW__
    if (!path.Lower().StartsWith(base.Lower())) return;
#else
    if (!path.StartsWith(base)) return;
#endif
    auto relative = path.Mid(base.size());
#ifdef __WXMSW__
    relative.Replace("\\", "/");
    for (const auto &name : frame.Workspace().Paths())
        if (!name.CmpNoCase(relative)) { relative = name; break; }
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
