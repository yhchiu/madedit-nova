///////////////////////////////////////////////////////////////////////////////
// Name:        MadUtils.h
// Description: utility functions. collects from internet
// Author:      madedit@gmail.com
// Licence:     GPL
///////////////////////////////////////////////////////////////////////////////

#ifndef _MADUTILS_H_
#define _MADUTILS_H_

#include <wx/defs.h>
#include <wx/arrstr.h>
#include <functional>

class wxDialog;

class wxSizer;
class wxWindow;

namespace MadDialog
{
    void GuardUnsaved(wxDialog &dialog, std::function<bool()> changed, int okId = wxID_OK,
                      bool nested = false);
    bool ConfirmChanges(wxWindow *parent, const wxArrayString &warnings);
    bool Confirm(wxWindow *parent, const wxString &message);
    void ResizeItem(wxSizer* sizer, wxWindow* item, int ax, int ay);
}

struct HtmlColor
{
    const wxChar *name;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};
extern HtmlColor HtmlColorTable[];
extern const int HtmlColorTableCount;

extern void SetHtmlColors();
extern wxString GetExecutablePath();

#endif
