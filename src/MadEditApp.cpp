///////////////////////////////////////////////////////////////////////////////
// Name:        MadEditApp.cpp
// Description:
// Author:      madedit@gmail.com
// Licence:     GPL
///////////////////////////////////////////////////////////////////////////////

#include "MadEditApp.h"
#include "MadEditFrame.h"
#include "MadDisplay.h"
#include "MadOptionsDialog.h"
#include "MadUtils.h"

#include "MadEdit/MadEdit.h"

#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <wx/fileconf.h>
#include <wx/hashmap.h>

#ifndef MADEDIT_INTEGRATION_TEST
IMPLEMENT_APP(MadEditApp)
#endif


#ifdef _DEBUG
#include <crtdbg.h>
#define new new(_NORMAL_BLOCK ,__FILE__, __LINE__)
#endif

wxString g_MadEditAppDir;
wxString g_MadEditHomeDir;
bool g_DoNotSaveSettings=false;
bool g_ResetAllKeys=false;

const wxChar *g_LanguageString[]=
{
    wxT("System Default"),
    wxT("\u7B80\u4F53\u4E2D\u6587(Chinese Simplified)"),
    wxT("\u6B63\u9AD4\u4E2D\u6587(Chinese Traditional)"),
    wxT("English"),
    wxT("Italiano(Italian)"),
    wxT("\u65E5\u6587(Japanese)"),
};
int g_LanguageValue[]=
{
    wxLANGUAGE_DEFAULT,
    wxLANGUAGE_CHINESE_SIMPLIFIED,
    wxLANGUAGE_CHINESE_TRADITIONAL,
    wxLANGUAGE_ENGLISH_US,
    wxLANGUAGE_ITALIAN,
    wxLANGUAGE_JAPANESE,
};
extern const size_t g_LanguageCount = sizeof(g_LanguageValue)/sizeof(int);

namespace
{
// The marker belongs to the package. Never infer portability from the
// working directory, the install path or whether the executable is writable.
wxString ProfileDirectory(bool portable)
{
    if (!portable)
        return wxStandardPaths::Get().GetUserLocalDataDir();

    auto root = wxFileName::DirName(g_MadEditAppDir);
#ifdef __WXOSX__
    // Keep mutable data beside the signed .app, outside Contents/Resources.
    if (root.GetDirCount() < 3) return {};
    root.RemoveLastDir();
    root.RemoveLastDir();
    root.RemoveLastDir();
#endif
    // On Linux the executable already occupies the name "madedit-nova".
    root.AppendDir("data");
    root.AppendDir("madedit-nova");
    return root.GetPath();
}

wxString LegacySettings(bool portable)
{
#ifdef __WXMSW__
    const wxString previous = g_MadEditAppDir + "MadEdit.cfg";
    if (portable || wxFileExists(previous)) return previous;
    return wxFileName(wxStandardPaths::Get().GetUserLocalDataDir()).GetPathWithSep()
           + "Programs\\MadEdit\\MadEdit.cfg";
#else
    // Old Unix portable packages used the host's profile. Never import
    // personal settings from the host into a portable copy.
    if (portable) return {};
#ifdef __WXOSX__
    return wxFileName(wxStandardPaths::Get().GetUserLocalDataDir()).GetPathWithSep()
           + "MadEdit/MadEdit.cfg";
#else
    return wxFileName::GetHomeDir() + "/.madedit/madedit.cfg";
#endif
#endif
}

bool PrepareProfile(const wxString &directory, const wxString &config, bool portable)
{
    wxLogNull quiet;
    if (!wxFileName::DirName(directory).IsAbsolute() ||
        (!wxDirExists(directory) && !wxFileName::Mkdir(directory, 0700, wxPATH_MKDIR_FULL)) ||
        !wxFileName::IsDirWritable(directory))
        return false;

    if (wxFileExists(config)) return true;
    const auto legacy = LegacySettings(portable);
    return legacy.empty() || !wxFileExists(legacy) || wxCopyFile(legacy, config, false);
}

class FileConnection : public wxConnection
{
public:
    bool OnExec(const wxString&, const wxString& files) override
    {
        if (!g_MainFrame || g_MainFrame->IsBeingDeleted())
            return false;
        OnReceiveMessage(files);
        return true;
    }
};

class FileServer : public wxServer
{
public:
    wxConnectionBase* OnAcceptConnection(const wxString& topic) override
    {
        return topic == "Open" ? new FileConnection : nullptr;
    }
};
}

