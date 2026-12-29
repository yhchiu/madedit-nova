#pragma once
#include <wx/string.h>

// Scripts formerly mapped to JavaScript retain its user customizations.
// Writes always use the actual syntax title.
inline bool MadInheritsJavaScript(const wxString &title)
{
    return title == "TypeScript";
}

inline bool MadSharedWords(const wxString &left, const wxString &right)
{
    return left == right || ((left == "JavaScript" || MadInheritsJavaScript(left)) &&
                             (right == "JavaScript" || MadInheritsJavaScript(right)));
}
