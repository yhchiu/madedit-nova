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
}
