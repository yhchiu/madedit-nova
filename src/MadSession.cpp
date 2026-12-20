#include "MadSession.h"

#include <wx/file.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/stdpaths.h>
#include <boost/crc.hpp>
#include <algorithm>
#include <cerrno>
#include <set>
#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace
{
using Result = MadSessionResult;
using Bytes = std::vector<wxByte>;
constexpr std::uint64_t Magic = 0x5353455344414D; // MADSESS
constexpr std::uint64_t Version = 1;
constexpr size_t MaxTabs = 1024;
constexpr size_t MaxString = 65536;
constexpr size_t MaxFile = MadSession::MaxBytes + 1024 * 1024;

Result Failure(int error)
{
    if (error == ENOSPC || error == EFBIG) return Result::NoSpace;
    if (error == EACCES || error == EPERM || error == EROFS) return Result::Access;
    return Result::IO;
}

Result CheckPath(const wxString &path, bool directory)
{
#ifdef __WXMSW__
    DWORD attr = GetFileAttributesW(path.wc_str());
    if (attr == INVALID_FILE_ATTRIBUTES)
    {
        DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) return Result::Missing;
        return Result::Access;
    }
    if (bool(attr & FILE_ATTRIBUTE_DIRECTORY) != directory || (attr & FILE_ATTRIBUTE_REPARSE_POINT))
        return Result::Access;
#else
    struct stat st;
    if (lstat(path.fn_str(), &st) != 0)
        return errno == ENOENT ? Result::Missing : Failure(errno);
    if (st.st_uid != geteuid() || (st.st_mode & 0077) ||
        (directory ? !S_ISDIR(st.st_mode) : !S_ISREG(st.st_mode)))
        return Result::Access;
#endif
    return Result::Ok;
}

std::uint32_t Checksum(const Bytes &bytes, size_t length)
{
    boost::crc_32_type crc;
    crc.process_bytes(bytes.data(), length);
    return crc.checksum();
}

// One file contains the manifest and every payload. Numbers are unsigned
// little-endian 64-bit values, strings are length-prefixed UTF-8.
void Number(Bytes &out, std::uint64_t n)
{
    for (int i = 0; i != 8; ++i, n >>= 8) out.push_back(wxByte(n));
}

bool String(Bytes &out, const wxString &value)
{
    auto utf8 = value.utf8_str();
    if (utf8.length() > MaxString || (!value.empty() && !utf8.length())) return false;
    Number(out, utf8.length());
    if (utf8.length()) out.insert(out.end(), utf8.data(), utf8.data() + utf8.length());
    return true;
}

Result Encode(const MadSession &session, Bytes &out, std::uint32_t &checksum)
{
    if (session.tabs.size() > MaxTabs) return Result::TooLarge;
    Number(out, Magic);
    Number(out, Version);
    Number(out, session.tabs.size());
    Number(out, session.active);
    size_t remaining = MadSession::MaxBytes;
    for (const auto &tab : session.tabs)
    {
        const auto &doc = tab.document;
        if (doc.bytes.size() > remaining) return Result::TooLarge;
        remaining -= doc.bytes.size();
        Number(out, doc.id);
        Number(out, doc.version);
        if (!String(out, doc.path) || !String(out, doc.encoding)) return Result::TooLarge;
        Number(out, tab.disk.valid);
        Number(out, tab.disk.size);
        Number(out, tab.disk.modified);
        Number(out, tab.disk.checksum);
        Number(out, tab.caret);
        Number(out, tab.mode);
        Number(out, tab.newline);
        Number(out, tab.insertNewline);
        Number(out, tab.modified);
        Number(out, tab.bom);
        Number(out, doc.bytes.size());
        if (out.size() + doc.bytes.size() + 8 > MaxFile) return Result::TooLarge;
        out.insert(out.end(), doc.bytes.begin(), doc.bytes.end());
    }
    checksum = Checksum(out, out.size());
    Number(out, checksum);
    return Result::Ok;
}

