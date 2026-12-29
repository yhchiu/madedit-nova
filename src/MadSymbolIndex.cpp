#include "MadSymbolIndex.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include <boost/crc.hpp>
#include <filesystem>
#include <fstream>
#include <wx/filename.h>

namespace
{
namespace fs = std::filesystem;
constexpr size_t MiB = 1024 * 1024;
constexpr size_t cacheBudget = 32 * MiB;

bool Supported(const wxString &path)
{
    return MadSymbolIndex::LanguageFor(path) != MadSymbols::Language::Unsupported;
}

bool Read(const wxString &path, size_t limit, std::string &bytes, MadDiskBaseline &stamp, const MadTask *task = nullptr)
{
    const auto name = fs::u8path(path.utf8_string());
    std::error_code error;
    auto cancelled = [task] { return task && task->Cancelled(); };
    if (cancelled() || !fs::is_regular_file(fs::symlink_status(name, error)) || cancelled()) return false;
    const auto size = fs::file_size(name, error);
    if (error || size > limit || cancelled()) return false;
    std::ifstream stream(name, std::ios::binary);
    bytes.resize(size);
    if (cancelled() || !stream.read(bytes.data(), size) || cancelled() || stream.peek() != EOF) return false;
    boost::crc_32_type hash;
    hash.process_bytes(bytes.data(), bytes.size());
    stamp = {size, 0, hash.checksum(), true};
    return true;
}

// Use the same detector as the editor without consulting its shared
// conversion tables or touching the active tab from the worker.
wxString DiskEncoding(std::string &bytes)
{
    auto *data = reinterpret_cast<wxByte *>(bytes.data());
    const auto sample = int(std::min<size_t>(bytes.size(), 65536));
    if (!sample) return {};
    if (IsTextUTF8(data, sample)) return "UTF-8";
    if (bytes.compare(0, 4, "\xff\xfe\0\0", 4) == 0) return "UTF-32LE";
    if (bytes.compare(0, 4, "\0\0\xfe\xff", 4) == 0) return "UTF-32BE";
    if (bytes.compare(0, 2, "\xff\xfe") == 0) return "UTF-16LE";
    if (bytes.compare(0, 2, "\xfe\xff") == 0) return "UTF-16BE";
    if (bytes.find('\0') != std::string::npos) return {};
    wxFontEncoding encoding = wxFONTENCODING_DEFAULT;
    DetectEncoding(data, sample, encoding);
    switch (encoding)
    {
    case wxFONTENCODING_CP950: return "BIG5";
    case wxFONTENCODING_CP936: return "GBK";
    case wxFONTENCODING_CP932: return "SHIFT-JIS";
    default: return {};
    }
}

bool Parse(MadSymbolFile &file, std::string_view bytes, size_t &remaining)
{
    auto symbols = MadSymbols::Parse(MadSymbolIndex::LanguageFor(file.path), bytes, file.encoding.utf8_string());
    if (symbols.status != MadSymbols::Ok) return false;
    file.cost = 512 + 8 * (file.path.size() + file.relative.size());
    for (auto &symbol : symbols.entries)
    {
        file.cost += 448 + symbol.name.size() + symbol.scope.size() + symbol.context.size() +
                     symbol.enclosing.size();
        if (file.cost > remaining) return false;
        auto &table = symbol.role == MadSymbolRole::Reference ? file.references : file.definitions;
        table.push_back(std::move(symbol));
    }
    remaining -= file.cost;
    for (auto *table : {&file.definitions, &file.references})
        std::stable_sort(table->begin(), table->end(), [](const MadSymbol &a, const MadSymbol &b) {
            return a.name < b.name;
        });
    return true;
}

bool Same(const MadDiskBaseline &left, const MadDiskBaseline &right)
{
    return left.valid && right.valid && left.size == right.size && left.checksum == right.checksum;
}
}

MadSymbols::Language MadSymbolIndex::LanguageFor(const wxString &path)
{
    using Language = MadSymbols::Language;
    const auto ext = wxFileName(path).GetExt().Lower();
    if (ext == "py" || ext == "pyw" || ext == "python") return Language::Python;
    if (ext == "js" || ext == "jsx" || ext == "mjs" || ext == "cjs" ||
        ext == "ts" || ext == "tsx" || ext == "mts" || ext == "cts") return Language::JavaScript;
    static const wxString extensions = " c cc cpp cxx h hh hpp hxx ";
    return extensions.Contains(" " + ext + " ") ? Language::Cxx : Language::Unsupported;
}

