#ifndef MAD_FOLDING_H
#define MAD_FOLDING_H

#include "MadEdit/MadDocument.h"
#include "MadTasks.h"
#include <wx/timer.h>

class MadEdit;
class MadEditFrame;

// Hints belong only to the active document. Collapsed ranges belong to
// the editor and remain usable without this analysis.
class MadFolding : private wxTimer
{
    struct Analysis;
    MadEditFrame &frame;
    MadTaskQueue &tasks;
    MadRequest request;
    MadDocumentId id = 0;
    uint64_t version = 0;
    wxString syntax, encoding;
    int columns = 0;
    std::shared_ptr<const Analysis> cache;
    void Notify() override;
    bool Eligible(MadEdit *editor) const;
    bool Current(MadEdit &editor) const;
public:
    MadFolding(MadEditFrame &owner, MadTaskQueue &queue) : frame(owner), tasks(queue) {}
    void Refresh();
    void StopAnalysis();
    int EndLine(MadEdit &editor, int header) const;
    bool Pending() const { return IsRunning() || request.Pending(); }
    bool Cached() const { return bool(cache); }
    size_t ParsedLines() const;
};

#endif
