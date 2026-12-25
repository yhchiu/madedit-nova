#ifndef MAD_WORKSPACE_H
#define MAD_WORKSPACE_H

#include "MadProject.h"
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

// A project key starts with its unique folder label and "/". A standalone
// folder keeps the original relative keys. Only the UI thread mutates this list.
class MadWorkspace : public wxEvtHandler
{
    MadRequest m_Request;
    MadRequest m_Watch;
    std::shared_ptr<std::atomic<bool>> m_CollectStamps;
    MadExclusions m_Exclude;
public:
    struct Stamp
    {
        uintmax_t size;
        int64_t time;
        uint64_t changed = 0;
        bool operator==(const Stamp &other) const { return size == other.size && time == other.time; }
    };
private:
    std::map<wxString, Stamp> m_Stamps;
    std::vector<MadRoot> m_Roots;
    std::vector<wxString> m_Missing;
    wxString m_Root, m_Identity;
    std::vector<wxString> m_Paths;
    uint64_t m_Version = 0;
    MadTaskStatus m_Status = MadTaskStatus::Ok;
    void Notify();
public:
    void Open(MadTaskQueue &tasks, const wxString &root, const MadExclusions &exclude, bool watch = false);
    void OpenProject(MadTaskQueue &tasks, const MadProject &project, const MadExclusions &exclude, bool watch);
    bool UnchangedSince(const wxString &key, uint64_t version) const;
    const wxString &Identity() const { return m_Identity; }
    const std::vector<MadRoot> &Roots() const { return m_Roots; }
    const std::vector<wxString> &Missing() const { return m_Missing; }
    const MadExclusions &Exclusions() const { return m_Exclude; }
    wxString Relative(const wxString &absolute) const;
    static wxString Resolve(const std::vector<MadRoot> &roots, wxString key);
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
