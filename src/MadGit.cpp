#include "MadGit.h"
#include "MadProcess.h"
#include <chrono>
#include <filesystem>
#include <vector>

namespace MadGit
{
namespace
{
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

// No shell, pager, optional index updates or interactive input. Bound both
// elapsed time and output so cancelling a workspace also stops its process.
Result Run(const std::string &directory, const std::vector<std::string> &command,
           std::string &output, size_t limit, const Cancel &stop)
{
    output.clear();
    if (stop && stop()) return Result::Cancelled;
    const auto deadline = Clock::now() + std::chrono::seconds(8);
    std::vector<std::string> args{"git", "--no-pager", "--no-optional-locks",
        "-c", "core.fsmonitor=false", "-c", "core.hooksPath=/dev/null", "-C", directory};
    args.insert(args.end(), command.begin(), command.end());
    output.reserve(limit);
    Result state = Result::Ok;
    auto cancelled = [&] {
        if (stop && stop()) state = Result::Cancelled;
        else if (Clock::now() >= deadline) state = Result::Failed;
        return state != Result::Ok;
    };
    const int code = MadProcess::Run(args, {}, false, cancelled, [&](const char *data, size_t count) {
        if (count > limit - output.size()) state = Result::Limit;
        else output.append(data, count);
        return state == Result::Ok;
    });
    if (state == Result::Ok && code)
        state = code == MadProcess::Unavailable ? Result::Unavailable : Result::Failed;
    if (state != Result::Ok) output.clear();
    return state;
}

Result ReadStatus(const std::string &root, std::string &bytes, const Cancel &stop, size_t limit)
{
    // Even a status query can invoke clean/process programs configured
    // by the repository. Read names only and disable those drivers for
    // this invocation, without editing any configuration or the index.
    std::string keys;
    auto result = Run(root, {"config", "--null", "--name-only", "--list"}, keys, 1024 * 1024, stop);
    if (result != Result::Ok) return result;
    std::vector<std::string> args;
    for (size_t i = 0; i < keys.size();)
    {
        const auto end = keys.find('\0', i);
        if (end == std::string::npos) return Result::Failed;
        const auto key = keys.substr(i, end - i);
        i = end + 1;
        if (key.compare(0, 7, "filter.")) continue;
        const auto field = key.rfind('.');
        const auto name = key.substr(field + 1);
        if (field < 7 || (name != "clean" && name != "process" && name != "required")) continue;
        if (args.size() >= 512) return Result::Limit;
        args.push_back("-c");
        args.push_back(key + (name == "required" ? "=false" : "="));
    }
    args.insert(args.end(), {"status", "--porcelain=v1", "-z", "--no-renames",
                             "--untracked-files=all", "--ignored=matching", "--ignore-submodules=all"});
    return Run(root, args, bytes, limit, stop);
}

void TrimLine(std::string &s)
{
    if (!s.empty() && s.back() == '\n') s.pop_back();
}
}

Result Discover(const std::string &directory, Repository &repo, const Cancel &stop)
{
    repo = {};
    if (directory.empty()) return Result::Outside;
    // Skip spawning a process for ordinary folders. A linked worktree has
    // a .git file instead of a directory. Let Git resolve it and the branch.
    auto dir = fs::u8path(directory);
    for (;;)
    {
        if (stop && stop()) return Result::Cancelled;
        std::error_code ec;
        const auto marker = dir / ".git";
        if (fs::is_regular_file(marker, ec) || fs::is_regular_file(marker / "HEAD", ec)) break;
        if (dir == dir.parent_path()) return Result::Outside;
        dir = dir.parent_path();
    }
    Repository found;
    auto state = Run(directory, {"rev-parse", "--show-toplevel"}, found.root, 65536, stop);
    if (state != Result::Ok) return state;
    TrimLine(found.root);
    state = Run(directory, {"symbolic-ref", "--quiet", "--short", "HEAD"}, found.branch, 4096, stop);
    if (state == Result::Failed)
    {
        found.detached = true;
        state = Run(directory, {"rev-parse", "--short", "HEAD"}, found.branch, 4096, stop);
    }
    if (state != Result::Ok) return state;
    TrimLine(found.branch);
    if (found.root.empty() || found.branch.empty()) return Result::Failed;
    repo = std::move(found);
    return Result::Ok;
}

Result ReadBlob(const std::string &path, Blob revision, size_t limit, std::string &bytes, const Cancel &stop)
{
    const auto name = fs::u8path(path);
    // Resolve the literal filename from its containing directory. Do not
    // invoke textconv, external diffs, smudge filters or lazy fetching.
    const std::string spec = revision == Blob::Head ? "HEAD:./" : ":0:./";
    return Run(name.parent_path().u8string(), {"--no-lazy-fetch", "cat-file", "blob",
               spec + name.filename().u8string()}, bytes, limit, stop);
}

Kind Classify(const std::string &code)
{
    if (code.empty()) return Kind::Clean;
    if (code == "??") return Kind::Untracked;
    if (code == "!!") return Kind::Ignored;
    if (code == "AA" || code == "DD" || code.find('U') != std::string::npos) return Kind::Conflict;
    if (code.find('D') != std::string::npos) return Kind::Deleted;
    if (code.find('A') != std::string::npos) return Kind::Added;
    return Kind::Modified;
}

std::string Status::Code(std::string relative) const
{
    while (!relative.empty())
    {
        auto it = entries.find(relative);
        if (it != entries.end()) return it->second;
        if (relative.back() == '/') relative.pop_back();
        const auto slash = relative.rfind('/');
        if (slash == std::string::npos) break;
        relative.resize(slash + 1);
    }
    return {};
}

static void Collect(Status &status, const Cancel &stop, size_t &remaining, size_t &entries)
{
    if (!remaining || !entries) { status.result = Result::Limit; return; }
    std::string bytes;
    status.result = ReadStatus(status.repo.root, bytes, stop, remaining);
    if (status.result == Result::Limit) remaining = 0;
    if (status.result != Result::Ok) return;
    remaining -= bytes.size();
    // -z keeps spaces, newlines and non-ASCII names intact. With renames
    // disabled each record contains exactly one path.
    for (size_t i = 0; i < bytes.size();)
    {
        const auto end = bytes.find('\0', i);
        if (stop && stop()) status.result = Result::Cancelled;
        else if (end == std::string::npos || end <= i + 3 || bytes[i + 2] != ' ') status.result = Result::Failed;
        else if (!entries) status.result = Result::Limit;
        if (status.result != Result::Ok)
        {
            status.entries.clear();
            status.changed = 0;
            break;
        }
        --entries;
        const auto code = bytes.substr(i, 2);
        if (code != "!!") ++status.changed;
        status.entries.emplace(bytes.substr(i + 3, end - i - 3), code);
        i = end + 1;
    }
}

std::vector<Status> InspectAll(const std::vector<std::string> &directories, const Cancel &stop)
{
    size_t remaining = 4 * 1024 * 1024, entries = 25000;
    std::vector<Status> reports;
    for (const auto &dir : directories)
    {
        if (stop && stop()) break;
        Status status;
        status.result = Discover(dir, status.repo, stop);
        if (status.result == Result::Ok)
        {
            bool seen = false;
            for (const auto &prev : reports)
                if (prev.repo.root == status.repo.root) { seen = true; break; }
            if (seen) continue;
            Collect(status, stop, remaining, entries);
        }
        reports.push_back(std::move(status));
        if (!remaining || !entries) break;
    }
    return reports;
}

Status Inspect(const std::string &directory, const Cancel &stop, const Status *reuse)
{
    Status status;
    status.result = Discover(directory, status.repo, stop);
    if (status.result != Result::Ok) return status;
    if (reuse && status.repo.root == reuse->repo.root) return *reuse;
    size_t remaining = 4 * 1024 * 1024, entries = 25000;
    Collect(status, stop, remaining, entries);
    return status;
}
}
