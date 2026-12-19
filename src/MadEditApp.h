///////////////////////////////////////////////////////////////////////////////
// Name:        MadEditApp.h
// Description:
// Author:      madedit@gmail.com
// Licence:     GPL
///////////////////////////////////////////////////////////////////////////////

#ifndef _MADEDITAPP_H_
#define _MADEDITAPP_H_

#include <wx/wxprec.h>
#ifdef __BORLANDC__
        #pragma hdrstop
#endif
#ifndef WX_PRECOMP
        #include <wx/wx.h>
#endif

#include <wx/ipc.h>
#include <wx/snglinst.h>
#include <memory>

class MadEditApp:public wxApp
{
    // Release the locale before wxWidgets tears down its UI locale.
    wxLocale m_locale;
    wxSingleInstanceChecker m_instance;
    std::unique_ptr<wxServer> m_server;

public:
    bool OnInit() override;
    int OnExit() override;
};

 
#endif
