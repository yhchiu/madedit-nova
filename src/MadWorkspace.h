#ifndef MAD_WORKSPACE_H
#define MAD_WORKSPACE_H

#include "MadTasks.h"
#include <map>

class MadExclusions
{
    std::vector<wxString> m_Patterns;
public:
    explicit MadExclusions(const wxString &patterns = {});
    bool Empty() const { return m_Patterns.empty(); }
    bool Matches(wxString name) const;
};

wxDECLARE_EVENT(wxEVT_MAD_WORKSPACE, wxCommandEvent);

// Subscribers can take an immutable copy on the UI thread. Paths are relative
// to Root() and use '/' even on Windows. Every Open invalidates the old list.
class MadWorkspace : public wxEvtHandler
{
    MadRequest m_Request;
    MadRequest m_Watch;
    std::shared_ptr<std::atomic<bool>> m_CollectStamps;
    MadExclusions m_Exclude;
    std::map<wxString, std::pair<uintmax_t, int64_t>> m_Stamps;
    wxString m_Root;
    std::vector<wxString> m_Paths;
    uint64_t m_Version = 0;
    MadTaskStatus m_Status = MadTaskStatus::Ok;
    void Notify();
public:
    void Open(MadTaskQueue &tasks, const wxString &root, const MadExclusions &exclude, bool watch = false);
    void Poll(MadTaskQueue &tasks);
    void StopWatching()
    {
        m_Watch.Cancel();
        if (m_CollectStamps) *m_CollectStamps = false;
        m_Stamps.clear();
    }
    const wxString &Root() const { return m_Root; }
    const std::vector<wxString> &Paths() const { return m_Paths; }
    wxString Absolute(wxString relative) const;
    bool Scanning() const { return m_Request.Pending(); }
    uint64_t Version() const { return m_Version; }
    MadTaskStatus Status() const { return m_Status; }
};

#endif
