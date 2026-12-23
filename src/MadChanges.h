#ifndef MAD_CHANGES_H
#define MAD_CHANGES_H

#include "MadGit.h"
#include "MadTasks.h"
#include <wx/timer.h>

class MadEditFrame;
enum
{
    menuGitStatus = 3200,
    menuRefreshGit
};

class MadChanges : public wxEvtHandler
{
    MadEditFrame &frame;
    MadTaskQueue &tasks;
    wxTimer poll{this}, delay{this};
    MadRequest gitRequest;
    wxString file, folder;
    bool enabled;
    void Scan();
    void ShowStatus(const wxString &text);
public:
    MadChanges(MadEditFrame &owner, MadTaskQueue &queue);
    void Refresh();
    void Stop();
};

#endif
