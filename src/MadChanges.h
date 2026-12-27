#ifndef MAD_CHANGES_H
#define MAD_CHANGES_H

#include "MadGit.h"
#include "MadRevision.h"
#include "MadTasks.h"
#include <wx/timer.h>

class MadEditFrame;
enum
{
    menuGitStatus = 3200,
    menuRefreshGit,
    menuIncrementalDiff,
    menuDiffDisk,
    menuDiffHead,
    menuDiffIndex,
    menuNextChange,
    menuPreviousChange,
    menuPreviewChange,
    menuRevertChange,
    menuCompareVersions
};

class MadChanges : public wxEvtHandler
{
    MadEditFrame &frame;
    MadTaskQueue &tasks;
    wxTimer poll{this}, delay{this};
    MadRequest gitRequest;
    wxString file, folder;
    bool enabled = false;
    struct Comparison;
    wxTimer diffDelay{this};
    MadRequest diffRequest;
    std::shared_ptr<Comparison> comparison;
    bool incremental = false;
    MadRevision::Source source;
    wxString lastError;
    bool CanCompare() const;
    void UpdatePoll();
    void Compare();
    void ClearDiff();
    void DiffError(const wxString &text);
    MadRequest restoreRequest;
    void ChangeAction(int command);
    bool HasChange(bool atCaret) const;
    void Scan();
    void ShowStatus(const wxString &text);
public:
    MadChanges(MadEditFrame &owner, MadTaskQueue &queue);
    void Configure(bool limitsChanged);
    void SetSource(MadRevision::Source value);
    bool Active() const
    {
        return poll.IsRunning() || delay.IsRunning() || diffDelay.IsRunning() ||
               diffRequest.Pending() || gitRequest.Pending() || restoreRequest.Pending();
    }
    void Refresh();
    void WorkspaceChanged();
    void Edited();
    void Stop();
};

#endif
