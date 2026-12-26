#ifndef MADEDIT_SESSION_H
#define MADEDIT_SESSION_H

#include "MadEdit/MadDocument.h"
#include <wx/snglinst.h>
#include <memory>

struct MadSessionTab
{
    MadDocumentSnapshot document{};
    MadDiskBaseline disk;
    wxFileOffset caret = 0;
    unsigned mode = 0, newline = 0, insertNewline = 0;
    bool modified = false, bom = false;
};

// IDs belong to this batch. On restart the new editors get new live IDs.
// Clean named tabs only carry metadata, never copies of their disk content.
struct MadSession
{
    static constexpr size_t MaxBytes = 64 * 1024 * 1024;
    std::vector<MadSessionTab> tabs;
    MadDocumentId active = 0;
};

enum class MadSessionResult
{
    Ok, Disabled, Missing, InUse, NoSpace, Access, IO, Corrupt, Unsupported, TooLarge
};

class MadSessionStore
{
public:
    explicit MadSessionStore(bool enabled);
    MadSessionStore(bool enabled, const wxString &directory);
    virtual ~MadSessionStore() = default;
    MadSessionResult Load(MadSession &session);
    MadSessionResult Save(const MadSession &session);
    MadSessionResult Forget(MadDocumentId id);

protected:
    virtual MadSessionResult Publish(const wxString &pending, const wxString &target);

    MadSessionResult Prepare(const wxString &name = "madedit-session.lock");
    const wxString directory;

private:
    const bool enabled;
    const wxString current, pending;
    // SingleInstance can be disabled. Only one instance owns the drafts.
    std::unique_ptr<wxSingleInstanceChecker> lock;
};

// One independently replaceable v1 batch per dirty document. The UI owns
// the directory lock and commits only a verified, still-current revision.
class MadRecoveryStore : public MadSessionStore
{
    wxString Path(MadDocumentId id) const;
public:
    using MadSessionStore::MadSessionStore;
    struct Pending
    {
        wxString path;
        MadDocumentId id = 0;
        ~Pending();
    };
    MadSessionResult Open(MadSession &drafts);
    MadSessionResult Stage(const MadSession &single, Pending &file, uint64_t request,
                           const std::function<bool()> &cancelled) const;
    MadSessionResult Commit(Pending &file);
    MadSessionResult Remove(MadDocumentId id);
};

#endif
