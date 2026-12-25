#include "MadProject.h"
#include <wx/confbase.h>
#include <wx/file.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <algorithm>

namespace
{
constexpr size_t MaxSize = 256 * 1024;
constexpr size_t MaxRoots = 64;
constexpr int History = 12;

wxString Clean(wxString text) { return text.Trim().Trim(false); }

bool Same(const wxString &a, const wxString &b)
{
#ifdef __WXMSW__
    return a.CmpNoCase(b) == 0;
#else
    return a == b;
#endif
}

wxString ViewKey(int slot)
{
    return wxString::Format("/ProjectViews/%d/", slot);
}

wxString Absolute(const wxString &file)
{
    wxFileName path(file);
    if (!path.Normalize(wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE)) return {};
    return path.GetFullPath();
}
}

MadProject MadProject::Folder(const wxString &directory)
{
    MadProject project;
    auto folder = wxFileName::DirName(directory);
    folder.Normalize(wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE);
    project.roots.push_back({{}, folder.GetPath()});
    return project;
}

bool MadProject::Add(const wxString &directory, wxString label)
{
    if (directory.empty() || directory.find_first_of("\r\n") != wxString::npos ||
        roots.size() >= MaxRoots) return false;
    auto folder = wxFileName::DirName(directory);
    if (!folder.Normalize(wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE, wxFileName(file).GetPath())) return false;
    const auto path = folder.GetPath();
    auto used = [&](const wxString &name) {
        return std::any_of(roots.begin(), roots.end(), [&](const auto &r) { return Same(r.name, name); });
    };
    if (label.empty())
    {
        auto base = folder.GetDirCount() ? folder.GetDirs().Last() : wxString("root");
        if (base.find_first_of("=[]#;\\/") != wxString::npos || Clean(base) != base) base = "root";
        label = base;
        for (int n = 2; used(label); ++n) label = base + wxString::Format("-%d", n);
    }
    if (label == "." || label == ".." || label.find_first_of("=[]#;\\/\r\n") != wxString::npos ||
        used(label)) return false;
    for (const auto &root : roots) if (Same(root.path, path)) return false;
    roots.push_back({label, path});
    return true;
}

bool MadProject::Load(const wxString &path)
{
    wxLogNull quiet;
    MadProject next;
    next.file = Absolute(path);
    if (next.file.empty() || !wxFileExists(next.file)) return false;
    wxFile input(next.file);
    if (!input.IsOpened()) return false;
    const auto length = input.Length();
    if (length <= 0 || length > wxFileOffset(MaxSize)) return false;
    std::string bytes(size_t(length), '\0');
    if (input.Read(bytes.data(), bytes.size()) != ssize_t(bytes.size()) ||
        bytes.find('\0') != std::string::npos) return false;
    auto text = wxString::FromUTF8(bytes);
    if (text.empty()) return false;
    if (text[0] == wxUniChar(0xfeff)) text.erase(0, 1);
    wxString section;
    for (const auto &line : wxSplit(text, '\n', '\0'))
    {
        auto value = Clean(line);
        if (value.StartsWith("[") && value.EndsWith("]"))
        {
            section = value;
            if (section == "[Folders]") continue;
        }
        else if (section == "[Folders]" && !value.empty() &&
                 !value.StartsWith("#") && !value.StartsWith(";"))
        {
            auto name = Clean(value.BeforeFirst('='));
            if (name.empty() || !value.Contains("=") || !next.Add(Clean(value.AfterFirst('=')), name))
                return false;
            continue;
        }
        else if (section == "[Project]" && Clean(value.BeforeFirst('=')) == "Exclude")
            next.exclude = Clean(value.AfterFirst('='));
        next.extra += line + "\n";
    }
    if (next.roots.empty()) return false;
    *this = std::move(next);
    return true;
}

bool MadProject::SaveAs(const wxString &path) const
{
    wxLogNull quiet;
    const auto target = Absolute(path);
    if (target.empty() || roots.empty()) return false;
    wxString output = "[Folders]\n";
    for (const auto &root : roots)
    {
        auto dir = wxFileName::DirName(root.path);
        if (root.name.empty()) return false;
        auto value = root.path;
        if (dir.MakeRelativeTo(wxFileName(target).GetPath()))
        {
            value = dir.GetPath(wxPATH_GET_VOLUME, wxPATH_UNIX);
            if (value.empty()) value = ".";
        }
        if (Clean(value) != value) return false;
        output += root.name + "=" + value + "\n";
    }
    auto tail = extra;
    while (tail.EndsWith("\n")) tail.RemoveLast();
    if (!tail.empty()) output += tail + "\n";
    auto data = output.utf8_string();
    if (data.size() > MaxSize) return false;
    wxTempFile tmp(target);
    return tmp.IsOpened() && tmp.Write(data.data(), data.size()) && tmp.Commit();
}

void MadProject::Remember(wxConfigBase &config, const View &view) const
{
    if (file.empty()) return;
    // Keep a bounded MRU independent of the shareable project, even on Save As.
    auto path = file;
    auto current = view;
    for (int i = 0; i < History; ++i)
    {
        const auto key = ViewKey(i);
        wxString old;
        config.Read(key + "File", &old);
        const bool last = old.empty() || Same(old, file);
        View previous;
        if (!last)
        {
            config.Read(key + "Active", &previous.active);
            config.Read(key + "Sidebar", &previous.sidebar);
        }
        config.Write(key + "File", path);
        config.Write(key + "Active", current.active);
        config.Write(key + "Sidebar", current.sidebar);
        if (last) break;
        path = old;
        current = previous;
    }
}

MadProject::View MadProject::Recall(wxConfigBase &config) const
{
    View view;
    if (file.empty()) return view;
    for (int i = 0; i < History; ++i)
    {
        const auto key = ViewKey(i);
        wxString old;
        if (!config.Read(key + "File", &old)) break;
        if (!Same(old, file)) continue;
        config.Read(key + "Active", &view.active);
        config.Read(key + "Sidebar", &view.sidebar);
        break;
    }
    return view;
}
