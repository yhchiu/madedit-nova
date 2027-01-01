#include "MadSession.h"
#include <wx/file.h>
#include <wx/init.h>
#include <filesystem>
#include <iostream>
#include <sys/stat.h>

using Result = MadSessionResult;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " << #x << '\n'; return 1; } } while (0)

class TestStore : public MadRecoveryStore
{
public:
    using MadRecoveryStore::MadRecoveryStore;
    Result failure = Result::Ok;

    Result Publish(const wxString &pending, const wxString &target) override
    {
        return failure == Result::Ok ? MadSessionStore::Publish(pending, target) : failure;
    }
};

int main()
{
    wxInitializer init;
    CHECK(init.IsOk());
    char pattern[] = "/tmp/madedit-session-XXXXXX";
    CHECK(mkdtemp(pattern));
    struct Cleanup
    {
        const char *path;
        ~Cleanup() { std::filesystem::remove_all(path); }
    } cleanup{pattern};
    wxString root(pattern);
    const auto directory = root + "/private";
    const auto target = directory + "/tabs.bin";
    const auto pending = directory + "/tabs.new";
    const auto original = root + wxString::FromUTF8("/原稿.txt");
    {
        wxFile file(original, wxFile::write);
        CHECK(file.IsOpened() && file.Write("base", 4) == 4);
    }

    MadSession data, loaded;
    data.active = 12;
    data.tabs.resize(3);
    auto &named = data.tabs[0];
    named.document = {11, 3, original, "BIG5", {0xa4, 0xa4, 13, 10, 65, 10, 66, 13}};
    named.disk = {4, 1, 55, true};
    named.modified = true;
    named.caret = 2;
    named.newline = 1;
    named.insertNewline = 2;
    auto &first = data.tabs[1];
    first.document = {12, 7, {}, "UTF-8", {0xef, 0xbb, 0xbf, 0, 10}};
    first.bom = first.modified = true;
    first.mode = 2;
    data.tabs[2].document = {13, 0, {}, "UTF-16LE", {}};

    TestStore off(false, directory);
    CHECK(off.Save(data) == Result::Disabled && off.Load(loaded) == Result::Disabled);
    CHECK(!wxDirExists(directory));
    TestStore store(true, directory);
    CHECK(store.Load(loaded) == Result::Missing);
    CHECK(store.Save(data) == Result::Ok);
    struct stat st;
    CHECK(!stat(directory.fn_str(), &st) && !(st.st_mode & 0077));
    CHECK(!stat(target.fn_str(), &st) && !(st.st_mode & 0077));
    CHECK(store.Load(loaded) == Result::Ok && loaded.active == 12 && loaded.tabs.size() == 3);
    auto &restored = loaded.tabs[0];
    CHECK(restored.document.path == original && restored.modified && restored.document.version == 3);
    CHECK(restored.document.encoding == "BIG5" && restored.document.bytes == named.document.bytes);
    CHECK(restored.disk.valid && restored.disk.checksum == 55 && restored.disk.size == 4);
    CHECK(restored.caret == 2 && restored.newline == 1 && restored.insertNewline == 2);
    CHECK(loaded.tabs[1].document.bytes == first.document.bytes && loaded.tabs[1].mode == 2);
    CHECK(loaded.tabs[1].bom && loaded.tabs[2].document.bytes.empty() && !loaded.tabs[2].modified);
    CHECK(loaded.tabs[1].document.id != loaded.tabs[2].document.id);

    // Neither interrupted writes nor a failed final replacement publish anything.
    {
        wxFile file;
        CHECK(file.Open(pending, wxFile::write_excl, 0600) && file.Write("partial", 7) == 7);
    }
    CHECK(store.Load(loaded) == Result::Ok);
    first.document.bytes.clear();
    for (auto error : {Result::NoSpace, Result::Access, Result::IO})
    {
        store.failure = error;
        CHECK(store.Save(data) == error && !wxFileExists(pending));
        CHECK(store.Load(loaded) == Result::Ok && loaded.tabs[1].document.bytes.size() == 5);
    }
    store.failure = Result::Ok;
    first.document.id = 13;
    CHECK(store.Save(data) == Result::Corrupt);
    first.document.id = 12;
    first.document.bytes.resize(MadSession::MaxBytes);
    CHECK(store.Save(data) == Result::TooLarge);
    first.document.bytes.clear();
    first.document.path = wxString(65537, 'x');
    CHECK(store.Save(data) == Result::TooLarge);
    first.document.path.clear();
    CHECK(chmod(directory.fn_str(), 0755) == 0 && store.Save(data) == Result::Access);
    CHECK(chmod(directory.fn_str(), 0700) == 0);
    CHECK(symlink(original.fn_str(), pending.fn_str()) == 0 && store.Save(data) == Result::Access);
    CHECK(wxRemoveFile(pending));
    CHECK(store.Forget(12) == Result::Ok && store.Load(loaded) == Result::Ok);
    CHECK(loaded.active == 11 && loaded.tabs.size() == 2 && loaded.tabs.back().document.id == 13);
    CHECK(store.Forget(11) == Result::Ok);
    CHECK(symlink(original.fn_str(), pending.fn_str()) == 0 && store.Forget(13) == Result::Access);
    CHECK(store.Load(loaded) == Result::Ok && loaded.tabs.size() == 1);
    CHECK(wxRemoveFile(pending));
    {
        wxFile file;
        CHECK(file.Open(pending, wxFile::write_excl, 0600) && file.Write("interrupted", 11) == 11);
    }
    CHECK(store.Forget(13) == Result::Ok);
    CHECK(store.Load(loaded) == Result::Missing && !wxFileExists(target) && !wxFileExists(pending));

    for (int offset : {8, 40})
    {
        CHECK(store.Save(data) == Result::Ok);
        wxFile file(target, wxFile::read_write);
        CHECK(file.IsOpened() && file.Seek(offset) == offset && file.Write("X", 1) == 1 && file.Close());
        CHECK(store.Load(loaded) == (offset == 8 ? Result::Unsupported : Result::Corrupt));
        CHECK(loaded.tabs.size() == 1 && loaded.tabs.front().document.id == 13);
    }
    TestStore recovery(true, root + "/recovery");
    MadSession single, drafts;
    single.active = named.document.id;
    single.tabs.push_back(named);
    CHECK(recovery.Open(drafts) == Result::Ok && drafts.tabs.empty());
    auto active = [] { return false; };
    {
        MadRecoveryStore::Pending write;
        CHECK(recovery.Stage(single, write, 1, [] { return true; }) == Result::Disabled);
        CHECK(write.path.empty() && recovery.Commit(write) == Result::Missing);
        CHECK(recovery.Stage(single, write, 2, active) == Result::Ok);
        CHECK(recovery.Commit(write) == Result::Ok);
    }
    // A failed publish and an abandoned revision preserve the original v1 record.
    single.tabs.front().document.bytes.clear();
    single.tabs.front().caret = 0;
    {
        MadRecoveryStore::Pending write;
        CHECK(recovery.Stage(single, write, 3, active) == Result::Ok);
        recovery.failure = Result::NoSpace;
        CHECK(recovery.Commit(write) == Result::NoSpace);
    }
    {
        MadRecoveryStore::Pending write;
        CHECK(recovery.Stage(single, write, 4, active) == Result::Ok);
        write.path.clear(); // interrupted after verification
    }
    CHECK(recovery.Open(drafts) == Result::Ok && drafts.tabs.size() == 1);
    CHECK(drafts.tabs.front().document.bytes == named.document.bytes);
    CHECK(!wxFileExists(root + "/recovery/draft-4.new"));
    // Restore order must follow slot ids, not the directory listing.
    {
        MadSession extra = single;
        extra.active = extra.tabs.front().document.id = 2;
        extra.tabs.front().document.bytes = {1, 2, 3};
        MadRecoveryStore::Pending write;
        recovery.failure = Result::Ok;
        CHECK(recovery.Stage(extra, write, 5, active) == Result::Ok);
        CHECK(recovery.Commit(write) == Result::Ok);
        CHECK(recovery.Open(drafts) == Result::Ok && drafts.tabs.size() == 2);
        CHECK(drafts.tabs[0].document.id == 2 && drafts.tabs[1].document.id == 11);
        CHECK(recovery.Remove(2) == Result::Ok);
        CHECK(recovery.Open(drafts) == Result::Ok && drafts.tabs.size() == 1);
    }
    const auto path = root + "/recovery/draft-11.bin";
    {
        wxFile incompatible(path, wxFile::read_write);
        CHECK(incompatible.Seek(8) == 8 && incompatible.Write("X", 1) == 1);
    }
    CHECK(recovery.Open(drafts) == Result::Unsupported && wxFileExists(path));
    CHECK(recovery.Remove(11) == Result::Ok && !wxFileExists(path));

    wxFile file(original);
    wxString content;
    CHECK(file.ReadAll(&content) && content == "base");
}
