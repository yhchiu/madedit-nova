#include "MadPaths.h"

#include <wx/dir.h>
#include <wx/file.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/stdpaths.h>
#include <wx/utils.h>
#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#else
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __WXOSX__
#include <CoreFoundation/CoreFoundation.h>
#include <wx/osx/core/cfstring.h>
#else
#include <wx/tokenzr.h>
#include <sys/un.h>
#include <cstdio>
#endif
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

namespace
{
// Work only with regular files and real folders. In particular, never follow
// a link from an old draft directory into another profile.
bool PlainPath(const wxString &path, bool directory = false)
{
#ifdef __WXMSW__
    const DWORD attr = GetFileAttributesW(path.wc_str());
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_REPARSE_POINT) &&
           bool(attr & FILE_ATTRIBUTE_DIRECTORY) == directory;
#else
    struct stat st;
    return lstat(path.fn_str(), &st) == 0 && st.st_uid == geteuid() &&
           (directory ? S_ISDIR(st.st_mode) : S_ISREG(st.st_mode));
#endif
}

// Stage in the destination directory so an interrupted copy never looks
// like a saved configuration or a committed draft. Publish without replacing
// a file even if two launches race during the first upgrade.
bool CopyMissing(const wxString &source, const wxString &target, wxString &error)
{
    error = target;
    if (wxFileName::Exists(target)) return wxFileExists(target);
    error = source;
    wxFile in(source);
    if (!in.IsOpened()) return false;
    error = target;
    wxFile out;
    const auto temp = wxFileName::CreateTempFileName(wxFileName(target).GetPathWithSep() + ".import-", &out);
    if (temp.empty()) return false;
    bool ok = true;
    char buffer[16384];
    for (;;)
    {
        auto n = in.Read(buffer, sizeof(buffer));
        if (n == 0) break;
        if (n < 0 || out.Write(buffer, size_t(n)) != size_t(n)) { ok = false; break; }
    }
    if (!out.Flush()) ok = false;
    if (!out.Close()) ok = false;
#ifdef __WXMSW__
    if (ok && MoveFileExW(temp.wc_str(), target.wc_str(), MOVEFILE_WRITE_THROUGH)) return true;
    const auto failure = GetLastError();
    ok = ok && (failure == ERROR_ALREADY_EXISTS || failure == ERROR_FILE_EXISTS);
#else
    if (ok && link(temp.fn_str(), target.fn_str()) != 0) ok = errno == EEXIST;
#endif
    wxRemoveFile(temp);
    return ok && PlainPath(target);
}

bool Mark(const wxString &file, wxString &error)
{
    error = file;
    wxFile marker;
    return (marker.Open(file, wxFile::write_excl, 0600) && marker.Close()) || PlainPath(file);
}

bool ImportSyntax(const MadPaths &paths, const wxArrayString &roots, wxString &error)
{
    const auto target = paths.DataDir() + "syntax";
    const auto done = paths.DataDir() + ".syntax-imported";
    if (wxFileExists(done)) return true;
    bool found = false;
    for (const auto &root : roots)
    {
        if (!PlainPath(wxFileName::DirName(root).GetPath(), true)) continue;
        const auto source = root + "syntax";
        if (!PlainPath(source, true)) continue;
        error = source;
        wxDir dir(source);
        if (!dir.IsOpened()) return false;
        wxString name;
        for (bool more = dir.GetFirst(&name, "", wxDIR_FILES); more; more = dir.GetNext(&name))
        {
            const auto ext = wxFileName(name).GetExt().Lower();
            if (ext != "att" && ext != "syn" && ext != "sch" && ext != "list") continue;
#ifdef __WXMSW__
            // Legacy Windows installations mixed user attributes and bundled
            // definitions. Keep using the current package's bundled files.
            if (ext != "att" && wxFileExists(paths.ResourceDir() + "syntax/" + name)) continue;
#endif
            const auto file = source + wxFILE_SEP_PATH + name;
            if (!PlainPath(file)) continue;
            error = target;
            if (!found && (!Ensure(target) || !PlainPath(target, true))) return false;
            found = true;
            if (!CopyMissing(file, target + wxFILE_SEP_PATH + name, error)) return false;
        }
    }
    return !found || Mark(done, error);
}