struct Reader
{
    const Bytes &bytes;
    size_t pos = 0;
    std::uint64_t Next(std::uint64_t limit = UINT64_MAX)
    {
        if (bytes.size() - pos < 8) throw Result::Corrupt;
        std::uint64_t n = 0;
        for (int i = 0; i != 64; i += 8) n |= std::uint64_t(bytes[pos++]) << i;
        if (n > limit) throw Result::Corrupt;
        return n;
    }
    wxString Text()
    {
        size_t length = Next(MaxString);
        if (length > bytes.size() - pos) throw Result::Corrupt;
        auto value = wxString::FromUTF8(reinterpret_cast<const char *>(bytes.data() + pos), length);
        if ((length && value.empty()) || value.find(wxChar(0)) != wxString::npos) throw Result::Corrupt;
        pos += length;
        return value;
    }
};

Result Read(const wxString &path, MadSession &session, const std::uint32_t *expected = nullptr)
try
{
    wxFile file(path);
    if (!file.IsOpened()) return Failure(file.GetLastError());
    const auto size = file.Length();
    if (size < 40) return Result::Corrupt;
    if (size > wxFileOffset(MaxFile)) return Result::TooLarge;
    Bytes bytes(static_cast<size_t>(size));
    if (file.Read(bytes.data(), bytes.size()) != size) return Result::IO;
    Reader in{bytes};
    if (in.Next() != Magic) return Result::Corrupt;
    if (in.Next() != Version) return Result::Unsupported;
    auto checksum = Checksum(bytes, bytes.size() - 8);
    if ((expected && checksum != *expected) || Reader{bytes, bytes.size() - 8}.Next() != checksum)
        return Result::Corrupt;
    MadSession decoded;
    size_t count = in.Next(MaxTabs);
    decoded.active = in.Next();
    std::set<MadDocumentId> ids;
    size_t remaining = MadSession::MaxBytes;
    for (size_t i = 0; i < count; ++i)
    {
        auto &tab = decoded.tabs.emplace_back();
        auto &doc = tab.document;
        doc.id = in.Next();
        if (!doc.id || !ids.insert(doc.id).second) return Result::Corrupt;
        doc.version = in.Next();
        doc.path = in.Text();
        doc.encoding = in.Text();
        if (doc.encoding.empty() || (!doc.path.empty() && !wxFileName(doc.path).IsAbsolute()))
            return Result::Corrupt;
        tab.disk.valid = in.Next(1);
        tab.disk.size = in.Next();
        tab.disk.modified = in.Next();
        tab.disk.checksum = in.Next(UINT32_MAX);
        tab.caret = in.Next(INT64_MAX);
        tab.mode = in.Next(2);
        tab.newline = in.Next(3);
        tab.insertNewline = in.Next(3);
        tab.modified = in.Next(1);
        tab.bom = in.Next(1);
        size_t length = in.Next(remaining);
        if (length > bytes.size() - in.pos ||
            (tab.modified || doc.path.empty() ? tab.caret > wxFileOffset(length) : length != 0))
            return Result::Corrupt;
        doc.bytes.assign(bytes.begin() + in.pos, bytes.begin() + in.pos + length);
        in.pos += length;
        remaining -= length;
    }
    if (in.pos != bytes.size() - 8 || !ids.count(decoded.active)) return Result::Corrupt;
    session = std::move(decoded);
    return Result::Ok;
}
catch (Result result) { return result; }
catch (const std::bad_alloc &) { return Result::TooLarge; }
}

MadSessionStore::MadSessionStore(bool enabled)
    : MadSessionStore(enabled, wxStandardPaths::Get().GetUserLocalDataDir() + wxFILE_SEP_PATH + "session")
{}

MadSessionStore::MadSessionStore(bool enabled, const wxString &directory)
    : enabled(enabled), directory(directory), current(directory + wxFILE_SEP_PATH + "tabs.bin"),
      pending(directory + wxFILE_SEP_PATH + "tabs.new")
{}

