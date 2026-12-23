#ifndef MAD_REVISION_H
#define MAD_REVISION_H

#include "MadDiff.h"
#include "MadGit.h"
#include <wx/string.h>

class MadEditFrame;

namespace MadRevision
{
enum class Source { Disk, Head, Index, Buffer };
enum class Result { Ok, Missing, Unavailable, Limit, Binary, Cancelled };

size_t Limit(MadEditFrame &frame);
wxString Label(Source source);
wxString Error(Result result, Source source);
// Decode display text on the UI thread, using the active file encoding.
bool Decode(std::string_view bytes, const wxString &encoding, wxString &text);

// Data captured before a worker starts. File comparisons never substitute
// an open tab for an explicit disk or Git revision.
struct Input
{
    std::string path, encoding;
    size_t limit;
    MadDiffLimits Format() const;
    Result Read(Source source, std::string &bytes, const MadGit::Cancel &stop) const;
    bool Valid(std::string_view bytes) const;
    size_t Bom(std::string_view bytes) const;
};
}

#endif
