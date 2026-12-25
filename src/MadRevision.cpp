#include "MadRevision.h"
#include "MadEditFrame.h"
#include <algorithm>
#include <filesystem>
#include <fstream>

namespace MadRevision
{
size_t Limit(MadEditFrame &frame)
{
    return std::max(0L, std::min<long>({4 * 1024 * 1024,
        frame.m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000),
        frame.m_Config->ReadLong("/MadEdit/MaxTextFileSize", 10000000)}));
}

wxString Label(Source source)
{
    switch (source)
    {
    case Source::Disk: return _("Disk");
    case Source::Head: return "Git HEAD";
    case Source::Index: return _("Git Index");
    case Source::Buffer: return _("Current Buffer");
    }
    return {};
}

wxString Error(Result result, Source source)
{
    switch (result)
    {
    case Result::Unavailable: return _("Git executable unavailable.");
    case Result::Limit: return _("Comparison limit reached.");
    case Result::Missing: return Label(source) + _(" version unavailable.");
    case Result::Binary: return _("Cannot compare binary or incompatible text.");
    case Result::Cancelled: return _("Comparison cancelled.");
    default: return {};
    }
}

bool Decode(std::string_view bytes, const wxString &encoding, wxString &text)
{
    text.clear();
    if (bytes.empty()) return true;
    if (encoding.CmpNoCase("UTF-8") == 0)
        text = wxString::FromUTF8(bytes.data(), bytes.size());
    else
    {
        wxCSConv conversion(encoding);
        if (!conversion.IsOk()) return false;
        text = wxString(bytes.data(), conversion, bytes.size());
    }
    return !text.empty() && text.find(wxChar(0)) == wxString::npos;
}

MadDiffLimits Input::Format() const
{
    MadDiffLimits limits;
    if (encoding.find("UTF-16") == 0) limits.unit = 2;
    if (encoding.find("UTF-32") == 0) limits.unit = 4;
    limits.bigEndian = encoding.find("BE") != std::string::npos;
    return limits;
}

size_t Input::Bom(std::string_view bytes) const
{
    if (encoding == "UTF-8" && bytes.substr(0, 3) == "\xef\xbb\xbf") return 3;
    if (encoding == "UTF-16LE" && bytes.substr(0, 2) == "\xff\xfe") return 2;
    if (encoding == "UTF-16BE" && bytes.substr(0, 2) == "\xfe\xff") return 2;
    if (encoding == "UTF-32LE" && bytes.substr(0, 4) == std::string_view("\xff\xfe\0\0", 4)) return 4;
    if (encoding == "UTF-32BE" && bytes.substr(0, 4) == std::string_view("\0\0\xfe\xff", 4)) return 4;
    return 0;
}

bool Input::Valid(std::string_view bytes) const
{
    const auto unit = Format().unit;
    if (bytes.size() % unit) return false;
    if (unit == 1) return bytes.find('\0') == std::string_view::npos;
    const std::string_view zero("\0\0\0\0", unit);
    for (size_t i = 0; i < bytes.size(); i += unit)
        if (bytes.substr(i, unit) == zero) return false;
    return true;
}

Result Input::Read(Source source, std::string &bytes, const MadGit::Cancel &stop) const
{
    namespace fs = std::filesystem;
    if (!limit) return Result::Limit;
    if (path.empty() || source == Source::Buffer) return Result::Missing;
    if (stop()) return Result::Cancelled;
    if (source == Source::Disk)
    {
        const auto name = fs::u8path(path);
        std::error_code ec;
        if (!fs::is_regular_file(fs::symlink_status(name, ec))) return Result::Missing;
        if (stop()) return Result::Cancelled;
        const auto size = fs::file_size(name, ec);
        if (ec) return Result::Missing;
        if (size > limit) return Result::Limit;
        if (stop()) return Result::Cancelled;
        std::ifstream stream(name, std::ios::binary);
        bytes.resize(size);
        if (stop()) return Result::Cancelled;
        if (!stream.read(bytes.data(), size)) return Result::Missing;
        if (stop()) return Result::Cancelled;
        if (stream.peek() != EOF) return Result::Missing;
    }
    else
    {
        const auto blob = source == Source::Head ? MadGit::Blob::Head : MadGit::Blob::Index;
        switch (MadGit::ReadBlob(path, blob, limit, bytes, stop))
        {
        case MadGit::Result::Ok: break;
        case MadGit::Result::Unavailable: return Result::Unavailable;
        case MadGit::Result::Limit: return Result::Limit;
        case MadGit::Result::Cancelled: return Result::Cancelled;
        default: return Result::Missing;
        }
    }
    return Valid(bytes) ? Result::Ok : Result::Binary;
}
}