long MadSymbolIndex::Limit(MadEditFrame &frame)
{
    return frame.Performance().TextLimit(MadSymbols::MaxBytes);
}

bool MadSymbolFile::Current(MadEditFrame &frame, MadEdit *preview) const
{
    int page;
    auto *editor = id ? frame.FindDocument(id) : frame.GetEditByFileName(path, page);
    if (editor && editor != preview)
        return editor->GetFileName() == path && editor->Document().Id() == id &&
               editor->Document().Version() == version &&
               editor->GetEncodingName() == encoding && editor->GetEditMode() == emTextMode;
    std::string bytes;
    MadDiskBaseline stamp;
    return !id && Read(path, MadSymbolIndex::Limit(frame), bytes, stamp) && Same(disk, stamp);
}

void MadSymbolIndex::Refresh(MadTaskQueue &tasks, MadEditFrame &frame, const wxString &saved)
{
    if (!saved.empty() && (!Supported(saved) || state == MadTaskStatus::Cancelled)) return;
    const bool single = !saved.empty() && !Pending() && state == MadTaskStatus::Ok;
    retry.Cancel();
    const auto &folder = frame.Workspace();
    request.Cancel();
    ++version;
    if (folder.Identity() != root || folder.Scanning())
    {
        disk.clear();
        tabs.clear();
        root = folder.Identity();
        indexedVersion = 0;
    }
    scanning = folder.Scanning();
    done = total = tabSkips = 0;
    state = folder.Status();
    if (scanning || root.empty()) return;
    if (!Limit(frame)) { disk.clear(); tabs.clear(); state = MadTaskStatus::Limit; return; }

    struct Batch
    {
        Files files;
        std::vector<wxString> paths;
        size_t skipped = 0;
    };
    auto batch = std::make_shared<Batch>();
    if (single)
    {
        batch->files = disk;
        batch->skipped = skipped;
        if (!batch->files.erase(saved) && batch->skipped) --batch->skipped;
        batch->paths.push_back(saved);
    }
    else
    {
        const bool delta = indexedVersion && indexedVersion != folder.Version();
        for (const auto &path : folder.Paths())
        {
            if (!Supported(path)) continue;
            if (delta && folder.UnchangedSince(path, indexedVersion))
            {
                auto old = disk.find(path);
                if (old != disk.end())
                {
                    batch->files.emplace(path, old->second);
                    continue;
                }
            }
            batch->paths.push_back(path);
        }
        for (auto it = tabs.begin(); it != tabs.end();)
        {
            if (!std::binary_search(folder.Paths().begin(), folder.Paths().end(), it->first))
                it = tabs.erase(it);
            else ++it;
        }
    }
    skipped = 0;
    total = batch->paths.size();
    if (!total)
    {
        disk.swap(batch->files);
        indexedVersion = folder.Version();
        return;
    }
    // Recheck content even when file size and timestamp are unchanged.
    // Reuse immutable records for unmodified files. Publish one whole batch.
    auto scan = [batch, previous = disk, roots = folder.Roots(), limit = Limit(frame)]
                (const MadTask &task) {
        size_t count = 0, remaining = cacheBudget;
        for (const auto &entry : batch->files) remaining -= entry.second->cost;
        for (const auto &relative : batch->paths)
        {
            if (task.Cancelled()) return MadTaskStatus::Cancelled;
            if (++count % 16 == 0) task.Progress(count);
            auto file = std::make_shared<MadSymbolFile>();
            file->relative = relative;
            file->path = MadWorkspace::Resolve(roots, relative);
            std::string bytes;
            if (!limit || !Read(file->path, limit, bytes, file->disk, &task))
            {
                ++batch->skipped;
                continue;
            }
            auto old = previous.find(relative);
            if (old != previous.end() && Same(file->disk, old->second->disk) && old->second->cost <= remaining)
            {
                batch->files[relative] = old->second;
                remaining -= old->second->cost;
            }
            else
            {
                file->encoding = DiskEncoding(bytes);
                if (Parse(*file, bytes, remaining)) batch->files[relative] = std::move(file);
                else ++batch->skipped;
            }
        }
        return MadTaskStatus::Ok;
    };
    auto result = tasks.Submit(request, 56 * MiB, std::move(scan),
        [this, batch, revision = folder.Version()](MadTaskStatus status) {
            if (status != MadTaskStatus::Ok) state = status;
            indexedVersion = status == MadTaskStatus::Ok ? revision : 0;
            disk.swap(batch->files);
            skipped = batch->skipped;
            ++version;
        }, [this](size_t count) { done = count; ++version; },
        frame.Performance().Enabled(MadFeature::BackgroundIndex) ?
            MadTaskPriority::Background : MadTaskPriority::Interactive);
    if (result != MadTaskStatus::Ok)
    {
        state = result;
        disk.clear();
        // A canceled worker still owns its reservation until the UI drains its result.
        // Retain only the latest request and rebuild from the current workspace.
        if (result == MadTaskStatus::Limit)
        {
            retry.resume = [this, &frame] { frame.RefreshSymbols(); };
            retry.StartOnce(250);
        }
    }
}

