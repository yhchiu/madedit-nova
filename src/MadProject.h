#ifndef MAD_PROJECT_H
#define MAD_PROJECT_H

#include "MadSettings.h"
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
    std::string original;
    friend class MadBuild; // read preserved build sections only on user request
    bool Parse(const std::string &bytes);
public:
    struct View
    {
        wxString active;
        bool sidebar = true;
        wxString layout;
    };
    MadSettings::Values settings;
    bool SaveSettings(const MadSettings::Values &values);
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
