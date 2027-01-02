#include "MadWorkspace.h"
#include <wx/filename.h>
#include <wx/tokenzr.h>
#include <set>
#include <filesystem>
#include <algorithm>
#ifdef __WXMSW__
#include <windows.h>
#endif

wxDEFINE_EVENT(wxEVT_MAD_WORKSPACE, wxCommandEvent);

MadExclusions::MadExclusions(const wxString &patterns)
{
    wxStringTokenizer tokens(patterns, " \t;");
    while (tokens.HasMoreTokens())
    {
        auto pattern = tokens.GetNextToken();
#ifdef __WXMSW__
        pattern.MakeLower();
#endif
        m_Patterns.push_back(pattern);
    }
}

bool MadExclusions::Matches(wxString name) const
{
#ifdef __WXMSW__
    name.MakeLower();
#endif
    for (const auto &pattern : m_Patterns)
        if (name.Matches(pattern)) return true;
    return false;
}

namespace
{
namespace fs = std::filesystem;
constexpr size_t budget = 16 * 1024 * 1024;

struct Batch
{
    wxMutex mutex;
    std::vector<wxString> paths;
    std::map<wxString, MadWorkspace::Stamp> stamps;
    std::vector<wxString> missing;
};

wxString PathKey(wxString path)
{
#ifdef __WXMSW__
    path.MakeLower();
#endif
    return path;
}

struct ScanState
{
    size_t remaining = budget, count = 0;
    std::set<wxString> directories;
};

MadTaskStatus ScanRoot(const MadTask &task, const fs::path &root, const wxString &prefix,
                       const MadExclusions &exclude, Batch &batch, const std::atomic<bool> *watch,
                       ScanState &state)
{
    auto &remaining = state.remaining;
    auto &count = state.count;
    std::vector<fs::path> dirs{root};
    while (!dirs.empty())
    {
        if (task.Cancelled()) return MadTaskStatus::Cancelled;
        const auto dir = std::move(dirs.back());
        dirs.pop_back();
        std::error_code error;
        fs::directory_iterator it(dir, error);
        if (error && dir == root) return MadTaskStatus::Failed;
        for (; !error && it != fs::directory_iterator(); it.increment(error))
        {
            if (task.Cancelled()) return MadTaskStatus::Cancelled;
            const auto &path = it->path();
#ifdef __WXMSW__
            // Also skip junctions, which may not be reported as symlinks.
            if (GetFileAttributesW(path.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) continue;
#endif
            std::error_code ec;
            const auto type = it->symlink_status(ec);
            if (ec || (!fs::is_directory(type) && !fs::is_regular_file(type))) continue;
            const auto name = wxString::FromUTF8(path.filename().u8string());
            if (name.empty() || exclude.Matches(name)) continue;
            if (fs::is_directory(type) && state.directories.size() > 1 &&
                state.directories.count(PathKey(wxString::FromUTF8(path.u8string())))) continue;
            const size_t bytes = 256 + 16 * (path.native().size() + prefix.size());
            if (bytes > remaining || count >= 25000) return MadTaskStatus::Limit;
            remaining -= bytes;
            if (fs::is_directory(type))
            {
                dirs.push_back(path);
                continue;
            }
            auto relative = wxString::FromUTF8(path.lexically_relative(root).generic_u8string());
            if (relative.empty()) continue;
            if (!prefix.empty()) relative.Prepend(prefix);
            if (!watch || *watch)
            {
                const auto size = it->file_size(ec);
                if (task.Cancelled()) return MadTaskStatus::Cancelled;
                const auto time = it->last_write_time(ec);
                // macOS file times use a 128-bit count, which cannot be narrowed in a brace initializer.
                batch.stamps.emplace(relative, MadWorkspace::Stamp{size, int64_t(time.time_since_epoch().count())});
            }
            {
                wxMutexLocker lock(batch.mutex);
                batch.paths.push_back(std::move(relative));
            }
            if (++count % 256 == 0) task.Progress(count);
            if (task.Cancelled()) return MadTaskStatus::Cancelled;
        }
    }
    return MadTaskStatus::Ok;
}

MadTaskStatus Scan(const MadTask &task, const std::vector<MadRoot> &roots, const MadExclusions &exclude,
                   Batch &batch, const std::atomic<bool> *watch = nullptr)
{
    ScanState state;
    for (const auto &root : roots) state.directories.insert(PathKey(root.path));
    for (const auto &root : roots)
    {
        if (task.Cancelled()) return MadTaskStatus::Cancelled;
        const auto prefix = root.name.empty() ? wxString() : root.name + "/";
        auto status = ScanRoot(task, fs::u8path(root.path.utf8_string()), prefix, exclude, batch, watch, state);
        if (status == MadTaskStatus::Failed) batch.missing.push_back(root.name);
        else if (status != MadTaskStatus::Ok) return status;
    }
    return batch.missing.size() == roots.size() ? MadTaskStatus::Failed : MadTaskStatus::Ok;
}
}

void MadWorkspace::Open(MadTaskQueue &tasks, const wxString &root, const MadExclusions &exclude, bool watch)
{
    OpenProject(tasks, MadProject::Folder(root), exclude, watch);
}

void MadWorkspace::OpenProject(MadTaskQueue &tasks, const MadProject &project,
                               const MadExclusions &exclude, bool watch)
{
    if (project.roots.empty()) return;
    m_Request.Cancel();
    StopWatching();
    m_CollectStamps = std::make_shared<std::atomic<bool>>(watch);
    m_Exclude = exclude;
    m_Roots = project.roots;
    m_Root = m_Roots.front().path;
    m_Identity = project.file.empty() ? m_Root : project.file;
    m_Missing.clear();
    m_Paths.clear();
    auto batch = std::make_shared<Batch>();
    auto receive = [this, batch] {
        std::vector<wxString> paths;
        {
            wxMutexLocker lock(batch->mutex);
            paths.swap(batch->paths);
        }
        for (auto &path : paths) m_Paths.push_back(std::move(path));
    };
    m_Status = tasks.Submit(m_Request, budget,
        [batch, exclude, watch = m_CollectStamps, folder = m_Roots](const MadTask &task) {
            return Scan(task, folder, exclude, *batch, watch.get());
        },
        [this, receive, batch](MadTaskStatus result) {
            receive();
            if (*m_CollectStamps)
            {
                m_Stamps.swap(batch->stamps);
                for (auto &item : m_Stamps) item.second.changed = m_Version + 1;
            }
            m_Missing.swap(batch->missing);
            m_CollectStamps.reset();
            m_Status = result;
            std::sort(m_Paths.begin(), m_Paths.end());
            Notify();
        },
        [this, receive](size_t) { receive(); Notify(); }, MadTaskPriority::Interactive);
    Notify();
}

void MadWorkspace::Poll(MadTaskQueue &tasks)
{
    if (m_Root.empty() || Scanning() || m_Watch.Pending()) return;
    auto batch = std::make_shared<Batch>();
    // Keep the last complete list available throughout a background scan.
    // Open() invalidates even results already queued for the previous root.
    tasks.Submit(m_Watch, budget,
        [batch, exclude = m_Exclude, folder = m_Roots](const MadTask &task) {
            auto status = Scan(task, folder, exclude, *batch);
            std::sort(batch->paths.begin(), batch->paths.end());
            return status;
        },
        [this, batch](MadTaskStatus result) {
            if (result == m_Status && m_Stamps == batch->stamps && m_Paths == batch->paths &&
                m_Missing == batch->missing) return;
            for (auto &[key, stamp] : batch->stamps)
            {
                auto old = m_Stamps.find(key);
                stamp.changed = old != m_Stamps.end() && old->second == stamp ?
                                old->second.changed : m_Version + 1;
            }
            m_Missing.swap(batch->missing);
            m_Status = result;
            m_Stamps.swap(batch->stamps);
            m_Paths.swap(batch->paths);
            Notify();
        }, {}, MadTaskPriority::Background);
}

void MadWorkspace::Notify()
{
    ++m_Version;
    wxCommandEvent event(wxEVT_MAD_WORKSPACE);
    event.SetEventObject(this);
    ProcessEvent(event);
}

bool MadWorkspace::UnchangedSince(const wxString &key, uint64_t version) const
{
    auto it = m_Stamps.find(key);
    return it != m_Stamps.end() && it->second.changed <= version;
}

wxString MadWorkspace::Resolve(const std::vector<MadRoot> &roots, wxString key)
{
    if (roots.empty()) return {};
    const wxString name = roots.front().name.empty() ? wxString() : key.BeforeFirst('/');
    for (const auto &root : roots)
    {
        if (root.name != name) continue;
        if (!name.empty()) key = key.Mid(name.size() + 1);
#ifdef __WXMSW__
        key.Replace("/", "\\");
#endif
        return wxFileName::DirName(root.path).GetPathWithSep() + key;
    }
    return {};
}

wxString MadWorkspace::Absolute(wxString relative) const
{
    return Resolve(m_Roots, std::move(relative));
}

wxString MadWorkspace::Relative(const wxString &absolute) const
{
    const auto path = PathKey(absolute);
    size_t length = 0;
    wxString prefix;
    for (const auto &root : m_Roots)
    {
        const auto &base = root.path;
        if (base.empty() || base.size() < length || path.size() <= base.size() ||
            !path.StartsWith(PathKey(base))) continue;
        auto end = base.size();
        if (base.Last() != wxFILE_SEP_PATH)
        {
            if (path[end] != wxFILE_SEP_PATH) continue;
            ++end;
        }
        prefix = root.name.empty() ? wxString() : root.name + "/";
        length = end;
    }
    if (!length || absolute.size() <= length) return {};
    auto key = prefix + absolute.Mid(length);
#ifdef __WXMSW__
    key.Replace("\\", "/");
#endif
    return key;
}