void DeleteConfig()
{
    auto* cfg = static_cast<wxFileConfig*>(wxFileConfig::Set(nullptr));
    if(g_DoNotSaveSettings)
        cfg->DisableAutoSave();
    else
    {
        if(g_ResetAllKeys==false)
        {
            // save MadEdit::KeyBindings
            cfg->SetPath(wxT("/KeyBindings"));
            MadEdit::ms_KeyBindings.SaveToConfig_New(cfg);
        }
        else
        {
            cfg->DeleteGroup(wxT("/KeyBindings"));
            cfg->DeleteGroup(wxT("/ContextShortcuts"));
            cfg->DeleteEntry("/MadEdit/SublimeNavigation");
        }
        cfg->DeleteGroup(wxT("/EditKeys"));
        cfg->DeleteGroup(wxT("/MenuKeys"));
    }
    delete cfg;

    MadEdit::ms_KeyBindings.FreeCommandTextMap();

    FontWidthManager::Save();
    FontWidthManager::FreeMem();
}

bool MadEditApp::OnInit()
{
    SetAppName("madedit-nova");
    SetAppDisplayName("MadEdit Nova");

#ifdef __WXOSX__
    g_MadEditAppDir = wxStandardPaths::Get().GetResourcesDir() + wxFILE_SEP_PATH;
#else
    wxFileName filename(GetExecutablePath());
    filename.MakeAbsolute();
    g_MadEditAppDir=filename.GetPath(wxPATH_GET_VOLUME|wxPATH_GET_SEPARATOR);
#endif

    const bool portable = wxFileExists(g_MadEditAppDir + "madedit-nova.portable");
    const wxString directory = ProfileDirectory(portable);
    const wxString config = wxFileName(directory, GetAppName() + ".cfg").GetFullPath();
    if (!PrepareProfile(directory, config, portable))
    {
        wxMessageBox(_("Could not prepare the settings file. Check the folder and its permissions.")
                     + "\n" + config, GetAppDisplayName(), wxOK | wxICON_ERROR);
        return false;
    }
    g_MadEditHomeDir = wxFileName::DirName(directory).GetPathWithSep();

    // parse commandline to filenames, every file is with a trailing char '|', ex: filename1|filename2|
    wxString filenames;
    for(int i=1;i<argc;i++)
    {
        wxFileName filename(argv[i]);
        filename.MakeAbsolute();
        filenames += filename.GetFullPath() + wxT('|');
    }


    // init wxConfig
    auto *cfg = new wxFileConfig(wxEmptyString, wxEmptyString, config, wxEmptyString,
                                 wxCONFIG_USE_RELATIVE_PATH | wxCONFIG_USE_NO_ESCAPE_CHARACTERS);
    cfg->SetExpandEnvVars(false);
    cfg->SetRecordDefaults(true);
    wxFileConfig::Set(cfg);

    bool bSingleInstance=true;
    cfg->Read(wxT("/MadEdit/SingleInstance"), &bSingleInstance, true);

#ifdef __WXMSW__
    // Windows mutexes and DDE services have no directory scope.
    const wxString service = wxString::Format("MadEditNova-%08lx", wxStringHash{}(directory.Lower()));
    const wxString lock = service + ".lock";
#else
    const wxString service = g_MadEditHomeDir + "madedit-nova.sock";
    const wxString lock = "madedit-nova.lock";
#endif
    if (bSingleInstance && m_instance.Create(lock, g_MadEditHomeDir))
    {
        if (m_instance.IsAnotherRunning())
        {
            wxClient client;
            std::unique_ptr<wxConnectionBase> connection(
                client.MakeConnection(wxEmptyString, service, "Open"));
            if (connection && connection->Execute(filenames))
            {
                wxFileConfig::Set(nullptr);
                cfg->DisableAutoSave();
                delete cfg;
                // Stop before entering the event loop after a successful handoff.
                SetErrorExitCode(0);
                return false;
            }
        }
        else
        {
            m_server.reset(new FileServer);
            if (!m_server->Create(service))
                m_server.reset();
        }
    }

    // init locale
    wxString strlang;
    cfg->Read(wxT("/MadEdit/Language"), &strlang);
    int lang=g_LanguageValue[0];
    if(!strlang.IsEmpty())
    {
        strlang.MakeLower();
        for(size_t idx=1; idx<g_LanguageCount; idx++)
        {
            if(strlang == wxString(g_LanguageString[idx]).Lower())
            {
                lang=g_LanguageValue[idx];
                break;
            }
        }
    }

    m_locale.Init(lang);
    m_locale.AddCatalogLookupPathPrefix(wxT("./locale/"));
    m_locale.AddCatalogLookupPathPrefix(g_MadEditAppDir+wxT("locale/"));
#ifndef __WXMSW__
    m_locale.AddCatalogLookupPathPrefix(g_MadEditHomeDir+wxT("locale/"));
#   if defined (DATA_DIR)
    m_locale.AddCatalogLookupPathPrefix(wxT(DATA_DIR"/locale/"));
#   endif

#endif
    m_locale.AddCatalog(wxT("madedit-nova"));

    // set colors
    SetHtmlColors();

    bool maximize=false;
#ifdef __WXMSW__
    cfg->Read(wxT("/MadEdit/WindowMaximize"), &maximize, false);
#endif
    wxPoint pos=wxDefaultPosition;
    wxSize size=wxDefaultSize;

    if(!maximize)
    {
        long x=0,y=0,w=0,h=0;
        cfg->Read(wxT("/MadEdit/WindowLeft"), &x);
        cfg->Read(wxT("/MadEdit/WindowTop"), &y);
        cfg->Read(wxT("/MadEdit/WindowWidth"), &w);
        cfg->Read(wxT("/MadEdit/WindowHeight"), &h);

        if(x+w>0 && y+h>0)
        //if(w>0 && h>0)
        {
            size.x=w;
            size.y=h;

            pos.x=x;
            pos.y=y;
        }
    }


    // load FontWidth buffers
    cfg->Read(wxT("/MadEdit/FontWidthBufferMaxCount"), &FontWidthManager::MaxCount, 10);
    if(FontWidthManager::MaxCount < 4) FontWidthManager::MaxCount=4;
    else if(FontWidthManager::MaxCount>40) FontWidthManager::MaxCount=40;
    FontWidthManager::Init(g_MadEditHomeDir);


    // create the main frame
    if (cfg->ReadBool("/MadEdit/DarkTheme", false) || cfg->ReadBool("/MadEdit/HighContrast", false))
        MadDisplay::NativeTheme(true);
    MadEditFrame *myFrame = new MadEditFrame(NULL, 1 , wxEmptyString, pos, size);
    SetTopWindow(myFrame);

#ifdef __WXMSW__
    if(maximize)
    {
        WINDOWPLACEMENT wp;
        wp.length=sizeof(WINDOWPLACEMENT);
        GetWindowPlacement((HWND)myFrame->GetHWND(), &wp);
        wp.showCmd=SW_SHOWMAXIMIZED;
        SetWindowPlacement((HWND)myFrame->GetHWND(), &wp);
    }
#endif

    myFrame->Show(TRUE);


    // reload files previously opened
    wxString files;
    cfg->Read(wxT("/MadEdit/ReloadFilesList"), &files);
    myFrame->RestoreSession(files);
    if(!files.IsEmpty())
    {
        filenames = files + filenames;
    }

    if(!filenames.IsEmpty())
    {
        // use OnReceiveMessage() to open the files
        OnReceiveMessage(filenames);
    }

    if (cfg->ReadBool("/MadEdit/ReloadFiles", true) || cfg->ReadBool("/MadEdit/HotExit", false))
        myFrame->RestoreLayout(cfg->Read("/MadEdit/ViewLayout", ""));
    if(myFrame->OpenedFileCount()==0)
    {
        myFrame->OpenFile(wxEmptyString, false);
    }

    return TRUE;
}

int MadEditApp::OnExit()
{
    m_server.reset();
    MadEncoding::FreeEncodings();
    DeleteConfig();
    return wxApp::OnExit();
}
