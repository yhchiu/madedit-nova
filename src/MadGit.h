#ifndef MAD_GIT_H
#define MAD_GIT_H

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace MadGit
{
using Cancel = std::function<bool()>;
enum class Result { Ok, Outside, Unavailable, Failed, Limit, Cancelled };

struct Repository
{
    std::string root; // Absolute UTF-8 worktree path, with forward slashes.
    std::string branch;
    bool detached = false;
};
enum class Blob { Head, Index };
Result ReadBlob(const std::string &path, Blob revision, size_t limit, std::string &bytes, const Cancel &stop);


enum class Kind { Clean, Added, Modified, Deleted, Untracked, Ignored, Conflict };
Kind Classify(const std::string &code);

struct Status
{
    Repository repo;
    Result result = Result::Outside;
    std::map<std::string, std::string> entries; // Relative path to porcelain XY.
    size_t changed = 0;
    std::string Code(std::string relative) const;
};

// Run on a background worker. Never change the parent process directory.
Result Discover(const std::string &directory, Repository &repo, const Cancel &stop = {});
// The first report belongs to the active directory. Repositories share one
// status output budget and are inspected at most once per request.
std::vector<Status> InspectAll(const std::vector<std::string> &directories, const Cancel &stop);
Status Inspect(const std::string &directory, const Cancel &stop = {}, const Status *reuse = nullptr);
}
#endif
