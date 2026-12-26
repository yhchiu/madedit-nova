#ifndef MADEDIT_RECOVERY_H
#define MADEDIT_RECOVERY_H

#include "MadSession.h"
#include "MadTasks.h"
#include <wx/timer.h>
#include <set>

class MadEditFrame;
class MadEdit;

class MadRecovery : private wxTimer
{
    using Id = MadDocumentId;
    struct Record { Id slot, version; size_t size; };
    MadEditFrame &frame;
    MadTaskQueue &tasks;
    std::shared_ptr<MadRecoveryStore> store;
    std::map<Id, Record> committed;
    std::set<Id> dirty;
    MadRequest request;
    Id writing = 0, sequence = 0, next = Id(1) << 32;
    bool enabled = false;

    bool Eligible(MadEdit &editor) const;
    void Notify() override;
    void Schedule(int delay);
    void Cancel(Id id);
public:
    MadRecovery(MadEditFrame &frame, MadTaskQueue &tasks) : frame(frame), tasks(tasks) {}
    MadSessionResult Open(MadSession &drafts);
    void Track(MadEdit &editor, Id slot);
    void Configure();
    void Disable();
    void Changed(MadEdit &editor);
    bool Forget(Id id);
    bool Clear();
    bool Pending() const { return IsRunning() || request.Pending(); }
    size_t Count() const { return committed.size(); }
};
#endif
