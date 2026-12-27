#ifndef MADEDIT_DOCUMENT_H
#define MADEDIT_DOCUMENT_H

#include <wx/filefn.h>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

using MadDocumentId = std::uint64_t;

struct MadByteChange
{
    wxFileOffset position, removed, inserted;
    bool removedWholeLines = false; // deletion leaves the following line intact
};

struct MadDocumentChange
{
    MadDocumentId id;
    std::uint64_t before, after;
    bool reset, closed;
    // Apply in order. Positions refer to the content after preceding edits.
    std::vector<MadByteChange> edits;
};

struct MadDiskBaseline
{
    std::uint64_t size = 0, modified = 0;
    std::uint32_t checksum = 0;
    bool valid = false;
    bool Matches(const wxString &path) const;
};

struct MadDocumentSnapshot
{
    MadDocumentId id;
    std::uint64_t version;
    wxString path, encoding;
    std::vector<wxByte> bytes;
};

enum class MadReadResult { Success, TooLarge, Editing };

// Owned by one editor on the UI thread. Only detached snapshots may be
// handed to workers. Observers run after the outermost edit is complete.
class MadDocument
{
public:
    using Observer = std::function<void(const MadDocumentChange &)>;
    MadDocument() = default;
    MadDocument(const MadDocument &) = delete;
    MadDocumentId Id() const { return id; }
    std::uint64_t Version() const { return version; }
    size_t Observe(Observer callback)
    {
        observers.emplace(++nextToken, std::move(callback));
        return nextToken;
    }
    void RemoveObserver(size_t token) { observers.erase(token); }

private:
    friend class MadEdit;
    inline static MadDocumentId nextId = 0;
    const MadDocumentId id = ++nextId;
    std::uint64_t version = 0;
    size_t nextToken = 0;
    std::map<size_t, Observer> observers;
    int depth = 0;
    bool reset = false;
    std::vector<MadByteChange> edits;

    void Notify(bool closed)
    {
        const auto before = version;
        if (!closed) ++version;
        MadDocumentChange event{id, before, version, reset, closed, {}};
        if (!reset) event.edits.swap(edits);
        edits.clear();
        reset = false;
        // A subscriber may disconnect while handling this notification.
        const auto callbacks = observers;
        for (const auto &entry : callbacks)
            if (observers.count(entry.first)) entry.second(event);
    }

    struct Transaction
    {
        MadDocument &document;
        explicit Transaction(MadDocument &doc) : document(doc) { ++doc.depth; }
        ~Transaction()
        {
            if (!--document.depth && (document.reset || !document.edits.empty()))
                document.Notify(false);
        }
    };
};

#endif