MadSessionResult MadSessionStore::Prepare()
{
    if (!enabled) return Result::Disabled;
    if (!wxFileName(directory).IsAbsolute()) return Result::Access;
    auto status = CheckPath(directory, true);
    if (status == Result::Missing)
    {
        if (!wxFileName::Mkdir(directory, 0700, wxPATH_MKDIR_FULL)) return Failure(errno);
        status = CheckPath(directory, true);
    }
    if (status != Result::Ok) return status;
    if (!lock)
    {
        auto candidate = std::make_unique<wxSingleInstanceChecker>();
        if (!candidate->Create("madedit-session.lock", directory)) return Result::Access;
        if (candidate->IsAnotherRunning()) return Result::InUse;
        lock = std::move(candidate);
    }
    return Result::Ok;
}

MadSessionResult MadSessionStore::Load(MadSession &session)
{
    wxLogNull quiet;
    auto status = Prepare();
    if (status != Result::Ok) return status;
    status = CheckPath(current, false);
    return status == Result::Ok ? Read(current, session) : status;
}

MadSessionResult MadSessionStore::Publish(const wxString &source, const wxString &target)
{
    // wxRenameFile may fall back to a copy, which can expose a partial batch.
#ifdef __WXMSW__
    if (MoveFileExW(source.wc_str(), target.wc_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return Result::Ok;
    DWORD error = GetLastError();
    if (error == ERROR_DISK_FULL || error == ERROR_HANDLE_DISK_FULL) return Result::NoSpace;
    return error == ERROR_ACCESS_DENIED ? Result::Access : Result::IO;
#else
    return rename(source.fn_str(), target.fn_str()) == 0 ? Result::Ok : Failure(errno);
#endif
}

MadSessionResult MadSessionStore::Save(const MadSession &session)
try
{
    wxLogNull quiet;
    auto status = Prepare();
    if (status != Result::Ok) return status;
    const auto committed = CheckPath(current, false);
    if (committed != Result::Ok && committed != Result::Missing) return committed;

    // An interrupted write may still contain the draft being discarded.
    // Validate and remove it even when forgetting the last tab.
    status = CheckPath(pending, false);
    if (status == Result::Ok && !wxRemoveFile(pending)) return Failure(errno);
    if (status != Result::Ok && status != Result::Missing) return status;
    if (session.tabs.empty())
        return committed == Result::Missing || wxRemoveFile(current) ? Result::Ok : Failure(errno);

    struct Cleanup
    {
        const wxString &path;
        bool remove = false;
        ~Cleanup() { if (remove) wxRemoveFile(path); }
    } cleanup{pending};
    std::uint32_t checksum;
    {
        Bytes bytes;
        status = Encode(session, bytes, checksum);
        if (status != Result::Ok) return status;
        wxFile file;
        if (!file.Open(pending, wxFile::write_excl, 0600)) return Failure(file.GetLastError());
        cleanup.remove = true;
        if (file.Write(bytes.data(), bytes.size()) != bytes.size() || !file.Flush() || !file.Close())
            return Failure(file.GetLastError());
    }
    MadSession verified;
    status = Read(pending, verified, &checksum);
    if (status != Result::Ok) return status;
    status = Publish(pending, current);
    if (status == Result::Ok) cleanup.remove = false;
    return status;
}
catch (const std::bad_alloc &) { return Result::TooLarge; }

MadSessionResult MadSessionStore::Forget(MadDocumentId id)
{
    MadSession session;
    auto status = Load(session);
    if (status != Result::Ok) return status;
    auto it = std::find_if(session.tabs.begin(), session.tabs.end(),
                           [id](const auto &tab) { return tab.document.id == id; });
    if (it == session.tabs.end()) return Result::Missing;
    session.tabs.erase(it);
    if (session.active == id && !session.tabs.empty()) session.active = session.tabs.front().document.id;
    return Save(session);
}
