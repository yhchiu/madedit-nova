#pragma once
#include <wx/string.h>

// Writes use the selected title. A split definition can read prior
// customizations without creating or migrating preference keys.
inline wxString MadPreviousSyntax(const wxString &title)
{
    if (title == "TypeScript" || title == "JSX" || title == "TSX") return "JavaScript";
    if (title == "Makefile" || title == "CMake") return "UNIX Configuration";
    if (title == "INI") return "Windows Registry File";
    if (title == "JSONC") return "JSON";
    return {};
}

inline bool MadSharedWords(const wxString &left, const wxString &right)
{
    if (left == right) return true;
    const auto a = MadPreviousSyntax(left), b = MadPreviousSyntax(right);
    return (a.empty() ? left : a) == (b.empty() ? right : b);
}
