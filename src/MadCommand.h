///////////////////////////////////////////////////////////////////////////////
// Name:        MadCommand.h
// Description: for building MenuBar & ToolBar & KeyBinding
// Author:      madedit@gmail.com
// Licence:     GPL
///////////////////////////////////////////////////////////////////////////////

#ifndef _MADCOMMAND_H_
#define _MADCOMMAND_H_

#include "MadEdit/MadEditCommand.h"
#include <vector>

// Tokenize before substitution so spaces and quotes in a path cannot add
// arguments. Backslashes are literal, including in Windows paths.
inline bool MadCommandArguments(const wxString &line, std::vector<wxString> &args)
{
    wxString word;
    wxChar quote = 0;
    bool started = false;
    for (auto c : line)
    {
        if (!quote && (c == ' ' || c == '\t'))
        {
            if (started) args.push_back(word);
            started = false;
            word.clear();
            continue;
        }
        started = true;
        if (quote && c == quote) quote = 0;
        else if (!quote && (c == '"' || c == '\'')) quote = c;
        else word += c;
    }
    if (started) args.push_back(word);
    return !quote && !args.empty() && !args.front().empty() && args.size() <= 512;
}

struct CommandData
{
    MadEditCommand command;
    int            menu_level;
    int            menu_id;
    const wxChar   *menuid_name;
    const wxChar   *text;
    const wxChar   *key;
    wxItemKind     kind;
    int            image_idx;
    wxMenu         **menu_ptr;
    const wxChar   *hint;
};

extern CommandData CommandTable[];

struct MadCommandInfo
{
    wxString id;         // stable menu or editor command name
    wxString original;
    wxString title;
    wxArrayString keys;
    bool enabled;
};

#endif