wxArrayString DraftFiles(const wxString &root)
{
    wxArrayString files;
    if (!PlainPath(wxFileName::DirName(root).GetPath(), true)) return files;
    if (PlainPath(root + "session", true) && PlainPath(root + "session/tabs.bin"))
        files.Add("session/tabs.bin");
    if (!PlainPath(root + "recovery", true)) return files;
    wxDir dir(root + "recovery");
    if (!dir.IsOpened()) return files;
    wxString name;
    for (bool more = dir.GetFirst(&name, "draft-*.bin", wxDIR_FILES); more; more = dir.GetNext(&name))
    {
        const auto id = name.Mid(6, name.length() - 10);
        if (!id.empty() && id.IsNumber() && PlainPath(root + "recovery/" + name))
            files.Add("recovery/" + name);
    }
    return files;
}

bool ImportDrafts(const wxString &target, const wxArrayString &roots, wxString &error)
{
    // Session and recovery IDs refer to the same documents within a profile.
    // Keep the pair together and never mix two generations of drafts.
    const auto done = target + ".drafts-imported";
    const auto pending = done + ".pending";
    if (wxFileExists(done)) return true;
    for (const auto &root : roots)
    {
        const auto files = DraftFiles(root);
        if (files.empty()) continue;
        if (!PlainPath(pending))
        {
            if (!DraftFiles(target).empty()) return Mark(done, error);
            if (!Mark(pending, error)) return false;
        }
        for (const auto &name : files)
        {
            const auto dir = wxFileName(target + name).GetPath();
            error = dir;
            if (!Ensure(dir) || !PlainPath(dir, true) ||
                !CopyMissing(root + name, target + name, error)) return false;
        }
        // Once drafts have been restored and discarded, a later launch must
        // not import the untouched originals again.
        if (!Mark(done, error)) return false;
        wxRemoveFile(pending);
        break;
    }
    return true;
}

bool ImportLegacy(const MadPaths &paths, wxString &error)
{
    wxArrayString settings, syntax, drafts;
#ifdef __WXMSW__
    settings.Add(paths.ResourceDir() + "MadEdit.cfg");
    syntax.Add(paths.ResourceDir());
    if (!paths.IsPortable())
    {
        const auto local = wxFileName(wxStandardPaths::Get().GetUserLocalDataDir()).GetPathWithSep();
        const auto program = local + "Programs\\MadEdit\\";
        settings.Add(program + "MadEdit.cfg");
        syntax.Add(program);
        drafts.Add(local + "MadEdit\\");
    }
#else
    if (paths.IsPortable()) return true;
#ifdef __WXOSX__
    const auto old = wxFileName(wxStandardPaths::Get().GetUserLocalDataDir()).GetPathWithSep() + "MadEdit/";
    settings.Add(old + "MadEdit.cfg");
    syntax.Add(old);
#else
    const auto home = wxFileName::GetHomeDir();
    const auto nova = home + "/.madedit-nova/";
    const auto old = home + "/.madedit/";
    settings.Add(nova + "madedit-nova.cfg");
    settings.Add(old + "madedit.cfg");
    syntax.Add(nova);
    syntax.Add(old);
#endif
    drafts = syntax;
#endif
    if (!wxFileExists(paths.ConfigFile()))
    {
        for (const auto &file : settings)
        {
            if (!PlainPath(wxFileName(file).GetPath(), true) || !PlainPath(file)) continue;
            if (!CopyMissing(file, paths.ConfigFile(), error)) return false;
            break;
        }
    }
    return ImportSyntax(paths, syntax, error) && ImportDrafts(paths.StateDir(), drafts, error);
}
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

    return ImportLegacy(*this, error);
}
