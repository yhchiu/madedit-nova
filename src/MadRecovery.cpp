#include "MadRecovery.h"
#include "MadEditFrame.h"
#include "MadPaths.h"
#include "MadEdit/MadEdit.h"

extern bool g_DoNotSaveSettings;

namespace
{
constexpr int IdleMs = 2000;
constexpr long MaxDocument = 4 * 1024 * 1024;
constexpr size_t Reservation = 16 * 1024 * 1024;
using Result = MadSessionResult;
}

MadSessionResult MadRecovery::Open(MadSession &drafts)
{
    if (g_DoNotSaveSettings || !frame.Performance().Enabled(MadFeature::PeriodicRecovery))
        return Result::Disabled;
    auto candidate = std::make_shared<MadRecoveryStore>(true, MadPaths::Get().StateDir() + "recovery",
                                                       MadPaths::Get().RuntimeDir());
    auto result = candidate->Open(drafts);
    if (result != Result::Ok) return result;
    for (const auto &tab : drafts.tabs)
    {
        if (!frame.Performance().AllowsText(tab.document.bytes.size(), true, tab.mode == emHexMode, MaxDocument))
            return Result::TooLarge;
        if (MadEncoding::EncodingToName(MadEncoding::NameToEncoding(tab.document.encoding))
            != tab.document.encoding) return Result::Unsupported;
        next = std::max(next, tab.document.id);
    }
    store = candidate;
    enabled = true;
    return Result::Ok;
}

void MadRecovery::Track(MadEdit &editor, Id slot)
{
    const auto &doc = editor.Document();
    // Restoring a tab may have queued an edit. Completing a write has
    // already removed it from the queue, so don't restart the idle delay.
    if (dirty.count(doc.Id()) || writing == doc.Id()) Cancel(doc.Id());
    committed[doc.Id()] = {slot, doc.Version(), size_t(editor.GetFileSize())};
}

void MadRecovery::Configure()
{
    const bool wasEnabled = enabled;
    Disable();
    if (g_DoNotSaveSettings) return;
    if (!frame.Performance().Enabled(MadFeature::PeriodicRecovery))
    {
        if (wasEnabled) frame.m_Config->Flush();
        return;
    }
    // Persist the opt-in before relying on it for crash startup. Never replace
    // drafts from a different run when switching the feature on mid-session.
    MadSession previous;
    if (!frame.m_Config->Flush() ||
        (!store && (Open(previous) != Result::Ok || !previous.tabs.empty())))
    {
        if (!previous.tabs.empty()) store.reset();
        enabled = false;
        frame.SetStatusText(_("Crash recovery could not start. Check your profile and restart."));
        return;
    }
    enabled = true;
    for (int i = 0; i < frame.OpenedFileCount(); ++i) Changed(*frame.EditorAt(i));
}

void MadRecovery::Disable()
{
    Stop();
    dirty.clear();
    request.Cancel();
    writing = 0;
    enabled = false;
}

void MadRecovery::Cancel(Id id)
{
    dirty.erase(id);
    if (writing == id)
    {
        request.Cancel();
        writing = 0;
    }
    if (dirty.empty()) Stop();
    else if (!writing && !IsRunning()) Schedule(IdleMs);
}

bool MadRecovery::Forget(Id id)
{
    if (enabled) Cancel(id);
    auto it = committed.find(id);
    if (it == committed.end()) return true;
    if (store->Remove(it->second.slot) != Result::Ok)
    {
        wxMessageBox(_("A previous draft could not be removed."), _("Periodic crash recovery"),
                     wxOK | wxICON_WARNING, &frame);
        return false;
    }
    committed.erase(it);
    return true;
}

bool MadRecovery::Clear()
{
    while (!committed.empty())
        if (!Forget(committed.begin()->first)) return false;
    const bool resume = enabled;
    Disable();
    enabled = resume;
    return true;
}

bool MadRecovery::Eligible(MadEdit &editor) const
{
    return enabled && !g_DoNotSaveSettings && editor.IsModified() &&
           frame.Performance().AllowsText(editor.GetFileSize(), editor.IsTextFile(),
                                          editor.GetEditMode() == emHexMode, MaxDocument);
}

void MadRecovery::Changed(MadEdit &editor)
{
    const auto id = editor.Document().Id();
    if (!editor.IsModified())
    {
        if (enabled || committed.count(id)) Forget(id);
        return;
    }
    if (!enabled) return;
    if (!Eligible(editor)) { Cancel(id); return; }
    auto it = committed.find(id);
    if (it != committed.end() && it->second.version == editor.Document().Version()) return;
    if (writing == id) Cancel(id);
    dirty.insert(id);
    Schedule(IdleMs);
}

void MadRecovery::Schedule(int delay)
{
    if (enabled && !dirty.empty()) StartOnce(delay);
}

void MadRecovery::Notify()
{
    if (!enabled || dirty.empty() || writing) return;
    const Id id = *dirty.begin();
    dirty.erase(id);
    auto *editor = frame.FindDocument(id);
    if (!editor || !Eligible(*editor)) { Schedule(1); return; }

    size_t remaining = MadSession::MaxBytes;
    for (auto &entry : committed)
        if (entry.first != id) remaining -= entry.second.size;
    auto old = committed.find(id);
    auto single = std::make_shared<MadSession>();
    auto &tab = single->tabs.emplace_back();
    if ((old == committed.end() && committed.size() >= 1024) ||
        !editor->CaptureSessionTab(tab, std::min<size_t>(remaining, MaxDocument)))
    {
        frame.SetStatusText(_("This document exceeds the crash recovery budget."));
        Schedule(1);
        return;
    }
    // Restored Hot Exit drafts keep their batch IDs. New drafts use a
    // separate range so unnamed buffers can be reconciled after a crash.
    const auto restored = frame.m_Restored.find(id);
    const Id slot = old != committed.end() ? old->second.slot :
                    restored != frame.m_Restored.end() ? restored->second : ++next;
    single->active = tab.document.id = slot;
    const auto version = tab.document.version;
    auto file = std::make_shared<MadRecoveryStore::Pending>();
    const auto status = tasks.Submit(request, Reservation,
        [storage = store, single, file, token = ++sequence](const MadTask &task) {
            auto result = storage->Stage(*single, *file, token, [&] { return task.Cancelled(); });
            return result == Result::Ok ? MadTaskStatus::Ok : MadTaskStatus::Failed;
        },
        [this, file, version, id](MadTaskStatus result) {
            writing = 0;
            auto *live = frame.FindDocument(id);
            if (live && Eligible(*live) && live->Document().Version() == version)
            {
                if (result == MadTaskStatus::Ok && store->Commit(*file) == Result::Ok)
                    Track(*live, file->id);
                else frame.SetStatusText(_("Could not write the recovery draft. Check free space and permissions."));
            }
            if (!IsRunning()) Schedule(1);
        }, {}, MadTaskPriority::Background);
    if (status == MadTaskStatus::Ok) writing = id;
    else if (status == MadTaskStatus::Limit)
    {
        dirty.insert(id);
        Schedule(IdleMs);
    }
    else
    {
        frame.SetStatusText(_("Crash recovery could not start. Check your profile and restart."));
        Schedule(IdleMs);
    }
}
