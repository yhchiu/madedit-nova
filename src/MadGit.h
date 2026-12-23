#ifndef MAD_GIT_H
#define MAD_GIT_H

#include <functional>
#include <string>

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

// Run on a background worker. Never change the parent process directory.
Result Discover(const std::string &directory, Repository &repo, const Cancel &stop = {});
}
#endif
