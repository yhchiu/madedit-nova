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
    if (!next.Parse(bytes)) return false;
    *this = std::move(next);
    return true;
}

bool MadProject::Parse(const std::string &bytes)
{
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
            if (name.empty() || !value.Contains("=") || !Add(Clean(value.AfterFirst('=')), name))
                return false;
            continue;
        }
        else if (section == "[Project]" && Clean(value.BeforeFirst('=')) == "Exclude")
            exclude = Clean(value.AfterFirst('='));
        else if (section == "[Settings]")
        {
            for (size_t i = 0; i < settings.size(); ++i)
            {
                if (Clean(value.BeforeFirst('=')) != MadSettings::Key(i)) continue;
                long parsed;
                if (settings[i] || !value.Contains("=") ||
                    !MadSettings::Parse(Clean(value.AfterFirst('=')), i, parsed)) return false;
                settings[i] = parsed;
            }
        }
        extra += line + "\n";
    }
    original = bytes;
    return !roots.empty();
}

bool MadProject::SaveSettings(const MadSettings::Values &values)
{
    // Change only recognized editing keys. Never rewrite paths, build commands
    // or unknown fields from a stale in-memory copy of a shared file.
    MadProject disk;
    if (file.empty() || !disk.Load(file) || disk.original != original) return false;
    const auto source = wxString::FromUTF8(original);
    const wxString newline = source.Contains("\r\n") ? "\r\n" : "\n";
    wxString fields, result;
    for (size_t i = 0; i < values.size(); ++i)
        if (values[i]) fields += wxString(MadSettings::Key(i)) + "=" + wxString::Format("%ld", *values[i]) + newline;
    bool settingsSection = false, written = false;
    for (auto line : wxSplit(source, '\n', '\0'))
    {
        if (line.EndsWith("\r")) line.RemoveLast();
        auto value = Clean(line);
        if (!value.empty() && value[0] == wxUniChar(0xfeff)) value.erase(0, 1);
        if (value.StartsWith("[") && value.EndsWith("]")) settingsSection = value == "[Settings]";
        if (settingsSection)
        {
            bool known = false;
            for (size_t i = 0; i < values.size(); ++i)
                if (Clean(value.BeforeFirst('=')) == MadSettings::Key(i)) known = true;
            if (known) continue;
        }
        result += line + newline;
        if (settingsSection && !written) { result += fields; written = true; }
    }
    if (source.EndsWith("\n") && result.EndsWith(newline + newline)) result.RemoveLast(newline.size());
    if (!written) result += "[Settings]" + newline + fields;
    MadProject next;
    next.file = file;
    const auto bytes = result.utf8_string();
    if (bytes.size() > MaxSize || !next.Parse(bytes) || next.settings != values) return false;
    wxLogNull quiet;
    wxTempFile tmp(file);
    if (!tmp.IsOpened() || !tmp.Write(bytes.data(), bytes.size()) || !tmp.Commit()) return false;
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
            config.Read(key + "Layout", &previous.layout);
        }
        config.Write(key + "File", path);
        config.Write(key + "Active", current.active);
        config.Write(key + "Sidebar", current.sidebar);
        config.Write(key + "Layout", current.layout);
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
        config.Read(key + "Layout", &view.layout);
        break;
    }
    return view;
}
