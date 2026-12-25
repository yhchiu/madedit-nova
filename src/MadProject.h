#ifndef MAD_PROJECT_H
#define MAD_PROJECT_H

#include <wx/string.h>
#include <vector>

class wxConfigBase;

struct MadRoot
{
    wxString name, path;
};

// A shareable definition. Private UI state and draft contents never enter SaveAs.
class MadProject
{
    wxString extra;
public:
    struct View
    {
        wxString active;
        bool sidebar = true;
    };
    wxString file, exclude;
    std::vector<MadRoot> roots;
    static MadProject Folder(const wxString &directory);
    bool Add(const wxString &directory, wxString label = {});
    bool Load(const wxString &path);
    bool SaveAs(const wxString &path) const;
    void Remember(wxConfigBase &config, const View &view) const;
    View Recall(wxConfigBase &config) const;
};
#endif
