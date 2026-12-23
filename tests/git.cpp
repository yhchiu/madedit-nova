#include "MadGit.h"
#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << #expr << "\n"; return 1; } } while (0)

int main(int argc, char **argv)
{
    using namespace MadGit;
    CHECK(argc == 4);
    Repository repo;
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
