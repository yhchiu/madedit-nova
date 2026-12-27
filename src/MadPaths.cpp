#include "MadPaths.h"

#include <wx/filename.h>
#include <wx/log.h>
#include <wx/stdpaths.h>
#include <wx/utils.h>
#ifdef __WXOSX__
#include <CoreFoundation/CoreFoundation.h>
#include <wx/osx/core/cfstring.h>
#elif !defined(__WXMSW__)
#include <wx/tokenzr.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstdio>
#endif

namespace
{
wxString Directory(const wxString &path)
{
    return wxFileName::DirName(path).GetPathWithSep();
}

bool Ensure(const wxString &path)
{
    auto dir = wxFileName::DirName(path);
    return dir.IsAbsolute() && (dir.DirExists() || dir.Mkdir(0700, wxPATH_MKDIR_FULL)) &&
           dir.IsDirWritable();
}

#if !defined(__WXOSX__) && !defined(__WXMSW__)
wxString XdgHome(const wxString &key, const wxString &fallback)
{
    wxString base;
    if (!wxGetEnv(key, &base) || !base.StartsWith("/"))
        base = wxFileName::GetHomeDir() + "/" + fallback;
    return Directory(base) + "madedit-nova/";
}

wxArrayString XdgDirs(const wxString &key, const wxString &fallback)
{
    wxString value;
    if (!wxGetEnv(key, &value) || value.empty()) value = fallback;
    wxArrayString dirs;
    for (const auto &base : wxStringTokenize(value, ":"))
    {
        if (!base.StartsWith("/")) continue;
        const auto dir = Directory(base) + "madedit-nova/";
        if (dirs.Index(dir) == wxNOT_FOUND) dirs.Add(dir);
    }
    return dirs;
}

bool PrivateDirectory(const wxString &path)
{
    struct stat st;
    return lstat(wxFileName::DirName(path).GetPath().fn_str(), &st) == 0 &&
           S_ISDIR(st.st_mode) && st.st_uid == geteuid() && (st.st_mode & 0777) == 0700;
}

wxString RuntimeDirectory()
{
    wxString base;
    if (wxGetEnv("XDG_RUNTIME_DIR", &base) && base.StartsWith("/") && PrivateDirectory(base))
    {
        const auto dir = Directory(base) + "madedit-nova/";
        // wxWidgets cannot bind a Unix socket whose path exceeds sun_path.
        if (dir.utf8_string().size() + 32 < sizeof(sockaddr_un::sun_path)) return dir;
    }

    std::fputs("MadEdit Nova: XDG_RUNTIME_DIR unavailable or unsuitable, using a private temporary directory.\n", stderr);
    return wxString::Format("/tmp/madedit-nova-%lu/", static_cast<unsigned long>(geteuid()));
}
#endif
}

const MadPaths &MadPaths::Get()
{
#ifdef __WXOSX__
    static const MadPaths paths(wxStandardPaths::Get().GetResourcesDir());
#else
    static const MadPaths paths(wxFileName(wxStandardPaths::Get().GetExecutablePath()).GetPath());
#endif
    return paths;
}

MadPaths::MadPaths(const wxString &resourceDir)
    : resources(Directory(resourceDir)), portable(wxFileExists(resources + "madedit-nova.portable"))
{
    if (portable)
    {
        auto root = wxFileName::DirName(resources);
#ifdef __WXOSX__
        // Leave the signed .app intact. Walk up from .app/Contents/Resources.
        if (root.GetDirCount() < 3) return;
        for (int i = 0; i < 3; ++i) root.RemoveLastDir();
#endif
        root.AppendDir("data");
        root.AppendDir("madedit-nova");
        config = data = state = runtime = root.GetPathWithSep();
        cache = config + "cache" + wxFILE_SEP_PATH;
        return;
    }

#if defined(__WXMSW__) || defined(__WXOSX__)
    const auto &paths = wxStandardPaths::Get();
    config = data = state = runtime = Directory(paths.GetUserLocalDataDir());
#ifdef __WXMSW__
    cache = config + "cache" + wxFILE_SEP_PATH;
#else
    auto bundle = CFBundleGetMainBundle();
    auto identifier = bundle ? CFBundleGetIdentifier(bundle) : nullptr;
    const wxString name = identifier ? wxCFStringRef::AsString(identifier) : wxString("madedit-nova");
    cache = Directory(paths.GetUserDir(wxStandardPaths::Dir_Cache)) + name + "/";
#endif
#else
    config = XdgHome("XDG_CONFIG_HOME", ".config");
    data = XdgHome("XDG_DATA_HOME", ".local/share");
    state = XdgHome("XDG_STATE_HOME", ".local/state");
    cache = XdgHome("XDG_CACHE_HOME", ".cache");
    runtime = RuntimeDirectory();
    for (const auto &dir : XdgDirs("XDG_CONFIG_DIRS", "/etc/xdg"))
    {
        const wxString file = dir + "madedit-nova.cfg";
        if (dir != config && wxFileExists(file) && wxIsReadable(file))
        {
            systemConfig = file;
            break;
        }
    }
    systemData = XdgDirs("XDG_DATA_DIRS", "/usr/local/share:/usr/share");
#endif
}

bool MadPaths::Prepare(wxString &error) const
{
    wxLogNull quiet;
    for (const auto &dir : {config, data, state, cache, runtime})
    {
        error = dir;
        if (!Ensure(dir)) return false;
    }
#if !defined(__WXOSX__) && !defined(__WXMSW__)
    if (!portable && !PrivateDirectory(runtime)) return false;
#endif

    if (wxFileExists(ConfigFile())) return true;
    wxArrayString previous;
#ifdef __WXMSW__
    previous.Add(resources + "MadEdit.cfg");
    if (!portable)
        previous.Add(wxFileName(wxStandardPaths::Get().GetUserLocalDataDir()).GetPathWithSep()
                     + "Programs\\MadEdit\\MadEdit.cfg");
#elif defined(__WXOSX__)
    if (!portable)
        previous.Add(wxFileName(wxStandardPaths::Get().GetUserLocalDataDir()).GetPathWithSep()
                     + "MadEdit/MadEdit.cfg");
#else
    if (!portable)
    {
        const auto home = wxFileName::GetHomeDir();
        previous.Add(home + "/.madedit-nova/madedit-nova.cfg");
        previous.Add(home + "/.madedit/madedit.cfg");
    }
#endif
    error = ConfigFile();
    for (const auto &file : previous)
        if (wxFileExists(file)) return wxCopyFile(file, ConfigFile(), false);
    return true;
}
