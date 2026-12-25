#ifndef MAD_SYMBOL_INDEX_H
#define MAD_SYMBOL_INDEX_H

#include "MadEdit/MadDocument.h"
#include "MadSymbols.h"
#include "MadWorkspace.h"
#include <wx/timer.h>

class MadEdit;
class MadEditFrame;

// An immutable file revision. Queries merge the workspace with open tab
// revisions on the UI thread, so no disk reply can replace an unsaved edit.
struct MadSymbolFile
{
    wxString path, relative, encoding;
    MadDocumentId id = 0;
    uint64_t version = 0;
    MadDiskBaseline disk;
    size_t cost = 0;
    std::vector<MadSymbol> definitions, references;
    bool Current(MadEditFrame &frame, MadEdit *preview) const;
};

using MadSymbolRevision = std::shared_ptr<const MadSymbolFile>;
struct MadSymbolHit
{
    MadSymbolRevision file;
    const MadSymbol *symbol;
};

class MadSymbolIndex
{
    friend class MadCompletion;
    using Files = std::map<wxString, MadSymbolRevision>;
    struct Retry final : wxTimer
    {
        std::function<void()> resume;
        void Notify() override
        {
            auto run = std::move(resume);
            resume = {};
            if (run) run();
        }
        void Cancel() { Stop(); resume = {}; }
    } retry;
    MadRequest request;
    wxString root;
    Files disk, tabs;
    MadTaskStatus state = MadTaskStatus::Ok;
    size_t total = 0, done = 0, skipped = 0, tabSkips = 0;
    uint64_t version = 0, indexedVersion = 0;
    bool scanning = false;

public:
    static long Limit(MadEditFrame &frame);
    static MadSymbols::Language LanguageFor(const wxString &path);
    void Refresh(MadTaskQueue &tasks, MadEditFrame &frame, const wxString &saved = {});
    void Cancel();
    void Clear();
    bool Pending() const { return scanning || request.Pending() || retry.IsRunning(); }
    uint64_t Version() const { return version; }
    wxString Status() const;
    std::vector<MadSymbolHit> Lookup(MadEditFrame &frame, MadEdit *preview,
                                     const std::string &name = {}, bool references = false);
};

#endif