void MadSymbolIndex::Cancel()
{
    retry.Cancel();
    request.Cancel();
    disk.clear();
    tabs.clear();
    scanning = false;
    indexedVersion = 0;
    state = MadTaskStatus::Cancelled;
    ++version;
}

void MadSymbolIndex::Clear()
{
    Cancel();
    root.clear();
    done = total = skipped = tabSkips = 0;
}

wxString MadSymbolIndex::Status() const
{
    if (root.empty()) return {};
    if (Pending()) return wxString::Format(_("Indexing source files (%zu/%zu). Results incomplete."), done, total);
    if (state == MadTaskStatus::Cancelled) return _("Indexing cancelled. Refresh Folder to resume.");
    if (state != MadTaskStatus::Ok) return _("Incomplete index. Refresh Folder to retry.");
    if (skipped + tabSkips)
        return wxString::Format(_("Skipped %zu binary, unreadable or oversized files."), skipped + tabSkips);
    return {};
}

std::vector<MadSymbolHit> MadSymbolIndex::Lookup(MadEditFrame &frame, MadEdit *preview,
                                                 const std::string &name, bool references)
{
    std::vector<MadSymbolHit> hits;
    if (root.empty() || scanning) return hits;
    const auto &folder = frame.Workspace();
    const auto limit = Limit(frame);
    size_t remaining = cacheBudget;
    tabSkips = 0;
    Files opened;
    for (const auto &relative : folder.Paths())
    {
        if (!Supported(relative)) continue;
        int page;
        auto *editor = frame.GetEditByFileName(folder.Absolute(relative), page);
        MadSymbolRevision rev;
        if (editor && editor != preview)
        {
            auto old = tabs.find(relative);
            if (old != tabs.end() && old->second->Current(frame, preview) &&
                editor->GetFileSize() <= limit && old->second->cost <= remaining)
            {
                rev = old->second;
                remaining -= rev->cost;
            }
            else if (editor->GetEditMode() == emTextMode && editor->IsTextFile() && limit)
            {
                MadDocumentSnapshot snapshot;
                if (editor->ReadSnapshot(limit, snapshot) == MadReadResult::Success)
                {
                    auto file = std::make_shared<MadSymbolFile>();
                    file->path = snapshot.path;
                    file->relative = relative;
                    file->id = snapshot.id;
                    file->version = snapshot.version;
                    file->encoding = snapshot.encoding;
                    if (Parse(*file, {reinterpret_cast<const char *>(snapshot.bytes.data()), snapshot.bytes.size()},
                              remaining)) rev = std::move(file);
                }
            }
            if (!rev) { ++tabSkips; continue; }
            opened[relative] = rev;
        }
        else if (!request.Pending())
        {
            auto found = disk.find(relative);
            if (found != disk.end() && found->second->disk.size <= size_t(limit))
                rev = found->second;
        }
        if (!rev) continue;
        const auto &table = references ? rev->references : rev->definitions;
        auto it = std::lower_bound(table.begin(), table.end(), name,
            [](const MadSymbol &item, const std::string &key) { return item.name < key; });
        if (!rev->id && !name.empty() && it != table.end() && it->name == name &&
            !wxFileExists(rev->path)) continue;
        for (; it != table.end() && (name.empty() || it->name == name); ++it)
            hits.push_back({rev, &*it});
    }
    tabs.swap(opened);
    return hits;
}
