#include "MadWorkspace.h"
#include <wx/filename.h>
#include <wx/tokenzr.h>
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
    std::map<wxString, std::pair<uintmax_t, int64_t>> stamps;
};

MadTaskStatus Scan(const MadTask &task, const fs::path &root,
                   const MadExclusions &exclude, Batch &batch, const std::atomic<bool> *watch = nullptr)
{
    size_t remaining = budget, count = 0;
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
            const size_t bytes = 256 + 16 * path.native().size();
            if (bytes > remaining || count >= 25000) return MadTaskStatus::Limit;
            remaining -= bytes;
            if (fs::is_directory(type))
            {
                dirs.push_back(path);
                continue;
            }
            auto relative = wxString::FromUTF8(path.lexically_relative(root).generic_u8string());
            if (relative.empty()) continue;
            if (!watch || *watch)
            {
                const auto size = it->file_size(ec);
                if (task.Cancelled()) return MadTaskStatus::Cancelled;
                const auto time = it->last_write_time(ec);
                batch.stamps.emplace(relative, std::make_pair(size, time.time_since_epoch().count()));
            }
            {
                wxMutexLocker lock(batch.mutex);
                batch.paths.push_back(std::move(relative));
            }
            if (++count % 256 == 0) task.Progress(count);
        }
    }
    return MadTaskStatus::Ok;
}
}

void MadWorkspace::Open(MadTaskQueue &tasks, const wxString &root, const MadExclusions &exclude, bool watch)
{
    m_Request.Cancel();
    StopWatching();
    m_CollectStamps = std::make_shared<std::atomic<bool>>(watch);
    m_Exclude = exclude;
    m_Root = root;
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
        [batch, exclude, watch = m_CollectStamps, folder = fs::u8path(root.utf8_string())](const MadTask &task) {
            return Scan(task, folder, exclude, *batch, watch.get());
        },
        [this, receive, batch](MadTaskStatus result) {
            receive();
            if (*m_CollectStamps) m_Stamps.swap(batch->stamps);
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
        [batch, exclude = m_Exclude, folder = fs::u8path(m_Root.utf8_string())](const MadTask &task) {
            auto status = Scan(task, folder, exclude, *batch);
            std::sort(batch->paths.begin(), batch->paths.end());
            return status;
        },
        [this, batch](MadTaskStatus result) {
            if (result == m_Status && m_Stamps == batch->stamps && m_Paths == batch->paths) return;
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

wxString MadWorkspace::Absolute(wxString relative) const
{
#ifdef __WXMSW__
    relative.Replace("/", "\\");
#endif
    return wxFileName::DirName(m_Root).GetPathWithSep() + relative;
}
