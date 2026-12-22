#ifndef MAD_SIDE_BAR_H
#define MAD_SIDE_BAR_H

#include <wx/panel.h>
#include <wx/timer.h>
#include <wx/treectrl.h>
#include <map>
#include <vector>

class MadEditFrame;

class MadSideBar final : public wxPanel
{
    MadEditFrame &frame;
    wxTreeCtrl *tree;
    wxTextCtrl *preview;
    wxTimer delay{this};
    wxString root;
    std::map<wxString, wxTreeItemId> nodes;
    bool updating = false;

    void Populate(wxTreeItemId parent);
    void Activate(wxTreeItemId item);
    void Preview();
    void Key(wxKeyEvent &event);
public:
    explicit MadSideBar(MadEditFrame &owner);
    void UpdateFolder();
    void Reveal(const wxString &path);
    void FocusTree();
    void FileMenu(wxMenu &menu);
    std::vector<wxString> SelectedFiles() const;
};
#endif
