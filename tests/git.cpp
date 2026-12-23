#include "MadGit.h"
#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << #expr << "\n"; return 1; } } while (0)

int main(int argc, char **argv)
{
    using namespace MadGit;
    CHECK(argc == 4);
    Repository repo;
    if (std::string(argv[3]) == "changes")
    {
        auto status = Inspect(argv[1]);
        CHECK(status.result == Result::Ok && status.changed == 5);
        CHECK(status.Code("versions.txt") == "MM");
        CHECK(status.Code("nested/deleted.txt") == "D ");
        CHECK(status.Code("nested/added.txt") == "A ");
        CHECK(status.Code("新 file.txt") == "??");
        CHECK(status.Code("ignored/child.txt") == "!!" && status.Code("example.log") == "!!");
        CHECK(Classify(status.Code("conflict.txt")) == Kind::Conflict);
        CHECK(Classify(status.Code("clean.txt")) == Kind::Clean);
        CHECK(Classify("AA") == Kind::Conflict && Classify("DD") == Kind::Conflict);
        CHECK(Classify(" D") == Kind::Deleted && Classify(" M") == Kind::Modified);
        return 0;
    }
    const std::string dir = std::string(argv[1]) + "/nested";
    CHECK(Discover(dir, repo) == Result::Ok && repo.root == argv[1]);
    CHECK(!repo.branch.empty());
    if (std::string(argv[3]) == "fresh")
        CHECK(!repo.detached && repo.branch == "fresh");
    else
        CHECK(repo.detached);
    CHECK(Discover(argv[2], repo) == Result::Outside && repo.root.empty());
    CHECK(Discover(dir, repo, [] { return true; }) == Result::Cancelled);
    setenv("PATH", "/nonexistent", 1);
    CHECK(Discover(dir, repo) == Result::Unavailable && repo.branch.empty());
}
