#include "MadPaths.h"
#include <wx/init.h>
#include <wx/utils.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sys/stat.h>
#include <unistd.h>

namespace fs = std::filesystem;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " << #x << '\n'; return 1; } } while (0)

int main()
{
    wxInitializer init;
    CHECK(init.IsOk());
    char temp[] = "/tmp/madedit-paths-XXXXXX";
    CHECK(mkdtemp(temp));
    struct Cleanup
    {
        const char *path;
        ~Cleanup() { fs::remove_all(path); }
    } cleanup{temp};
    const wxString home(temp);
    const auto app = home + "/app";
    CHECK(wxSetEnv("HOME", home));
    for (auto key : {"XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME",
                     "XDG_RUNTIME_DIR", "XDG_DATA_DIRS", "XDG_CONFIG_DIRS"})
        wxUnsetEnv(key);

    MadPaths defaults(app);
    CHECK(!defaults.IsPortable());
    CHECK(defaults.ConfigFile() == home + "/.config/madedit-nova/madedit-nova.cfg");
    CHECK(defaults.DataDir() == home + "/.local/share/madedit-nova/");
    CHECK(defaults.StateDir() == home + "/.local/state/madedit-nova/");
    CHECK(defaults.CacheDir() == home + "/.cache/madedit-nova/");
    CHECK(defaults.RuntimeDir().StartsWith("/tmp/madedit-nova-"));
    CHECK(defaults.SystemDataDirs().size() == 2);

    wxSetEnv("XDG_CONFIG_HOME", "relative");
    wxSetEnv("XDG_DATA_HOME", "");
    wxSetEnv("XDG_CACHE_HOME", "~/relative");
    wxSetEnv("XDG_STATE_HOME", "./state");
    wxSetEnv("XDG_RUNTIME_DIR", "relative");
    MadPaths invalid(app);
    CHECK(invalid.ConfigDir() == defaults.ConfigDir() && invalid.DataDir() == defaults.DataDir());
    CHECK(invalid.StateDir() == defaults.StateDir() && invalid.CacheDir() == defaults.CacheDir());
    CHECK(invalid.RuntimeDir() == defaults.RuntimeDir());

    wxSetEnv("XDG_CONFIG_HOME", home + "/cfg/");
    wxSetEnv("XDG_DATA_HOME", home + "/user data");
    wxSetEnv("XDG_STATE_HOME", home + "/state");
    wxSetEnv("XDG_CACHE_HOME", home + "/cache");
    wxSetEnv("XDG_RUNTIME_DIR", home + "/run");
    wxSetEnv("XDG_CONFIG_DIRS", "relative:" + home + "/system");
    wxSetEnv("XDG_DATA_DIRS", home + "/one::relative:" + home + "/two:" + home + "/one");
    const fs::path root(temp);
    fs::create_directories(root / "system/madedit-nova");
    std::ofstream(root / "system/madedit-nova/madedit-nova.cfg") << "[MadEdit]\nHotExit=1\n";
    CHECK(mkdir((root / "run").c_str(), 0700) == 0);
    MadPaths installed(app);
    CHECK(installed.ConfigDir() == home + "/cfg/madedit-nova/");
    CHECK(installed.DataDir() == home + "/user data/madedit-nova/");
    CHECK(installed.StateDir() == home + "/state/madedit-nova/");
    CHECK(installed.CacheDir() == home + "/cache/madedit-nova/");
    CHECK(installed.RuntimeDir() == home + "/run/madedit-nova/");
    CHECK(installed.SystemConfigFile() == home + "/system/madedit-nova/madedit-nova.cfg");
    CHECK(installed.SystemDataDirs().size() == 2 && installed.SystemDataDirs()[1] == home + "/two/madedit-nova/");
    wxString error;
    CHECK(installed.Prepare(error));
    struct stat st;
    CHECK(stat(installed.RuntimeDir().fn_str(), &st) == 0 && (st.st_mode & 0777) == 0700);
    // Migrate each category independently, including when new settings exist.
    const auto current = root / "cfg/madedit-nova/madedit-nova.cfg";
    const auto syntax = root / "user data/madedit-nova/syntax";
    const auto state = root / "state/madedit-nova";
    const auto nova = root / ".madedit-nova";
    const auto old = root / ".madedit";
    const auto read = [](const fs::path &file) {
        std::ifstream stream(file);
        return std::string(std::istreambuf_iterator<char>(stream), {});
    };
    for (const auto &dir : {nova, old})
    {
        fs::create_directories(dir / "syntax");
        fs::create_directories(dir / "session");
        fs::create_directories(dir / "recovery");
    }
    fs::create_directories(syntax);
    std::ofstream(current) << "current";
    std::ofstream(nova / "madedit-nova.cfg") << "[MadEdit]\nHotExit=1\n";
    std::ofstream(old / "madedit.cfg") << "old";
    std::ofstream(nova / "syntax/personal.sch") << "nova";
    std::ofstream(old / "syntax/personal.sch") << "old";
    std::ofstream(old / "syntax/syntax_demo.syn") << "custom";
    std::ofstream(old / "syntax/extension.list") << "demo";
    std::ofstream(old / "syntax/demo.att") << "prior";
    std::ofstream(syntax / "demo.att") << "existing";
    fs::create_symlink(current, old / "syntax/link.syn");
    std::ofstream(nova / "session/tabs.bin") << "session";
    std::ofstream(nova / "session/tabs.new") << "incomplete";
    std::ofstream(nova / "recovery/draft-1.bin") << "recovery";
    std::ofstream(nova / "recovery/draft-2.new") << "unfinished";
    std::ofstream(old / "recovery/draft-3.bin") << "other generation";
    fs::create_symlink(current, nova / "recovery/draft-4.bin");
    std::ofstream(nova / "FontWidth.dat") << "old cache";
    CHECK(installed.Prepare(error));
    CHECK(read(current) == "current" && read(syntax / "demo.att") == "existing");
    CHECK(read(syntax / "personal.sch") == "nova" && read(syntax / "syntax_demo.syn") == "custom");
    CHECK(read(syntax / "extension.list") == "demo" && !fs::exists(syntax / "link.syn"));
    CHECK(read(state / "session/tabs.bin") == "session" && !fs::exists(state / "session/tabs.new"));
    CHECK(read(state / "recovery/draft-1.bin") == "recovery");
    CHECK(!fs::exists(state / "recovery/draft-2.new") && !fs::exists(state / "recovery/draft-3.bin"));
    CHECK(!fs::exists(state / "recovery/draft-4.bin") && !fs::exists(root / "cache/madedit-nova/FontWidth.dat"));
    CHECK(stat((state / "session/tabs.bin").c_str(), &st) == 0 && (st.st_mode & 0077) == 0);
    fs::remove(state / "session/tabs.bin");
    fs::remove(state / "recovery/draft-1.bin");
    fs::remove(syntax / "personal.sch");
    fs::remove(current);
    CHECK(installed.Prepare(error));
    CHECK(read(current) == "[MadEdit]\nHotExit=1\n");
    CHECK(!fs::exists(state / "session/tabs.bin") && !fs::exists(state / "recovery/draft-1.bin"));
    CHECK(!fs::exists(syntax / "personal.sch"));
    CHECK(read(nova / "session/tabs.bin") == "session" && read(nova / "recovery/draft-1.bin") == "recovery");
    CHECK(read(old / "madedit.cfg") == "old" && read(old / "syntax/demo.att") == "prior");

    // An already active state tree wins over the entire old batch.
    wxSetEnv("XDG_STATE_HOME", home + "/existing");
    fs::create_directories(root / "existing/madedit-nova/session");
    std::ofstream(root / "existing/madedit-nova/session/tabs.bin") << "newer";
    CHECK(MadPaths(app).Prepare(error));
    CHECK(read(root / "existing/madedit-nova/session/tabs.bin") == "newer");
    CHECK(!fs::exists(root / "existing/madedit-nova/recovery"));
    // Interrupt the upgrade after the session copy. Retry the missing file
    // without replacing the already committed batch or touching the original.
    wxSetEnv("XDG_STATE_HOME", home + "/retry");
    const auto retry = root / "retry/madedit-nova";
    fs::create_directories(retry);
    std::ofstream(retry / "recovery") << "block";
    CHECK(!MadPaths(app).Prepare(error));
    CHECK(read(retry / "session/tabs.bin") == "session");
    fs::remove(retry / "recovery");
    CHECK(MadPaths(app).Prepare(error));
    CHECK(read(retry / "recovery/draft-1.bin") == "recovery");

    // The earlier MadEdit location remains usable on its own.
    fs::rename(nova, root / "aside");
    wxSetEnv("XDG_STATE_HOME", home + "/earlier");
    wxSetEnv("XDG_CONFIG_HOME", home + "/early-config");
    CHECK(MadPaths(app).Prepare(error));
    CHECK(read(root / "earlier/madedit-nova/recovery/draft-3.bin") == "other generation");
    CHECK(read(root / "early-config/madedit-nova/madedit-nova.cfg") == "old");
    fs::rename(root / "aside", nova);
    wxSetEnv("XDG_CONFIG_HOME", home + "/cfg");
    wxSetEnv("XDG_STATE_HOME", home + "/state");
    CHECK(chmod((root / "run").c_str(), 0755) == 0);
    CHECK(MadPaths(app).RuntimeDir() == defaults.RuntimeDir());
    CHECK(chmod((root / "run").c_str(), 0700) == 0);
    fs::remove(root / "run/madedit-nova");
    fs::create_directory_symlink(root / "state/madedit-nova", root / "run/madedit-nova");
    CHECK(!installed.Prepare(error));

    fs::create_directory(root / "app");
    std::ofstream(root / "app/madedit-nova.portable");
    MadPaths portable(app);
    CHECK(portable.IsPortable() && portable.SystemConfigFile().empty() && portable.SystemDataDirs().empty());
    CHECK(portable.ConfigFile() == app + "/data/madedit-nova/madedit-nova.cfg");
    CHECK(portable.ConfigDir() == portable.DataDir() && portable.DataDir() == portable.StateDir());
    CHECK(portable.RuntimeDir() == portable.StateDir() && portable.CacheDir() == portable.ConfigDir() + "cache/");
    std::ofstream(root / "app/data");
    CHECK(!portable.Prepare(error));
    fs::remove(root / "app/data");
    CHECK(portable.Prepare(error) && fs::is_directory(root / "app/data/madedit-nova/cache"));
    for (const auto &name : {"madedit-nova.cfg", "syntax", "session", "recovery"})
        CHECK(!fs::exists(root / "app/data/madedit-nova" / name));
}
