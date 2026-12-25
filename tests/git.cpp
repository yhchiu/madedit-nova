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
        auto reports = InspectAll({argv[1], std::string(argv[1]) + "/nested", argv[1]}, {});
        CHECK(reports.size() == 1 && reports.front().entries == status.entries);
        CHECK(InspectAll({argv[1]}, [] { return true; }).empty());
        CHECK(status.Code("versions.txt") == "MM");
        CHECK(status.Code("nested/deleted.txt") == "D ");
        CHECK(status.Code("nested/added.txt") == "A ");
        CHECK(status.Code("新 file.txt") == "??");
        CHECK(status.Code("ignored/child.txt") == "!!" && status.Code("example.log") == "!!");
        CHECK(Classify(status.Code("conflict.txt")) == Kind::Conflict);
        CHECK(Classify(status.Code("clean.txt")) == Kind::Clean);
        CHECK(Classify("AA") == Kind::Conflict && Classify("DD") == Kind::Conflict);
        CHECK(Classify(" D") == Kind::Deleted && Classify(" M") == Kind::Modified);
        std::string bytes;
        const auto path = std::string(argv[1]) + "/versions.txt";
        CHECK(ReadBlob(path, Blob::Head, 64, bytes, {}) == Result::Ok && bytes == "before\nsame\n");
        CHECK(ReadBlob(path, Blob::Index, 64, bytes, {}) == Result::Ok && bytes == "index\nsame\n");
        CHECK(ReadBlob(path, Blob::Index, 2, bytes, {}) == Result::Limit && bytes.empty());
        CHECK(ReadBlob(std::string(argv[1]) + "/新 file.txt", Blob::Head, 64, bytes, {}) == Result::Failed);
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
