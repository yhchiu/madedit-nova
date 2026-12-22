#ifndef MAD_QUICK_PANEL_H
#define MAD_QUICK_PANEL_H

#include <wx/dialog.h>
#include <wx/timer.h>
#include <vector>

bool MadQuickMatches(const wxString &candidate, const wxString &filter);

struct MadQuickItem
{
    wxString id;       // Stable and unique within this source.
    wxString title;
    wxString subtitle;
    wxString alias;    // Optional alternative spelling, e.g. an untranslated title.
};

struct MadQuickCandidates
{
    wxString filter;
    std::vector<MadQuickItem> items;
    int basenameWeight = 0;
};

class MadQuickSource
{
public:
    virtual ~MadQuickSource() = default;
    // A provider may parse the input before returning the part to match.
    virtual MadQuickCandidates Query(const wxString &input) = 0;
    virtual void Preview(const wxString &) {} // Empty id clears the preview.
    virtual bool Validate(const wxString &) { return true; }
    virtual void Confirm(const wxString &id) = 0;
    virtual void Cancel() {}
    virtual bool Pending() const { return false; }
    virtual bool RetryPreview() const { return false; }
    virtual int PollInterval() const { return 1; }
    virtual bool Changed() const { return true; }
    virtual wxString Status() const { return {}; }
};

class MadQuickList;
class wxTextCtrl;
class wxStaticText;

class MadQuickPanel : public wxDialog
{
public:
    MadQuickPanel(wxWindow *parent, const wxString &title, MadQuickSource &source);
    void Run();
    // Refresh a changing source without transferring selection to a different id.
    void RefreshItems();

private:
    MadQuickSource &m_source;
    wxTextCtrl *m_input;
    MadQuickList *m_list;
    wxStaticText *m_status;
    wxString m_confirmed;
    wxTimer m_timer{this};

    void Rebuild(bool retainSelection);
    void ShowPreview();
    void ShowStatus();
    void Accept();
    void OnChar(wxKeyEvent &event);
};

#endif
