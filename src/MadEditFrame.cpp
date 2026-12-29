///////////////////////////////////////////////////////////////////////////////
// Name:        MadEditFrame.cpp
// Description: main frame of MadEdit
// Author:      madedit@gmail.com
// Licence:     GPL
///////////////////////////////////////////////////////////////////////////////

#include "MadEdit/MadEdit.h"
#include "MadEdit/MadEditCommand.h"
#include "MadEdit/MadEncoding.h"
#include "MadEdit/MadSyntax.h"
#include "MadSyntaxFamily.h"
#include "MadEdit/TradSimp.h"
#include "MadEditFrame.h"
#include "MadSearchDialog.h"
#include "MadReplaceDialog.h"
#include "MadFindInFilesDialog.h"
#include "MadOptionsDialog.h"
#include "MadHighlightingDialog.h"
#ifdef __WXMSW__
#include "MadFileAssociationDialog.h"
#endif
#include "MadConvEncDialog.h"
#include "MadWordCountDialog.h"
#include "MadSortDialog.h"
#include "MadAboutDialog.h"
#include "MadPrintout.h"
#include "MadUtils.h"
#include "MadPaths.h"
#include "MadCommand.h"
#include "MadQuickPanel.h"
#include "MadGoto.h"
#include "MadSideBar.h"
#include "MadCompare.h"
#include "MadChanges.h"
#include "MadDisplay.h"
#include "MadBookmarks.h"
#include <set>
#include "plugin.h"
#include <wx/aui/auibook.h>
#include <wx/tokenzr.h>
#include <algorithm>

#include <wx/app.h>
//#include <wx/dynload.h>
#include <wx/tokenzr.h>
#include <wx/fontenum.h>
#include <wx/filename.h>
#include <wx/fontdlg.h>
#include <wx/numdlg.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/textdlg.h>
#include <wx/choicdlg.h>
#include <wx/aui/serializer.h>
#include <wx/tokenzr.h>
#include <wx/msgdlg.h>
#include <wx/dnd.h>
#include <wx/printdlg.h>
#include <wx/config.h>
#ifdef __WXGTK3__
#include <gtk/gtk.h>
#include <wx/display.h>
#endif

#include <algorithm>

//Do not add custom headers.
//wx-dvcpp designer will remove them
////Header Include Start
////Header Include End


#ifdef _DEBUG
#include <crtdbg.h>
#define new new(_NORMAL_BLOCK ,__FILE__, __LINE__)
#endif



#ifndef __WXMSW__
#   include "../madedit-nova.xpm"
#endif

#include "../images/null.xpm"
#define null_xpm_idx 0
#include "../images/new.xpm"
#define new_xpm_idx (null_xpm_idx+1)
#include "../images/fileopen.xpm"
#define fileopen_xpm_idx (new_xpm_idx+1)
#include "../images/filesave.xpm"
#define filesave_xpm_idx (fileopen_xpm_idx+1)
#include "../images/saveall.xpm"
#define saveall_xpm_idx (filesave_xpm_idx+1)
#include "../images/fileclose.xpm"
#define fileclose_xpm_idx (saveall_xpm_idx+1)
#include "../images/closeall.xpm"
#define closeall_xpm_idx (fileclose_xpm_idx+1)
#include "../images/preview.xpm"
#define preview_xpm_idx (closeall_xpm_idx+1)
#include "../images/print.xpm"
#define print_xpm_idx (preview_xpm_idx+1)
#include "../images/quit.xpm"
#define quit_xpm_idx (print_xpm_idx+1)

#include "../images/undo.xpm"
#define undo_xpm_idx (quit_xpm_idx+1)
#include "../images/redo.xpm"
#define redo_xpm_idx (undo_xpm_idx+1)
#include "../images/cut.xpm"
#define cut_xpm_idx (redo_xpm_idx+1)
#include "../images/copy.xpm"
#define copy_xpm_idx (cut_xpm_idx+1)
#include "../images/paste.xpm"
#define paste_xpm_idx (copy_xpm_idx+1)
#include "../images/indent.xpm"
#define indent_xpm_idx (paste_xpm_idx+1)
#include "../images/unindent.xpm"
#define unindent_xpm_idx (indent_xpm_idx+1)
#include "../images/comment.xpm"
#define comment_xpm_idx (unindent_xpm_idx+1)
#include "../images/uncomment.xpm"
#define uncomment_xpm_idx (comment_xpm_idx+1)

#include "../images/find.xpm"
#define find_xpm_idx (uncomment_xpm_idx+1)
#include "../images/findnext.xpm"
#define findnext_xpm_idx (find_xpm_idx+1)
#include "../images/findprev.xpm"
#define findprev_xpm_idx (findnext_xpm_idx+1)
#include "../images/replace.xpm"
#define replace_xpm_idx (findprev_xpm_idx+1)

#include "../images/fontname.xpm"
#define fontname_xpm_idx (replace_xpm_idx+1)
#include "../images/fontsize.xpm"
#define fontsize_xpm_idx (fontname_xpm_idx+1)
#include "../images/font.xpm"
#define font_xpm_idx (fontsize_xpm_idx+1)
#include "../images/nowrap.xpm"
#define nowrap_xpm_idx (font_xpm_idx+1)
#include "../images/wrapbywin.xpm"
#define wrapbywin_xpm_idx (nowrap_xpm_idx+1)
#include "../images/wrapbycol.xpm"
#define wrapbycol_xpm_idx (wrapbywin_xpm_idx+1)
#include "../images/textmode.xpm"
#define textmode_xpm_idx (wrapbycol_xpm_idx+1)
#include "../images/columnmode.xpm"
#define columnmode_xpm_idx (textmode_xpm_idx+1)
#include "../images/hexmode.xpm"
#define hexmode_xpm_idx (columnmode_xpm_idx+1)

#include "../images/madedit-nova-menu.xpm"
#define madedit_nova_menu_xpm_idx (hexmode_xpm_idx+1)

#if wxCHECK_VERSION(2,7,0)
    #define GetAccelFromString(x) wxAcceleratorEntry::Create(x)
#else
    #define GetAccelFromString(x) wxGetAccelFromString(x)
#endif


wxString g_MadEdit_Version(wxT("MadEdit Nova v") wxT(MADEDIT_VERSION));


MadEditFrame *g_MainFrame=NULL;
MadEdit *g_ActiveMadEdit=NULL;
int g_PrevPageID=-1;
wxStatusBar *g_StatusBar=NULL;
bool g_CheckModTimeForReload=true;

wxMenu *g_Menu_File = NULL;
wxMenu *g_Menu_Edit = NULL;
wxMenu *g_Menu_Search = NULL;
wxMenu *g_Menu_View = NULL;
wxMenu *g_Menu_Tools = NULL;
wxMenu *g_Menu_Window = NULL;
wxMenu *g_Menu_Help = NULL;
wxMenu *g_Menu_File_RecentFiles = NULL;
wxMenu *g_Menu_Edit_MultipleSelections = NULL;
wxMenu *g_Menu_Edit_LineOperations = NULL;
wxMenu *g_Menu_Edit_Insert = NULL;
wxMenu *g_Menu_Edit_Indentation = NULL;
wxMenu *g_Menu_Edit_Folding = NULL;
wxMenu *g_Menu_Edit_Changes = NULL;
wxMenu *g_Menu_Edit_Macros = NULL;
wxMenu *g_Menu_Edit_Sort = NULL;
wxMenu *g_Menu_Edit_Advanced = NULL;
wxMenu *g_Menu_View_WordWrap = NULL;
wxMenu *g_Menu_View_LineMarkers = NULL;
wxMenu *g_Menu_View_ChangeTracking = NULL;
wxMenu *g_Menu_View_Appearance = NULL;
wxMenu *g_Menu_View_ViewGroups = NULL;
wxMenu *g_Menu_View_Encoding = NULL;
wxMenu *g_Menu_View_AllEncodings = NULL;
wxMenu *g_Menu_View_Syntax = NULL;
static wxMenu *g_Menu_View_Highlighting = nullptr;
wxMenu *g_Menu_View_FontName = NULL;
wxMenu *g_Menu_View_Font0 = NULL;
wxMenu *g_Menu_View_Font1 = NULL;
wxMenu *g_Menu_View_Font2 = NULL;
wxMenu *g_Menu_View_Font3 = NULL;
wxMenu *g_Menu_View_Font4 = NULL;
wxMenu *g_Menu_View_Font5 = NULL;
wxMenu *g_Menu_View_Font6 = NULL;
wxMenu *g_Menu_View_FontSize = NULL;
wxMenu *g_Menu_View_TabColumn = NULL;
wxMenu *g_Menu_View_LineSpacing = NULL;
wxMenu *g_Menu_Tools_BOM = NULL;
wxMenu *g_Menu_Tools_NewLineChar = NULL;
wxMenu *g_Menu_Tools_InsertNewLineChar = NULL;
wxMenu *g_Menu_Tools_ConvertChineseChar = NULL;

wxArrayString g_FontNames;

wxAcceleratorEntry g_AccelFindNext, g_AccelFindPrev;

//---------------------------------------------------------------------------

// for RestoreCaretPos
class FileCaretPosManager
{
    int max_count;

    struct FilePosData
    {
        wxString name;
        wxFileOffset pos;
        unsigned long hash; // hash value of filename
        wxString encoding;
        wxString fontname;
        int fontsize;

        FilePosData(const wxString &n, const wxLongLong_t &p, unsigned long h, const wxString &e, const wxString &fn, int fs)
            : name(n), pos(p), hash(h), encoding(e), fontname(fn), fontsize(fs)
        {}
        FilePosData()
            : pos(0), fontsize(0)
        {}
    };
    std::list<FilePosData> files;

public:
    FileCaretPosManager() : max_count(40) {}

    void Add(const wxString &name, const wxFileOffset &pos, const wxString &encoding, const wxString &fontname, int fontsize)
    {
#ifdef __WXMSW__
        wxString name0(name.Upper());
#else
        const wxString &name0 = name;
#endif
        unsigned long hash = wxStringHash()(name0);
        if(files.size()==0)
        {
            files.push_back(FilePosData(name0, pos, hash, encoding, fontname, fontsize));
        }
        else
        {
            std::list<FilePosData>::iterator it = files.begin();
            std::list<FilePosData>::iterator itend = files.end();
            do
            {
                if(it->hash == hash && it->name == name0)
                {
                    break;
                }
            }
            while(++it != itend);

            if(it == itend)
            {
                files.push_front(FilePosData(name0, pos, hash, encoding, fontname, fontsize));
            }
            else
            {
                it->pos = pos;
                it->encoding = encoding;
                it->fontname = fontname;
                it->fontsize = fontsize;

                files.push_front(*it);
                files.erase(it);
            }
        }
        if(int(files.size()) > max_count)
        {
            files.pop_back();
        }
    }
    void Add(MadEdit *madedit)
    {
        if(madedit==NULL) return;

        wxString name=madedit->GetFileName();
        if(!name.IsEmpty())
        {
            wxString fontname;
            int fontsize;
            madedit->GetTextFont(fontname, fontsize);
            wxFileOffset pos = madedit->GetCaretPosition();
            Add(name, pos, madedit->GetEncodingName(), fontname, fontsize);
        }
    }
    void Save(wxConfigBase *cfg)
    {
        cfg->Write(wxT("MaxCount"), max_count);

        std::list<FilePosData>::iterator it = files.begin();
        wxString entry(wxT("file")), text;
        int idx=0, count=int(files.size());
        while(idx < count)
        {
            text = wxLongLong(it->pos).ToString();
            text += wxT("|");
            text += it->name;
            text += wxT("|");
            text += it->encoding;
            text += wxT("|");
            text += it->fontname;
            text += wxT("|");
            text += wxLongLong(it->fontsize).ToString();
            cfg->Write(entry + (wxString()<<(idx+1)), text);
            ++idx;
            ++it;
        }
    }
    void Load(wxConfigBase *cfg)
    {
        cfg->Read(wxT("MaxCount"), &max_count);

        FilePosData fpdata;
        wxString entry(wxT("file")), text;
        int idx=1;
        while(idx<=max_count && cfg->Read(entry + (wxString()<<idx), &text))
        {
            int p = text.Find(wxT("|"));
            if(p != wxNOT_FOUND)
            {
                fpdata.pos = 0;
                fpdata.fontsize = 0;
                fpdata.encoding.Empty();

                wxInt64 i64;
                if(StrToInt64(text.Left(p), i64))
                {
                    fpdata.pos = i64;
                    text = text.Right(text.Len() - (p+1));

                    p = text.Find(wxT("|"));
                    if(p != wxNOT_FOUND)
                    {
                        fpdata.name = text.Left(p);
                        text = text.Right(text.Len() - (p+1));

                        p = text.Find(wxT("|"));
                        if(p != wxNOT_FOUND)
                        {
                            fpdata.encoding = text.Left(p);
                            text = text.Right(text.Len() - (p+1));

                            p = text.Find(wxT("|"));
                            if(p != wxNOT_FOUND)
                            {
                                fpdata.fontname = text.Left(p);
                                text = text.Right(text.Len() - (p+1));

                                if(StrToInt64(text, i64))
                                {
                                    fpdata.fontsize = i64;
                                }
                            }
                            else
                            {
                                fpdata.fontname = text;
                            }
                        }
                        else
                        {
                            fpdata.encoding = text;
                        }
                    }
                    else // old format
                    {
                        fpdata.name = text;
                    }

                    fpdata.hash = wxStringHash()(fpdata.name);
                    files.push_back(fpdata);
                }
            }
            ++idx;
        }
    }
    wxFileOffset GetRestoreData(const wxString &name, wxString &encoding, wxString &fontname, int &fontsize)
    {
#ifdef __WXMSW__
        wxString name0(name.Upper());
#else
        const wxString &name0 = name;
#endif
        unsigned long hash = wxStringHash()(name0);
        wxFileOffset pos = 0;
        fontsize = 0;
        if(files.size() != 0)
        {
            std::list<FilePosData>::iterator it = files.begin();
            std::list<FilePosData>::iterator itend = files.end();
            do
            {
                if(it->hash == hash && it->name == name0)
                {
                    pos = it->pos;
                    encoding = it->encoding;
                    fontname = it->fontname;
                    fontsize = it->fontsize;
                    break;
                }
            }
            while(++it != itend);
        }
        return pos;
    }
};
FileCaretPosManager g_FileCaretPosManager;


//---------------------------------------------------------------------------

// for FindInFilesResults
class CaretPosData: public wxTreeItemData
{
public:
    wxString filename;
    MadDocumentId draft;
    std::shared_ptr<const MadSearchRevision> revision;
    wxFileOffset bpos, epos;
    CaretPosData(const wxString &fn, MadDocumentId pid, const wxFileOffset &b, wxFileOffset &e)
        : filename(fn), draft(pid), bpos(b), epos(e) {}
};

//---------------------------------------------------------------------------

#ifndef __WXMSW__   // for Linux filename checking/converting
MadConvFileName MadConvFileNameObj;

wxString FixFileNameEncoding(const wxString &filename)
{
    size_t len=filename.Len();
    wxByte *bbuf=new wxByte[len+1];
    wxByte *ps=bbuf;
    const wxChar *pwcs=filename.c_str();
    for(size_t l=len;l>0;l--, ++ps, ++pwcs)
    {
        if(*pwcs >= 0x100)
        {
            delete []bbuf;
            return filename;
        }

        *ps = *pwcs;
    }
    *ps = 0;

    g_MB2WC_check_dir_filename=true;

    size_t wcslen=MadConvFileNameObj.MB2WC(NULL, (const char*)bbuf, 0);
    if(wcslen==size_t(-1))
        return filename;

    wxChar *str=new wxChar[wcslen+1];
    MadConvFileNameObj.MB2WC(str, (const char*)bbuf, wcslen+1);

    g_MB2WC_check_dir_filename=false;

    wxString newfn(str);
    delete []bbuf;
    delete []str;

    return newfn;
}

#endif


class DnDFile : public wxFileDropTarget
{
public:
    virtual bool OnDropFiles(wxCoord x, wxCoord y, const wxArrayString& filenames)
    {
        size_t count=filenames.GetCount();
        for(size_t i=0;i<count;i++)
        {
#ifdef __WXMSW__
            g_MainFrame->OpenFile(filenames[i], true);
#else
            wxString fn=FixFileNameEncoding(filenames[i]);
            g_MainFrame->OpenFile(fn, true);
#endif
        }
        return true;
    }
};

//---------------------------------------------------------------------------

// A tab owns one editor, even when it displays two independent views.
// Temporary Goto previews still occupy the page directly.
class MadEditorPage : public wxPanel
{
public:
    MadEdit *editor = nullptr;
    explicit MadEditorPage(wxWindow *book) : wxPanel(book, wxID_ANY)
    {
        SetSizer(new wxBoxSizer(wxHORIZONTAL));
        editor = new MadEdit(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS);
        editor->SetMinSize(wxSize(0, 0));
        GetSizer()->Add(editor, 1, wxEXPAND);
        Bind(wxEVT_SHOW, [this](wxShowEvent &event) {
            if (event.IsShown()) editor->EnsureViews();
            event.Skip();
        });
    }

    bool Layout() override
    {
        if (!editor || !g_MainFrame || !g_MainFrame->InFocusMode() || editor->IsSplit())
            return wxPanel::Layout();

        // Leave narrow screens and split views all their available width.
        auto size = GetClientSize();
        const int width = std::min(size.x, std::max(FromDIP(820), 100 * editor->GetUCharWidth(' ')));
        const auto bg = editor->GetSyntax()->DisplayAttributes(aeText)->bgcolor;
        if (GetBackgroundColour() != bg)
        {
            SetBackgroundColour(bg);
            Refresh(false);
        }
        GetSizer()->SetDimension((size.x - width) / 2, 0, width, size.y);
        return true;
    }
};

bool MadEditFrame::InFocusMode() const
{
    return m_Display && m_Display->InFocusMode();
}

class wxMadAuiNotebook : public wxAuiNotebook
{
public:
    wxMadAuiNotebook() : wxAuiNotebook() {}

    wxMadAuiNotebook(wxWindow* parent,
                  wxWindowID id = wxID_ANY,
                  const wxPoint& pos = wxDefaultPosition,
                  const wxSize& size = wxDefaultSize,
                  long style = wxAUI_NB_DEFAULT_STYLE)
                  : wxAuiNotebook(parent, id, pos, size, style)
    {
    }

    virtual ~wxMadAuiNotebook() {}

    MadEdit *EditorAt(size_t index)
    {
        if (index >= GetPageCount()) return nullptr;
        auto *page = GetPage(index);
        if (auto *tab = dynamic_cast<MadEditorPage *>(page)) return tab->editor;
        return static_cast<MadEdit *>(page);
    }

    // Keep split groups in screen order and follow drag-reordered tabs.
    std::vector<size_t> GetPagesList()
    {
        auto groups = GetAllTabCtrls();
        std::sort(groups.begin(), groups.end(), [](wxAuiTabCtrl* a, wxAuiTabCtrl* b) {
            wxPoint p = a->GetScreenPosition(), q = b->GetScreenPosition();
            return p.y == q.y ? p.x < q.x : p.y < q.y;
        });

        std::vector<size_t> pages;
        for (auto* group : groups)
        {
            const auto tabs = GetPagesInDisplayOrder(group);
            pages.insert(pages.end(), tabs.begin(), tabs.end());
        }
        return pages;
    }

    int GetFilesList(wxString& files)
    {
        int count = 0;
        for (size_t page : GetPagesList())
        {
            const wxString name = EditorAt(page)->GetFileName();
            if (!name.empty())
            {
                files += name + '|';
                ++count;
            }
        }
        return count;
    }

    void AdvanceSelection(bool forward)
    {
        const auto pages = GetPagesList();
        auto it = std::find(pages.begin(), pages.end(), GetSelection());
        if (pages.size() < 2 || it == pages.end())
            return;

        if (forward)
        {
            if (++it == pages.end())
                it = pages.begin();
        }
        else
        {
            if (it == pages.begin())
                it = pages.end();
            --it;
        }
        SetSelection(*it);
    }

    void ConnectMouseClick()
    {
        auto* ctrl = GetActiveTabCtrl();
        if (ctrl)
        {
            ctrl->Unbind(wxEVT_LEFT_DCLICK, &wxMadAuiNotebook::OnMouseClick, this);
            ctrl->Bind(wxEVT_LEFT_DCLICK, &wxMadAuiNotebook::OnMouseClick, this);
        }
    }

private:
    void OnMouseClick(wxMouseEvent& event)
    {
        auto* ctrl = static_cast<wxAuiTabCtrl*>(event.GetEventObject());
        if (auto hit = ctrl->TabHitTest(event.GetPosition()))
            g_MainFrame->CloseFile(GetPageIndex(hit.window));
        else
            event.Skip();
    }
};

void OnReceiveMessage(const wxString& files)
{
    if (g_MainFrame->IsIconized())
        g_MainFrame->Iconize(false);
    g_MainFrame->Raise();
    if (g_ActiveMadEdit)
        g_ActiveMadEdit->SetFocus();

    wxStringTokenizer paths(files, "|");
    while (paths.HasMoreTokens())
        g_MainFrame->OpenFile(paths.GetNextToken(), false);
}

MadEdit *MadEditFrame::EditorAt(size_t index)
{
    return m_Notebook->EditorAt(index);
}

int GetIdByEdit(MadEdit *edit)
{
    auto *book = g_MainFrame->m_Notebook;
    return book->GetPageIndex(edit->GetParent() == book ? edit : edit->GetParent());
}

// return true for name; false for title
bool GetActiveMadEditPathNameOrTitle(wxString &name)
{
    name=g_ActiveMadEdit->GetFileName();
    if(name.IsEmpty())
    {
        name=g_MainFrame->m_Notebook->GetPageText( GetIdByEdit(g_ActiveMadEdit) );
        if(name[name.Len()-1]==wxT('*'))
            name.Truncate(name.Len()-1);
        return false;
    }
    return true;
}

void ApplySyntaxAttributes(MadSyntax *syn)
{
    int count=int(g_MainFrame->m_Notebook->GetPageCount());
    for(int id=0;id<count;id++)
    {
        MadEdit *me=g_MainFrame->m_Notebook->EditorAt(id);
        me->ApplySyntaxAttributes(syn, true);
    }
    g_MainFrame->Display().RefreshMinimap();
}

// Only palette changes need to enumerate inherited definitions. Dispatch
// each title separately so a document containing both JS and TS gets both.
void ApplySyntaxFamily(MadSyntax *syn, bool preview)
{
    ApplySyntaxAttributes(syn);
    for (size_t i = 0; i < MadSyntax::GetSyntaxCount(); ++i)
    {
        const auto title = MadSyntax::GetSyntaxTitle(i);
        if (MadPreviousSyntax(title) != syn->m_Title ||
            wxFileExists(MadSyntax::GetAttributeFileByTitle(title))) continue;

        if (preview)
        {
            MadSyntax palette(false);
            palette.m_Title = title;
            palette.AssignAttributes(syn, true);
            ApplySyntaxAttributes(&palette);
        }
        else
        {
            // Without a saved parent palette, children have their own defaults.
            std::unique_ptr<MadSyntax> saved(MadSyntax::GetSyntaxByTitle(title));
            ApplySyntaxAttributes(saved.get());
        }
    }
}

void OnEditSelectionChanged(MadEdit *madedit)
{
    if(madedit==NULL)
    {
        g_StatusBar->SetStatusText(wxEmptyString, 1);
        g_StatusBar->SetStatusText(wxEmptyString, 2);
        g_StatusBar->SetStatusText(wxEmptyString, 3);
    }
    else
    {
        if(madedit!=g_ActiveMadEdit)
            return;

        int line,subrow;
        wxFileOffset col;
        madedit->GetCaretPosition(line,subrow,col);
        if(madedit->GetEditMode()!=emHexMode)
        {
            ++line;
            ++col;
        }

        wxString s1=FormatThousands(wxString::Format(wxT("%d"), line));
        wxString s2=FormatThousands(wxString::Format(wxT("%u"), madedit->GetLineCount()));
        wxString s4=FormatThousands(wxLongLong(col).ToString());

        static wxString lnstr(_("Ln:"));
        static wxString sepstr(wxT(" /"));
        static wxString sepstr1(wxT(" ("));
        static wxString substr(_("Sub:"));
        static wxString sepstr2(wxT(')'));
        static wxString sepstr3(wxT(' '));
        static wxString colstr(_("Col:"));
        static wxString fpstr(_("CharPos:"));
        static wxString ssstr(_("SelSize:"));

        wxString text=lnstr+s1+ sepstr+s2;
        if(subrow>0)
        {
            wxString s3=FormatThousands(wxString::Format(wxT("%d"), subrow+1));
            text += (sepstr1+substr+s3+sepstr2);
        }
        text += (sepstr3+colstr+s4);
        g_StatusBar->SetStatusText(text, 1);

        s1=FormatThousands(wxLongLong(madedit->GetCaretPosition()).ToString());
        s2=FormatThousands(wxLongLong(madedit->GetFileSize()).ToString());
        g_StatusBar->SetStatusText(fpstr+s1+sepstr+s2, 2);

        s1=FormatThousands(wxLongLong(madedit->GetSelectionSize()).ToString());
        g_StatusBar->SetStatusText(ssstr+s1, 3);
    }

    g_StatusBar->Update(); // repaint immediately
}

void OnEditStatusChanged(MadEdit *madedit)
{
    if (g_MainFrame && madedit == g_ActiveMadEdit) g_MainFrame->Completion().Cancel();
    if (g_MainFrame && madedit) g_MainFrame->Settings().Update(*g_MainFrame, *madedit);
    if (g_MainFrame && madedit) g_MainFrame->Recovery().Changed(*madedit);
    if (g_MainFrame && madedit == g_ActiveMadEdit && g_MainFrame->Performance().Enabled(MadFeature::AutoFold))
        g_MainFrame->Folding().Refresh();
    if (g_MainFrame && g_MainFrame->Changes() && (!madedit || madedit == g_ActiveMadEdit))
        g_MainFrame->Changes()->Refresh();
    if(madedit==NULL)
    {
        g_StatusBar->SetStatusText(wxEmptyString, 4);
        g_StatusBar->SetStatusText(wxEmptyString, 5);
        g_StatusBar->SetStatusText(wxEmptyString, 6);

        g_StatusBar->Update(); // repaint immediately
    }
    else
    {
        // A successful save or reload releases the corresponding draft.
        if (!madedit->IsModified() && !madedit->GetFileName().empty())
            g_MainFrame->ForgetDraft(madedit);

        // check the title is changed or not
        int selid=GetIdByEdit(madedit);

        wxString oldtitle = g_MainFrame->m_Notebook->GetPageText(selid);

        wxString filename=madedit->GetFileName(), title;
        if(!filename.IsEmpty())
        {
            wxFileName fn(filename);
            title=fn.GetFullName();
        }
        else
        {
            title=oldtitle;
        }

        if(madedit->IsModified())
        {
            if(title[title.Len()-1]!=wxT('*'))
                title += wxT('*');

            if(filename.IsEmpty())
                filename=title;
            else
                filename+=wxT('*');
        }
        else
        {
            if(title[title.Len()-1]==wxT('*'))
                title.Truncate(title.Len()-1);
        }

        if(title != oldtitle)
        {
            g_MainFrame->m_Notebook->SetPageText(selid, title);
        }

        if(madedit==g_ActiveMadEdit)
        {
            if(filename.IsEmpty())
                filename=title;
            g_MainFrame->SetTitle(wxString(wxT("MadEdit Nova - ["))+ filename +wxString(wxT("] ")));

            wxString enc=madedit->GetEncodingName();
            if(madedit->HasBOM())
            {
                static wxString bom(wxT(".BOM"));
                enc += bom;
            }

            switch(madedit->GetNewLineType())
            {
            case nltDOS:
                {
                    static wxString xdos(wxT(".DOS"));
                    enc += xdos;
                }
                break;
            case nltUNIX:
                {
                    static wxString xunix(wxT(".UNIX"));
                    enc += xunix;
                }
                break;
            case nltMAC:
                {
                    static wxString xmac(wxT(".MAC"));
                    enc += xmac;
                }
                break;
            default:
                break;
            }
            g_StatusBar->SetStatusText(enc, 4);

            if(madedit->IsReadOnly())
            {
                static wxString rostr(_("ReadOnly"));
                g_StatusBar->SetStatusText(rostr, 5);
            }
            else
            {
                g_StatusBar->SetStatusText(wxEmptyString, 5);
            }

            if(madedit->GetInsertMode())
            {
                static wxString insstr(_("INS"));
                g_StatusBar->SetStatusText(insstr, 6);
            }
            else
            {
                static wxString ovrstr(_("OVR"));
                g_StatusBar->SetStatusText(ovrstr, 6);
            }

            g_StatusBar->Update(); // repaint immediately


            if(g_SearchDialog!=NULL)
            {
                g_SearchDialog->UpdateCheckBoxByCBHex(g_SearchDialog->WxCheckBoxFindHex->GetValue());
            }
            if(g_ReplaceDialog!=NULL)
            {
                g_ReplaceDialog->UpdateCheckBoxByCBHex(g_ReplaceDialog->WxCheckBoxFindHex->GetValue());
            }
        }
    }
}

void OnEditToggleWindow(MadEdit *madedit)
{
    wxCommandEvent e(0,0);
    g_MainFrame->OnWindowToggleWindow(e);
}

void OnEditMouseRightUp(MadEdit *madedit)
{
    //wxPoint pt=wxGetMousePosition();
    //pt=g_MainFrame->m_Notebook->ScreenToClient(pt);
    g_MainFrame->PopupMenu(g_Menu_Edit);//, pt);
}


void UpdateMenus()
{
    g_Menu_File->UpdateUI();
    g_Menu_Edit->UpdateUI();
    g_Menu_Search->UpdateUI();
    g_Menu_View->UpdateUI();
    g_Menu_Tools->UpdateUI();
    g_Menu_Window->UpdateUI();
    g_Menu_Help->UpdateUI();
}


//---------------------------------------------------------------------------

// enum & sort the facenames
class MadFontEnumerator : public wxFontEnumerator
{
    wxArrayString m_facenames_lowercase;
public:

    virtual bool OnFacename(const wxString& facename)
    {
        size_t count=m_facenames_lowercase.Count();
        if(count==0)
        {
            g_FontNames.Add(facename);
            m_facenames_lowercase.Add(facename.Lower());
        }
        else
        {
            wxString lname;
            size_t i=0;
            for(;i<count;i++)
            {
                lname=facename.Lower();
                if(lname < m_facenames_lowercase[i]) break;
            }

            g_FontNames.Insert(facename, i);
            m_facenames_lowercase.Insert(lname, i);
        }
        return true;
    }

};

//----------------------------------------------------------------------------
// MadEditFrame
//----------------------------------------------------------------------------
   //Add Custom Events only in the appropriate Block.
   // Code added in  other places will be removed by wx-dvcpp
  ////Event Table Start
BEGIN_EVENT_TABLE(MadEditFrame,wxFrame)
	////Manual Code Start
	EVT_AUINOTEBOOK_PAGE_CHANGING(ID_NOTEBOOK, MadEditFrame::OnNotebookPageChanging)
	EVT_AUINOTEBOOK_PAGE_CHANGED(ID_NOTEBOOK, MadEditFrame::OnNotebookPageChanged)
	EVT_AUINOTEBOOK_PAGE_CLOSE(ID_NOTEBOOK, MadEditFrame::OnNotebookPageClosing)
	EVT_AUINOTEBOOK_PAGE_CLOSED(ID_NOTEBOOK, MadEditFrame::OnNotebookPageClosed)
	//EVT_CHAR(MadEditFrame::OnChar)
	// file
	EVT_ACTIVATE(MadEditFrame::OnActivate)
	EVT_UPDATE_UI(menuSave, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuSaveAs, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuSaveAll, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuReload, MadEditFrame::OnUpdateUI_MenuFileReload)
	EVT_UPDATE_UI(menuClose, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuCloseAll, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuPrintPreview, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuPrint, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuRecentFiles, MadEditFrame::OnUpdateUI_MenuFileRecentFiles)
	// edit
	EVT_UPDATE_UI(menuUndo, MadEditFrame::OnUpdateUI_MenuEditUndo)
	EVT_UPDATE_UI(menuRedo, MadEditFrame::OnUpdateUI_MenuEditRedo)
	EVT_UPDATE_UI(menuCut, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelection)
	EVT_UPDATE_UI(menuCopy, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelection)
	EVT_UPDATE_UI(menuPaste, MadEditFrame::OnUpdateUI_MenuEditPaste)
	EVT_UPDATE_UI(menuDelete, MadEditFrame::OnUpdateUI_Menu_CheckSize)
	EVT_UPDATE_UI(menuCutLine, MadEditFrame::OnUpdateUI_MenuEditDeleteLine)
	EVT_UPDATE_UI(menuDeleteLine, MadEditFrame::OnUpdateUI_MenuEditDeleteLine)
	EVT_UPDATE_UI(menuSelectAll, MadEditFrame::OnUpdateUI_Menu_CheckSize)
	EVT_UPDATE_UI(menuInsertTabChar, MadEditFrame::OnUpdateUI_MenuEditInsertTabChar)
	EVT_UPDATE_UI(menuInsertDateTime, MadEditFrame::OnUpdateUI_MenuEditInsertDateTime)
	EVT_UPDATE_UI(menuSortAscending, MadEditFrame::OnUpdateUI_Menu_CheckTextFile)
	EVT_UPDATE_UI(menuSortDescending, MadEditFrame::OnUpdateUI_Menu_CheckTextFile)
	EVT_UPDATE_UI(menuSortAscendingCase, MadEditFrame::OnUpdateUI_Menu_CheckTextFile)
	EVT_UPDATE_UI(menuSortDescendingCase, MadEditFrame::OnUpdateUI_Menu_CheckTextFile)
	EVT_UPDATE_UI(menuSortOptions, MadEditFrame::OnUpdateUI_Menu_CheckTextFile)
	EVT_UPDATE_UI(menuSortByOptions, MadEditFrame::OnUpdateUI_Menu_CheckTextFile)
	EVT_UPDATE_UI(menuCopyAsHexString, MadEditFrame::OnUpdateUI_MenuEditCopyAsHexString)
	EVT_UPDATE_UI(menuCopyAsHexStringWithSpace, MadEditFrame::OnUpdateUI_MenuEditCopyAsHexString)
	EVT_UPDATE_UI(menuIncreaseIndent, MadEditFrame::OnUpdateUI_MenuIndent)
	EVT_UPDATE_UI(menuDecreaseIndent, MadEditFrame::OnUpdateUI_MenuIndent)
	EVT_UPDATE_UI(menuComment, MadEditFrame::OnUpdateUI_MenuComment)
	EVT_UPDATE_UI(menuUncomment, MadEditFrame::OnUpdateUI_MenuComment)
	EVT_UPDATE_UI(menuWordWrapToNewLine, MadEditFrame::OnUpdateUI_Menu_CheckSize)
	EVT_UPDATE_UI(menuNewLineToWordWrap, MadEditFrame::OnUpdateUI_Menu_CheckSize)
	EVT_UPDATE_UI(menuToUpperCase, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuToLowerCase, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuInvertCase , MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuToHalfWidth, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuToHalfWidthByOptions, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuToFullWidth, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuToFullWidthByOptions, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuTabToSpace, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuSpaceToTab, MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize)
	EVT_UPDATE_UI(menuTrimTrailingSpaces, MadEditFrame::OnUpdateUI_Menu_CheckTextFile)
	// search
	EVT_UPDATE_UI(menuFind, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuFindNext, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuFindPrevious, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI(menuReplace, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
    EVT_UPDATE_UI(menuNavigateBack, MadEditFrame::OnUpdateHistory)
    EVT_UPDATE_UI(menuNavigateForward, MadEditFrame::OnUpdateHistory)
    EVT_MENU_RANGE(menuToggleBookmark, menuClearBookmarks, MadEditFrame::OnBookmark)
    EVT_UPDATE_UI_RANGE(menuToggleBookmark, menuClearBookmarks, MadEditFrame::OnUpdateBookmark)
    EVT_MENU(menuSideBar, MadEditFrame::OnSideBar)
    EVT_MENU(menuFocusSideBar, MadEditFrame::OnSideBar)
    EVT_UPDATE_UI(menuSideBar, MadEditFrame::OnUpdateSideBar)
    EVT_UPDATE_UI(menuFocusSideBar, MadEditFrame::OnUpdateSideBar)
    EVT_MENU(menuDiffFiles, MadEditFrame::OnDiffFiles)
    EVT_MENU(menuOpenFolder, MadEditFrame::OnFolder)
    EVT_MENU(menuOpenProject, MadEditFrame::OnFolder)
    EVT_MENU(menuSaveProjectAs, MadEditFrame::OnFolder)
    EVT_MENU(menuAddProjectFolder, MadEditFrame::OnFolder)
    EVT_UPDATE_UI(menuSaveProjectAs, MadEditFrame::OnUpdateFolder)
    EVT_UPDATE_UI(menuAddProjectFolder, MadEditFrame::OnUpdateFolder)
    EVT_MENU(menuSwitchWorkspace, MadEditFrame::OnFolder)
    EVT_MENU(menuWatchWorkspace, MadEditFrame::OnFolder)
    EVT_UPDATE_UI(menuSwitchWorkspace, MadEditFrame::OnUpdateFolder)
    EVT_UPDATE_UI(menuWatchWorkspace, MadEditFrame::OnUpdateFolder)
    EVT_MENU(menuRefreshFolder, MadEditFrame::OnFolder)
    EVT_UPDATE_UI(menuRefreshFolder, MadEditFrame::OnUpdateFolder)
    EVT_MENU(menuGotoDefinition, MadEditFrame::OnLookupSymbol)
    EVT_MENU(menuGotoReferences, MadEditFrame::OnLookupSymbol)
    EVT_UPDATE_UI(menuGotoReferences, MadEditFrame::OnUpdateUI_MenuSearchGoTo)
    EVT_UPDATE_UI(menuGotoDefinition, MadEditFrame::OnUpdateUI_MenuSearchGoTo)
    EVT_MENU(menuProjectSymbols, MadEditFrame::OnProjectSymbols)
    EVT_MENU(menuCancelIndex, MadEditFrame::OnCancelIndex)
    EVT_UPDATE_UI(menuCancelIndex, MadEditFrame::OnUpdateIndex)
    EVT_UPDATE_UI(menuProjectSymbols, MadEditFrame::OnUpdateFolder)
    EVT_MENU(menuGotoAnything, MadEditFrame::OnGotoAnything)
    EVT_MENU(menuNavigateBack, MadEditFrame::OnHistory)
    EVT_MENU(menuNavigateForward, MadEditFrame::OnHistory)
	EVT_UPDATE_UI(menuGoToLine, MadEditFrame::OnUpdateUI_MenuSearchGoTo)
	EVT_UPDATE_UI(menuGoToPosition, MadEditFrame::OnUpdateUI_MenuSearchGoTo)
	EVT_UPDATE_UI(menuLeftBrace, MadEditFrame::OnUpdateUI_MenuSearchGoToBrace)
	EVT_UPDATE_UI(menuRightBrace, MadEditFrame::OnUpdateUI_MenuSearchGoToBrace)
	// view
	EVT_UPDATE_UI(menuEncoding, MadEditFrame::OnUpdateUI_MenuViewEncoding)
	EVT_UPDATE_UI(menuSyntax, MadEditFrame::OnUpdateUI_MenuViewSyntax)
	EVT_UPDATE_UI(menuFontName, MadEditFrame::OnUpdateUI_MenuViewFontName)
	EVT_UPDATE_UI(menuFontSize, MadEditFrame::OnUpdateUI_MenuViewFontSize)
	EVT_UPDATE_UI(menuSetFont, MadEditFrame::OnUpdateUI_MenuViewSetFont)
	EVT_UPDATE_UI(menuFixedWidthMode, MadEditFrame::OnUpdateUI_MenuViewFixedWidthMode)
	EVT_UPDATE_UI(menuTabColumn, MadEditFrame::OnUpdateUI_MenuViewTabColumn)
	EVT_UPDATE_UI(menuLineSpacing, MadEditFrame::OnUpdateUI_MenuViewLineSpacing)
	EVT_UPDATE_UI(menuNoWrap, MadEditFrame::OnUpdateUI_MenuViewNoWrap)
	EVT_UPDATE_UI(menuWrapByWindow, MadEditFrame::OnUpdateUI_MenuViewWrapByWindow)
	EVT_UPDATE_UI(menuWrapByColumn, MadEditFrame::OnUpdateUI_MenuViewWrapByColumn)
	EVT_UPDATE_UI(menuDisplayLineNumber, MadEditFrame::OnUpdateUI_MenuViewDisplayLineNumber)
	EVT_UPDATE_UI(menuShowEndOfLine, MadEditFrame::OnUpdateUI_MenuViewShowEndOfLine)
	EVT_UPDATE_UI(menuShowTabChar, MadEditFrame::OnUpdateUI_MenuViewShowTabChar)
	EVT_UPDATE_UI(menuShowSpaceChar, MadEditFrame::OnUpdateUI_MenuViewShowSpaceChar)
	EVT_UPDATE_UI(menuMarkActiveLine, MadEditFrame::OnUpdateUI_MenuViewMarkActiveLine)
	EVT_UPDATE_UI(menuMarkBracePair, MadEditFrame::OnUpdateUI_MenuViewMarkBracePair)
	EVT_UPDATE_UI(menuTextMode, MadEditFrame::OnUpdateUI_MenuViewTextMode)
	EVT_UPDATE_UI(menuColumnMode, MadEditFrame::OnUpdateUI_MenuViewColumnMode)
	EVT_UPDATE_UI(menuHexMode, MadEditFrame::OnUpdateUI_MenuViewHexMode)
	// tools
	EVT_UPDATE_UI_RANGE(menuFontSize1, menuFontSize99, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI_RANGE(menuTabColumn1, menuTabColumn16, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI_RANGE(menuLineSpacing100, menuLineSpacing250, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	EVT_UPDATE_UI_RANGE(menuInsertDOS, menuInsertUNIX, MadEditFrame::OnUpdateUI_Menu_CheckTextFile)
	EVT_UPDATE_UI(menuToggleBOM, MadEditFrame::OnUpdateUI_MenuToolsConvertEncoding)
	EVT_UPDATE_UI(menuByteOrderMark, MadEditFrame::OnUpdateUI_MenuToolsByteOrderMark)
	EVT_UPDATE_UI(menuNewLineChar, MadEditFrame::OnUpdateUI_MenuToolsNewLineChar)
	EVT_UPDATE_UI(menuInsertNewLineChar, MadEditFrame::OnUpdateUI_MenuToolsInsertNewLineChar)
	EVT_UPDATE_UI(menuConvertToDOS, MadEditFrame::OnUpdateUI_MenuToolsConvertNL)
	EVT_UPDATE_UI(menuConvertToMAC, MadEditFrame::OnUpdateUI_MenuToolsConvertNL)
	EVT_UPDATE_UI(menuConvertToUNIX, MadEditFrame::OnUpdateUI_MenuToolsConvertNL)
	EVT_UPDATE_UI(menuConvertEncoding, MadEditFrame::OnUpdateUI_MenuToolsConvertEncoding)
	EVT_UPDATE_UI(menuSimp2TradChinese, MadEditFrame::OnUpdateUI_MenuToolsConvertEncoding)
	EVT_UPDATE_UI(menuTrad2SimpChinese, MadEditFrame::OnUpdateUI_MenuToolsConvertEncoding)
	EVT_UPDATE_UI(menuKanji2TradChinese, MadEditFrame::OnUpdateUI_MenuToolsConvertEncoding)
	EVT_UPDATE_UI(menuKanji2SimpChinese, MadEditFrame::OnUpdateUI_MenuToolsConvertEncoding)
	EVT_UPDATE_UI(menuChinese2Kanji, MadEditFrame::OnUpdateUI_MenuToolsConvertEncoding)
	EVT_UPDATE_UI(menuWordCount, MadEditFrame::OnUpdateUI_MenuFile_CheckCount)
	// window
	EVT_UPDATE_UI(menuToggleWindow, MadEditFrame::OnUpdateUI_MenuWindow_CheckCount)
	EVT_UPDATE_UI(menuNextWindow, MadEditFrame::OnUpdateUI_MenuWindow_CheckCount)
	EVT_UPDATE_UI(menuPreviousWindow, MadEditFrame::OnUpdateUI_MenuWindow_CheckCount)
	// file
	EVT_MENU(menuNew, MadEditFrame::OnFileNew)
	EVT_MENU(menuOpen, MadEditFrame::OnFileOpen)
	EVT_MENU(menuSave, MadEditFrame::OnFileSave)
	EVT_MENU(menuSaveAs, MadEditFrame::OnFileSaveAs)
	EVT_MENU(menuSaveAll, MadEditFrame::OnFileSaveAll)
	EVT_MENU(menuReload, MadEditFrame::OnFileReload)
	EVT_MENU(menuClose, MadEditFrame::OnFileClose)
	EVT_MENU(menuCloseAll, MadEditFrame::OnFileCloseAll)
	EVT_MENU(menuPageSetup, MadEditFrame::OnFilePageSetup)
	EVT_MENU(menuPrintPreview, MadEditFrame::OnFilePrintPreview)
	EVT_MENU(menuPrint, MadEditFrame::OnFilePrint)
	EVT_MENU_RANGE(wxID_FILE1, wxID_FILE9, MadEditFrame::OnFileRecentFile)
	EVT_MENU(menuExit, MadEditFrame::OnFileExit)
	// edit
	EVT_MENU(menuUndo, MadEditFrame::OnEditUndo)
	EVT_MENU(menuRedo, MadEditFrame::OnEditRedo)
	EVT_MENU(menuCut, MadEditFrame::OnEditCut)
	EVT_MENU(menuCopy, MadEditFrame::OnEditCopy)
	EVT_MENU(menuPaste, MadEditFrame::OnEditPaste)
	EVT_MENU(menuDelete, MadEditFrame::OnEditDelete)
	EVT_MENU(menuCutLine, MadEditFrame::OnEditCutLine)
	EVT_MENU(menuDeleteLine, MadEditFrame::OnEditDeleteLine)
	EVT_MENU(menuSelectAll, MadEditFrame::OnEditSelectAll)
	EVT_MENU(menuInsertTabChar, MadEditFrame::OnEditInsertTabChar)
	EVT_MENU(menuInsertDateTime, MadEditFrame::OnEditInsertDateTime)
	EVT_MENU(menuSortAscending, MadEditFrame::OnEditSortAscending)
	EVT_MENU(menuSortDescending, MadEditFrame::OnEditSortDescending)
	EVT_MENU(menuSortAscendingCase, MadEditFrame::OnEditSortAscendingCase)
	EVT_MENU(menuSortDescendingCase, MadEditFrame::OnEditSortDescendingCase)
	EVT_MENU(menuSortByOptions, MadEditFrame::OnEditSortByOptions)
	EVT_MENU(menuSortOptions, MadEditFrame::OnEditSortOptions)
	EVT_MENU(menuCopyAsHexString, MadEditFrame::OnEditCopyAsHexString)
	EVT_MENU(menuCopyAsHexStringWithSpace, MadEditFrame::OnEditCopyAsHexStringWithSpace)
	EVT_MENU(menuIncreaseIndent, MadEditFrame::OnEditIncIndent)
	EVT_MENU(menuDecreaseIndent, MadEditFrame::OnEditDecIndent)
	EVT_MENU(menuComment, MadEditFrame::OnEditComment)
	EVT_MENU(menuUncomment, MadEditFrame::OnEditUncomment)
	EVT_MENU(menuWordWrapToNewLine, MadEditFrame::OnEditWordWrapToNewLine)
	EVT_MENU(menuNewLineToWordWrap, MadEditFrame::OnEditNewLineToWordWrap)
	EVT_MENU(menuToUpperCase, MadEditFrame::OnEditToUpperCase)
	EVT_MENU(menuToLowerCase, MadEditFrame::OnEditToLowerCase)
	EVT_MENU(menuInvertCase , MadEditFrame::OnEditInvertCase)
	EVT_MENU(menuToHalfWidth, MadEditFrame::OnEditToHalfWidth)
	EVT_MENU(menuToHalfWidthByOptions, MadEditFrame::OnEditToHalfWidthByOptions)
	EVT_MENU(menuToFullWidth, MadEditFrame::OnEditToFullWidth)
	EVT_MENU(menuToFullWidthByOptions, MadEditFrame::OnEditToFullWidthByOptions)
	EVT_MENU(menuTabToSpace, MadEditFrame::OnEditTabToSpace)
	EVT_MENU(menuSpaceToTab, MadEditFrame::OnEditSpaceToTab)
	EVT_MENU(menuTrimTrailingSpaces, MadEditFrame::OnEditTrimTrailingSpaces)
	// search
	EVT_MENU(menuFind, MadEditFrame::OnSearchFind)
	EVT_MENU(menuFindNext, MadEditFrame::OnSearchFindNext)
	EVT_MENU(menuFindPrevious, MadEditFrame::OnSearchFindPrevious)
	EVT_MENU(menuReplace, MadEditFrame::OnSearchReplace)
	EVT_MENU(menuFindInFiles, MadEditFrame::OnSearchFindInFiles)
	EVT_MENU(menuShowFindInFilesResults, MadEditFrame::OnSearchShowFindInFilesResults)
	EVT_MENU(menuGoToLine, MadEditFrame::OnSearchGoToLine)
	EVT_MENU(menuGoToPosition, MadEditFrame::OnSearchGoToPosition)
	EVT_MENU(menuLeftBrace, MadEditFrame::OnSearchGoToLeftBrace)
	EVT_MENU(menuRightBrace, MadEditFrame::OnSearchGoToRightBrace)
	// view
	EVT_MENU_RANGE(menuEncoding1, menuEncoding99, MadEditFrame::OnViewEncoding)
	EVT_MENU_RANGE(menuRecentEncoding1, menuRecentEncoding9, MadEditFrame::OnViewRecentEncoding)
	EVT_MENU_RANGE(menuSyntax1, menuSyntax199, MadEditFrame::OnViewSyntax)
	EVT_MENU_RANGE(menuFontName1, menuFontName999, MadEditFrame::OnViewFontName)
	EVT_MENU_RANGE(menuRecentFont1, menuRecentFont9, MadEditFrame::OnViewRecentFont)
	EVT_MENU_RANGE(menuFontSize1, menuFontSize99, MadEditFrame::OnViewFontSize)
	EVT_MENU(menuSetFont, MadEditFrame::OnViewSetFont)
	EVT_MENU(menuFixedWidthMode, MadEditFrame::OnViewFixedWidthMode)
	EVT_MENU_RANGE(menuTabColumn1, menuTabColumn16, MadEditFrame::OnViewTabColumn)
	EVT_MENU_RANGE(menuLineSpacing100, menuLineSpacing250, MadEditFrame::OnViewLineSpacing)
	EVT_MENU(menuNoWrap, MadEditFrame::OnViewNoWrap)
	EVT_MENU(menuWrapByWindow, MadEditFrame::OnViewWrapByWindow)
	EVT_MENU(menuWrapByColumn, MadEditFrame::OnViewWrapByColumn)
	EVT_MENU(menuDisplayLineNumber, MadEditFrame::OnViewDisplayLineNumber)
	EVT_MENU(menuShowEndOfLine, MadEditFrame::OnViewShowEndOfLine)
	EVT_MENU(menuShowTabChar, MadEditFrame::OnViewShowTabChar)
	EVT_MENU(menuShowSpaceChar, MadEditFrame::OnViewShowSpaceChar)
	EVT_MENU(menuMarkActiveLine, MadEditFrame::OnViewMarkActiveLine)
	EVT_MENU(menuMarkBracePair, MadEditFrame::OnViewMarkBracePair)
	EVT_MENU(menuTextMode, MadEditFrame::OnViewTextMode)
	EVT_MENU(menuColumnMode, MadEditFrame::OnViewColumnMode)
	EVT_MENU(menuHexMode, MadEditFrame::OnViewHexMode)
	// tools
	EVT_MENU(menuCommandPalette, MadEditFrame::OnCommandPalette)
	EVT_MENU(menuSublimeNavigation, MadEditFrame::OnSublimeNavigation)
	EVT_MENU(menuOptions, MadEditFrame::OnToolsOptions)
	EVT_MENU(menuHighlighting, MadEditFrame::OnToolsHighlighting)
	#ifdef __WXMSW__
	EVT_MENU(menuFileAssociation, MadEditFrame::OnToolsFileAssociation)
	#endif
	EVT_MENU(menuToggleBOM, MadEditFrame::OnToolsToggleBOM)
	EVT_MENU(menuConvertToDOS, MadEditFrame::OnToolsConvertToDOS)
	EVT_MENU(menuConvertToMAC, MadEditFrame::OnToolsConvertToMAC)
	EVT_MENU(menuConvertToUNIX, MadEditFrame::OnToolsConvertToUNIX)
	EVT_MENU(menuInsertDOS, MadEditFrame::OnToolsInsertDOS)
	EVT_MENU(menuInsertMAC, MadEditFrame::OnToolsInsertMAC)
	EVT_MENU(menuInsertUNIX, MadEditFrame::OnToolsInsertUNIX)
	EVT_MENU(menuConvertEncoding, MadEditFrame::OnToolsConvertEncoding)
	EVT_MENU(menuSimp2TradChinese, MadEditFrame::OnToolsSimp2TradChinese)
	EVT_MENU(menuTrad2SimpChinese, MadEditFrame::OnToolsTrad2SimpChinese)
	EVT_MENU(menuKanji2TradChinese, MadEditFrame::OnToolsKanji2TradChinese)
	EVT_MENU(menuKanji2SimpChinese, MadEditFrame::OnToolsKanji2SimpChinese)
	EVT_MENU(menuChinese2Kanji, MadEditFrame::OnToolsChinese2Kanji)
	EVT_MENU(menuSimp2TradClipboard, MadEditFrame::OnToolsSimp2TradClipboard)
	EVT_MENU(menuTrad2SimpClipboard, MadEditFrame::OnToolsTrad2SimpClipboard)
	EVT_MENU(menuKanji2TradClipboard, MadEditFrame::OnToolsKanji2TradClipboard)
	EVT_MENU(menuKanji2SimpClipboard, MadEditFrame::OnToolsKanji2SimpClipboard)
	EVT_MENU(menuChinese2KanjiClipboard, MadEditFrame::OnToolsChinese2KanjiClipboard)
	EVT_MENU(menuWordCount, MadEditFrame::OnToolsWordCount)
	// window
	EVT_MENU(menuToggleWindow, MadEditFrame::OnWindowToggleWindow)
	EVT_MENU(menuNextWindow, MadEditFrame::OnWindowNextWindow)
	EVT_MENU(menuPreviousWindow, MadEditFrame::OnWindowPreviousWindow)
	// help
	EVT_MENU(menuUserManual, MadEditFrame::OnUserManual)
	EVT_MENU(menuAbout, MadEditFrame::OnHelpAbout)
	////Manual Code End
	
	EVT_CLOSE(MadEditFrame::MadEditFrameClose)
	EVT_KEY_DOWN(MadEditFrame::MadEditFrameKeyDown)
END_EVENT_TABLE()
  ////Event Table End



//==========================================================
// do not use wxGetTranslation() now
#undef _
#define _(s)    wxT(s)

CommandData CommandTable[]=
{
    // file
    { 0, 0, 0, 0, _("&File"), 0, wxITEM_NORMAL, 0, &g_Menu_File, 0},
    { 0, 1, menuNew,          wxT("menuNew"),          _("&New File"),         wxT("Ctrl-N"),       wxITEM_NORMAL,    new_xpm_idx,       0,                        _("Create a new file")},
    { 0, 1, menuOpen,         wxT("menuOpen"),         _("&Open File..."),     wxT("Ctrl-O"),       wxITEM_NORMAL,    fileopen_xpm_idx,  0,                        _("Open an existing file")},
    { 0, 1, menuOpenFolder, wxT("menuOpenFolder"), _("Open Folder..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Browse files in a folder")},
    { 0, 1, menuSwitchWorkspace, wxT("menuSwitchWorkspace"), _("Switch Workspace..."), wxT("Ctrl-Alt-P"), wxITEM_NORMAL, -1, 0, _("Choose a recent folder without closing tabs")},
    { 0, 1, menuOpenProject, wxT("menuOpenProject"), _("Open Project..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Open a MadEdit Nova project")},
    { 0, 1, menuSaveProjectAs, wxT("menuSaveProjectAs"), _("Save Project As..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Save the workspace folders as a project")},
    { 0, 1, menuAddProjectFolder, wxT("menuAddProjectFolder"), _("Add Folder to Project..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Add a folder and save the project")},
    { 0, 1, menuWatchWorkspace, wxT("menuWatchWorkspace"), _("Watch Workspace"), wxT(""), wxITEM_CHECK, -1, 0, _("Monitor folder and file changes")},
    { 0, 1, menuRefreshFolder, wxT("menuRefreshFolder"), _("Refresh Folder"), wxT(""), wxITEM_NORMAL, -1, 0, _("Scan the folder again")},
    { 0, 1, menuGitStatus, wxT("menuGitStatus"), _("Git Status"), wxT(""), wxITEM_CHECK, -1, 0, _("Show repository status and file state")},
    { 0, 1, menuRefreshGit, wxT("menuRefreshGit"), _("Refresh Git Status"), wxT(""), wxITEM_NORMAL, -1, 0, _("Read the branch and local changes again")},
    { 0, 1, menuCompareVersions, wxT("menuCompareVersions"), _("Compare Versions..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Compare buffer, disk, Git HEAD or staged content")},
    { 0, 1, menuDiffFiles, wxT("menuDiffFiles"), _("Diff Files..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Compare two files or open tabs")},
    { 0, 1, 0,                0,                       0,                      0,                   wxITEM_SEPARATOR, -1,                0,                        0},
    { 0, 1, menuSave,         wxT("menuSave"),         _("&Save File"),        wxT("Ctrl-S"),       wxITEM_NORMAL,    filesave_xpm_idx,  0,                        _("Save the file")},
    { 0, 1, menuSaveAs,       wxT("menuSaveAs"),       _("Save &As..."),       wxT(""),             wxITEM_NORMAL,    -1,                0,                        _("Save the file with a new name")},
    { 0, 1, menuSaveAll,      wxT("menuSaveAll"),      _("Sa&ve All"),         wxT("Ctrl-Shift-S"), wxITEM_NORMAL,    saveall_xpm_idx,   0,                        _("Save all files")},
    { 0, 1, 0,                0,                       0,                      0,                   wxITEM_SEPARATOR, -1,                0,                        0},
    { 0, 1, menuReload,       wxT("menuReload"),       _("&Reload File"),      wxT("Ctrl-R"),       wxITEM_NORMAL,    -1,                0,                        _("Reload the file")},
    { 0, 1, 0,                0,                       0,                      0,                   wxITEM_SEPARATOR, -1,                0,                        0},
    { 0, 1, menuClose,        wxT("menuClose"),        _("&Close File"),       wxT("Ctrl-F4"),      wxITEM_NORMAL,    fileclose_xpm_idx, 0,                        _("Close the file")},
    { 0, 1, menuCloseAll,     wxT("menuCloseAll"),     _("C&lose All"),        wxT(""),             wxITEM_NORMAL,    closeall_xpm_idx,  0,                        _("Close all files")},
    { 0, 1, 0,                0,                       0,                      0,                   wxITEM_SEPARATOR, -1,                0,                        0},
    { 0, 1, menuPageSetup,    wxT("menuPageSetup"),    _("Page Set&up..."),    wxT(""),             wxITEM_NORMAL,    -1,                0,                        _("Setup the pages for printing")},
    { 0, 1, menuPrintPreview, wxT("menuPrintPreview"), _("Print Previe&w..."), wxT(""),             wxITEM_NORMAL,    preview_xpm_idx,   0,                        _("Preview the result of printing")},
    { 0, 1, menuPrint,        wxT("menuPrint"),        _("&Print..."),         wxT("Ctrl-P"),       wxITEM_NORMAL,    print_xpm_idx,     0,                        _("Print the file")},
    { 0, 1, 0,                0,                       0,                      0,                   wxITEM_SEPARATOR, -1,                0,                        0},
    { 0, 1, menuRecentFiles,  wxT("menuRecentFiles"),  _("Recent Files"),      wxT(""),             wxITEM_NORMAL,    -1,                &g_Menu_File_RecentFiles, 0},
    { 0, 1, 0,                0,                       0,                      0,                   wxITEM_SEPARATOR, -1,                0,                        0},
    { 0, 1, menuExit,         wxT("menuExit"),         _("E&xit"),             wxT(""),             wxITEM_NORMAL,    quit_xpm_idx,      0,                        _("Quit MadEdit Nova")},

    // Edit
    { 0, 0, 0, 0, _("&Edit"), 0, wxITEM_NORMAL, 0, &g_Menu_Edit, 0},
    { ecUndo,           1, menuUndo,                     wxT("menuUndo"),                     _("&Undo"),                                   wxT("Ctrl-Z"),       wxITEM_NORMAL,    undo_xpm_idx,      0,                     _("Undo the last action")},

    { ecRedo,           1, menuRedo,                     wxT("menuRedo"),                     _("&Redo"),
#ifdef __WXMSW__
                                                                                                                                            wxT("Ctrl-Y"),
#else
                                                                                                                                            wxT("Ctrl-Shift-Z"),
#endif
                                                                                                                                                                 wxITEM_NORMAL,    redo_xpm_idx,      0,                     _("Redo the previously undone action")},

    { 0,                1, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { ecCut,            1, menuCut,                      wxT("menuCut"),                      _("Cu&t"),                                    wxT("Ctrl-X"),       wxITEM_NORMAL,    cut_xpm_idx,       0,                     _("Cut the selection and put it on the Clipboard")},
    { ecCopy,           1, menuCopy,                     wxT("menuCopy"),                     _("&Copy"),                                   wxT("Ctrl-C"),       wxITEM_NORMAL,    copy_xpm_idx,      0,                     _("Copy the selection and put it on the Clipboard")},
    { ecPaste,          1, menuPaste,                    wxT("menuPaste"),                    _("&Paste"),                                  wxT("Ctrl-V"),       wxITEM_NORMAL,    paste_xpm_idx,     0,                     _("Insert data from the Clipboard")},
    { ecDelete,         1, menuDelete,                   wxT("menuDelete"),                   _("&Delete"),                                 wxT("DEL"),          wxITEM_NORMAL,    -1,                0,                     _("Delete data")},
    { 0,                1, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { ecSelectAll,      1, menuSelectAll,                wxT("menuSelectAll"),                _("Select &All"),                             wxT("Ctrl-A"),       wxITEM_NORMAL,    -1,                0,                     _("Select all data")},
    { 0, 1, menuMultipleSelections, wxT("menuMultipleSelections"), _("&Multiple Selections"), 0, wxITEM_NORMAL, -1, &g_Menu_Edit_MultipleSelections, 0},
    { 0, 2, menuSelectNext, wxT("menuSelectNext"), _("Add Next Occurrence"), wxT("Ctrl-D"), wxITEM_NORMAL, -1, 0, _("Select a word or add the next exact match")},
    { 0, 2, menuSkipNext, wxT("menuSkipNext"), _("Skip Occurrence"), wxT("Ctrl-Alt-J"), wxITEM_NORMAL, -1, 0, _("Move the primary selection to the next match")},
    { 0, 2, menuRemoveSelection, wxT("menuRemoveSelection"), _("Remove Primary Selection"), wxT(""), wxITEM_NORMAL, -1, 0, _("Remove the current selection from the set")},
    { 0, 2, menuSplitLines, wxT("menuSplitLines"), _("Split Selection into Lines"), wxT(""), wxITEM_NORMAL, -1, 0, _("Select each logical line separately")},
    { 0, 1, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},

    { 0, 1, menuLineOperations, wxT("menuLineOperations"), _("&Line Operations"), 0, wxITEM_NORMAL, -1, &g_Menu_Edit_LineOperations, 0},
    { ecCutLine,        2, menuCutLine,                  wxT("menuCutLine"),                  _("Cut L&ine"),                               wxT("Ctrl-Shift-L"), wxITEM_NORMAL,    -1,                0,                     _("Cut the selected lines and put it on the Clipboard")},

    { ecDeleteLine,     2, menuDeleteLine,               wxT("menuDeleteLine"),               _("Delete &Line"),
#ifdef __WXMSW__
                                                                                                                                            wxT("Ctrl-L"),
#else
                                                                                                                                            wxT("Ctrl-Y"),
#endif
                                                                                                                                                                 wxITEM_NORMAL,    -1,                0,                     _("Delete the selected lines")},
    { 0, 2, menuDuplicateLines, wxT("menuDuplicateLines"), _("Duplicate Lines"), wxT("Ctrl-Shift-D"), wxITEM_NORMAL, -1, 0, _("Copy the current line or selected lines below")},
    { 0, 2, menuMoveLinesUp, wxT("menuMoveLinesUp"), _("Move Lines Up"), wxT(""), wxITEM_NORMAL, -1, 0, _("Move the current line or selection up")},
    { 0, 2, menuMoveLinesDown, wxT("menuMoveLinesDown"), _("Move Lines Down"), wxT(""), wxITEM_NORMAL, -1, 0, _("Move the current line or selection down")},
    { 0, 2, menuJoinLines, wxT("menuJoinLines"), _("Join Lines"), wxT("Ctrl-J"), wxITEM_NORMAL, -1, 0, _("Join selected lines or the following line")},
    { 0, 1, menuToggleComment, wxT("menuToggleComment"), _("Toggle Line Comment"), wxT("Ctrl-/"), wxITEM_NORMAL, -1, 0, _("Toggle comments on the selected lines")},
    { 0, 1, menuCompleteWord, wxT("menuCompleteWord"), _("Complete Word..."), wxT("Ctrl-Space"), wxITEM_NORMAL, -1, 0, _("Complete the word from this document")},
    { 0, 1, menuIndentation, wxT("menuIndentation"), _("Indentation (this tab)"), 0, wxITEM_NORMAL, -1, &g_Menu_Edit_Indentation, 0},
    { 0, 2, menuTabAutoIndent, wxT("menuTabAutoIndent"), _("Toggle auto indent for this tab"), wxT(""), wxITEM_CHECK, -1, 0, _("Auto Indent")},
    { 0, 2, menuTabUseSpaces, wxT("menuTabUseSpaces"), _("Use spaces for tabs in this tab"), wxT(""), wxITEM_CHECK, -1, 0, _("Insert spaces for tabs")},
    { 0, 2, menuTabWidth, wxT("menuTabWidth"), _("Tab width for this tab..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Tab width")},
    { 0, 2, menuIndentWidth, wxT("menuIndentWidth"), _("Indent width for this tab..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Indent width")},
    { 0, 2, menuInheritIndentation, wxT("menuInheritIndentation"), _("Inherit indentation settings"), wxT(""), wxITEM_NORMAL, -1, 0, _("Inherit indentation settings")},
    { 0, 2, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},
    { 0, 2, menuIndentOptions, wxT("menuIndentOptions"), _("More indentation settings..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Tab and indentation")},
    { 0, 1, menuInsert, wxT("menuInsert"), _("&Insert"), 0, wxITEM_NORMAL, -1, &g_Menu_Edit_Insert, 0},
    { 0, 2, menuInsertSnippet, wxT("menuInsertSnippet"), _("Insert Snippet..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Expand a template with editable fields")},
    { ecInsertTabChar,  2, menuInsertTabChar,            wxT("menuInsertTabChar"),            _("Insert Ta&b Char"),
#ifdef __WXMSW__
                                                                                                                                            wxT("Ctrl-~"),
#else
                                                                                                                                            wxT("Ctrl-`"),
#endif
                                                                                                                                                                 wxITEM_NORMAL,    -1,                0,                     _("Insert a Tab char at current position")},

    { ecInsertDateTime, 2, menuInsertDateTime,           wxT("menuInsertDateTime"),           _("Insert Dat&e and Time"),                   wxT("F7"),           wxITEM_NORMAL,    -1,                0,                     _("Insert date and time at current position")},
    { 0, 1, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},

    { 0, 1, menuFolding, wxT("menuFolding"), _("&Folding"), 0, wxITEM_NORMAL, -1, &g_Menu_Edit_Folding, 0},
    { 0, 2, menuFold, wxT("menuFold"), _("Fold Block"), wxT("Ctrl-Alt-["), wxITEM_NORMAL, -1, 0, _("Collapse selected lines or the indented block")},
    { 0, 2, menuUnfold, wxT("menuUnfold"), _("Unfold Block"), wxT("Ctrl-Alt-]"), wxITEM_NORMAL, -1, 0, _("Reveal the current folded block")},
    { 0, 2, menuUnfoldAll, wxT("menuUnfoldAll"), _("Unfold All"), wxT(""), wxITEM_NORMAL, -1, 0, _("Reveal all folded lines")},
    { 0, 1, menuChanges, wxT("menuChanges"), _("Chan&ges"), 0, wxITEM_NORMAL, -1, &g_Menu_Edit_Changes, 0},
    { 0, 2, menuNextChange, wxT("menuNextChange"), _("Next Change"), wxT("F8"), wxITEM_NORMAL, -1, 0, _("Go to the next changed block")},
    { 0, 2, menuPreviousChange, wxT("menuPreviousChange"), _("Previous Change"), wxT("Shift-F8"), wxITEM_NORMAL, -1, 0, _("Go to the previous changed block")},
    { 0, 2, menuPreviewChange, wxT("menuPreviewChange"), _("Preview Change"), wxT("Alt-F8"), wxITEM_NORMAL, -1, 0, _("Show the original and edited text at the caret")},
    { 0, 2, menuRevertChange, wxT("menuRevertChange"), _("Revert Change"), wxT(""), wxITEM_NORMAL, -1, 0, _("Restore this block in the editor without saving")},
    { 0, 1, menuMacros, wxT("menuMacros"), _("Macr&os"), 0, wxITEM_NORMAL, -1, &g_Menu_Edit_Macros, 0},
    { 0, 2, menuRecordMacro, wxT("menuRecordMacro"), _("Record Macro"), wxT("Ctrl-Alt-M"), wxITEM_CHECK, -1, 0, _("Start or stop recording editor commands")},
    { 0, 2, menuReplayMacro, wxT("menuReplayMacro"), _("Replay Macro"), wxT("Ctrl-Shift-Q"), wxITEM_NORMAL, -1, 0, _("Run the most recent recording")},
    { 0, 2, menuSaveMacro, wxT("menuSaveMacro"), _("Save Macro..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Save the last recording under a name")},
    { 0, 2, menuRunSavedMacro, wxT("menuRunSavedMacro"), _("Run Saved Macro..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Choose a saved macro to run")},
    { 0, 2, menuDeleteMacro, wxT("menuDeleteMacro"), _("Delete Saved Macro..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Remove a saved macro")},
    { 0, 1, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},

    { 0,                1, menuAdvanced,                 wxT("menuAdvanced"),                 _("Ad&vanced"),                               0,                   wxITEM_NORMAL,    -1,                &g_Menu_Edit_Advanced, 0},
    { 0,                2, menuCopyAsHexString,          wxT("menuCopyAsHexString"),          _("Copy As &Hex String"),                     wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Copy the selection as hex-string")},
    { 0,                2, menuCopyAsHexStringWithSpace, wxT("menuCopyAsHexStringWithSpace"), _("Copy As He&x String with Space"),          wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Copy the selection as hex-string with space")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { ecIncreaseIndent, 2, menuIncreaseIndent,           wxT("menuIncreaseIndent"),           _("&Increase Indent"),                        wxT(""),             wxITEM_NORMAL,    indent_xpm_idx,    0,                     _("Increase the indent of seleted lines")},
    { ecDecreaseIndent, 2, menuDecreaseIndent,           wxT("menuDecreaseIndent"),           _("&Decrease Indent"),                        wxT("Shift-TAB"),    wxITEM_NORMAL,    unindent_xpm_idx,  0,                     _("Decrease the indent of seleted lines")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { ecComment,        2, menuComment,                  wxT("menuComment"),                  _("&Comment"),                                wxT("Ctrl-M"),       wxITEM_NORMAL,    comment_xpm_idx,   0,                     _("Comment out the selected lines")},
    { ecUncomment,      2, menuUncomment,                wxT("menuUncomment"),                _("&Uncomment"),                              wxT("Ctrl-Shift-M"), wxITEM_NORMAL,    uncomment_xpm_idx, 0,                     _("Uncomment the selected lines")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { 0,                2, menuWordWrapToNewLine,        wxT("menuWordWrapToNewLine"),        _("WordWraps To NewLine Chars"),              wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Convert WordWraps to NewLine chars in the file or selection")},
    { 0,                2, menuNewLineToWordWrap,        wxT("menuNewLineToWordWrap"),        _("NewLine Chars To WordWraps"),              wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Convert NewLine chars to WordWraps in the selection")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { ecToUpperCase,    2, menuToUpperCase,              wxT("menuToUpperCase"),              _("To U&pperCase"),                           wxT("Ctrl-U"),       wxITEM_NORMAL,    -1,                0,                     _("Convert the selection to uppercase")},
    { ecToLowerCase,    2, menuToLowerCase,              wxT("menuToLowerCase"),              _("To L&owerCase"),                           wxT("Ctrl-Shift-U"), wxITEM_NORMAL,    -1,                0,                     _("Convert the selection to lowercase")},
    { ecInvertCase ,    2, menuInvertCase ,              wxT("menuInvertCase") ,              _("Inver&t Case"),                            wxT("Ctrl-Alt-U"),   wxITEM_NORMAL,    -1,                0,                     _("Invert the case of the selection")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { ecToHalfWidth,    2, menuToHalfWidth,              wxT("menuToHalfWidth"),              _("To H&alfwidth"),                           wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Convert the selection to halfwidth")},
    { 0,                2, menuToHalfWidthByOptions,     wxT("menuToHalfWidthByOptions"),     _("To Halfwidth by Options..."),              wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Convert the selection to halfwidth by options")},
    { ecToFullWidth,    2, menuToFullWidth,              wxT("menuToFullWidth"),              _("To &Fullwidth"),                           wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Convert the selection to fullwidth")},
    { 0,                2, menuToFullWidthByOptions,     wxT("menuToFullWidthByOptions"),     _("To Fullwidth by Options..."),              wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Convert the selection to fullwidth by options")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { 0,                2, menuTabToSpace,               wxT("menuTabToSpace"),               _("Tab Chars To Space Chars"),                wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Convert Tab chars to Space chars in the selection")},
    { 0,                2, menuSpaceToTab,               wxT("menuSpaceToTab"),               _("Space Chars To Tab Chars"),                wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Convert Space chars to Tab chars in the selection")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { 0,                2, menuTrimTrailingSpaces,       wxT("menuTrimTrailingSpaces"),       _("Tri&m Trailing Spaces"),                   wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Trim trailing spaces at the end of lines")},
    { 0,                1, menuSort,                     wxT("menuSort"),                     _("&Sort"),                                   0,                   wxITEM_NORMAL,    -1,                &g_Menu_Edit_Sort,     0},
    { 0,                2, menuSortAscending,            wxT("menuSortAscending"),            _("Sort Lines (&Ascending)"),                 wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Sort the selected or all lines in ascending order")},
    { 0,                2, menuSortDescending,           wxT("menuSortDescending"),           _("Sort Lines (&Descending)"),                wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Sort the selected or all lines in descending order")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { 0,                2, menuSortAscendingCase,        wxT("menuSortAscendingCase"),        _("Sort Lines (A&scending, CaseSensitive)"),  wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Sort lines in ascending order and with case-sensitive")},
    { 0,                2, menuSortDescendingCase,       wxT("menuSortDescendingCase"),       _("Sort Lines (D&escending, CaseSensitive)"), wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Sort lines in descending order and with case-sensitive")},
    { 0,                2, 0,                            0,                                   0,                                            0,                   wxITEM_SEPARATOR, -1,                0,                     0},
    { 0,                2, menuSortByOptions,            wxT("menuSortByOptions"),            _("Sort Lines by &Current Options"),          wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Sort the selected or all lines by using current options")},
    { 0,                2, menuSortOptions,              wxT("menuSortOptions"),              _("Sort &Options..."),                        wxT(""),             wxITEM_NORMAL,    -1,                0,                     _("Set the sort options")},

    // Search
    { 0, 0, 0, 0, _("&Search"), 0, wxITEM_NORMAL, 0, &g_Menu_Search, 0},
    { 0,            1, menuFind,                   wxT("menuFind"),                   _("&Find..."),                                        wxT("Ctrl-F"),       wxITEM_NORMAL,    find_xpm_idx,     0, _("Find a string")},
    { 0,            1, menuFindNext,               wxT("menuFindNext"),               _("Find &Next"),                                      wxT("F3"),           wxITEM_NORMAL,    findnext_xpm_idx, 0, _("Find next occurrence")},
    { 0,            1, menuFindPrevious,           wxT("menuFindPrevious"),           _("Find &Previous"),                                  wxT("Ctrl-F3"),      wxITEM_NORMAL,    findprev_xpm_idx, 0, _("Find previous occurrence")},
    { 0,            1, 0,                          0,                                 0,                                                    0,                   wxITEM_SEPARATOR, -1,               0, 0},
    { 0,            1, menuReplace,                wxT("menuReplace"),                _("&Replace..."),                                     wxT("Ctrl-H"),       wxITEM_NORMAL,    replace_xpm_idx,  0, _("Replace a string")},
    { 0,            1, 0,                          0,                                 0,                                                    0,                   wxITEM_SEPARATOR, -1,               0, 0},
    { 0,            1, menuFindInFiles,            wxT("menuFindInFiles"),            _("Fin&d/Replace in Files..."),                       wxT("Ctrl-Shift-F"), wxITEM_NORMAL,    -1,               0, _("Find or replace a string in files")},
    { 0,            1, menuShowFindInFilesResults, wxT("menuShowFindInFilesResults"), _("&Show/Hide the Results of Find/Replace in Files"), wxT("Ctrl-Shift-R"), wxITEM_NORMAL,    -1,               0, _("Show or hide the results of find or replace a string in files")},
    { 0,            1, 0,                          0,                                 0,                                                    0,                   wxITEM_SEPARATOR, -1,               0, 0},
    { 0, 1, menuToggleBookmark, wxT("menuToggleBookmark"), _("Toggle Bookmark"), wxT(""), wxITEM_NORMAL, -1, 0, _("Toggle a bookmark on the current line")},
    { 0, 1, menuNextBookmark, wxT("menuNextBookmark"), _("Next Bookmark"), wxT(""), wxITEM_NORMAL, -1, 0, _("Go to the next bookmark")},
    { 0, 1, menuPreviousBookmark, wxT("menuPreviousBookmark"), _("Previous Bookmark"), wxT(""), wxITEM_NORMAL, -1, 0, _("Go to the previous bookmark")},
    { 0, 1, menuClearBookmarks, wxT("menuClearBookmarks"), _("Clear Bookmarks"), wxT(""), wxITEM_NORMAL, -1, 0, _("Clear all bookmarks in this document")},
    { 0, 1, menuGotoAnything, wxT("menuGotoAnything"), _("Goto Anything..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Find a file, :line, @symbol or #text")},
    { 0, 1, menuGotoDefinition, wxT("menuGotoDefinition"), _("Goto Definition"), wxT("F12"), wxITEM_NORMAL, -1, 0, _("Find the definition of the symbol at the caret")},
    { 0, 1, menuGotoReferences, wxT("menuGotoReferences"), _("Goto References"), wxT("Shift-F12"), wxITEM_NORMAL, -1, 0, _("Find references to the symbol at the caret")},
    { 0, 1, menuProjectSymbols, wxT("menuProjectSymbols"), _("Goto Symbol in Project..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Find source symbols in the workspace")},
    { 0, 1, menuCancelIndex, wxT("menuCancelIndex"), _("Cancel Symbol Indexing"), wxT(""), wxITEM_NORMAL, -1, 0, _("Stop indexing until the next folder refresh")},
    { 0, 1, menuNavigateBack, wxT("menuNavigateBack"), _("Navigate Back"), wxT(""), wxITEM_NORMAL, -1, 0, _("Return to the previous location")},
    { 0, 1, menuNavigateForward, wxT("menuNavigateForward"), _("Navigate Forward"), wxT(""), wxITEM_NORMAL, -1, 0, _("Return to the next location")},
    { 0,            1, menuGoToLine,               wxT("menuGoToLine"),               _("&Go To Line..."),                                  wxT("Ctrl-G"),       wxITEM_NORMAL,    -1,               0, _("Go to the specified line")},
    { 0,            1, menuGoToPosition,           wxT("menuGoToPosition"),           _("G&o To Position..."),                              wxT("Ctrl-Shift-G"), wxITEM_NORMAL,    -1,               0, _("Go to the specified position")},
    { 0,            1, 0,                          0,                                 0,                                                    0,                   wxITEM_SEPARATOR, -1,               0, 0},
    { ecLeftBrace,  1, menuLeftBrace,              wxT("menuLeftBrace"),              _("Go To L&eft Brace"),                               wxT("Ctrl-["),       wxITEM_NORMAL,    -1,               0, _("Go to left brace")},
    { ecRightBrace, 1, menuRightBrace,             wxT("menuRightBrace"),             _("Go To R&ight Brace"),                              wxT("Ctrl-]"),       wxITEM_NORMAL,    -1,               0, _("Go to right brace")},

    // View
    { 0, 0, 0, 0, _("&View"), 0, wxITEM_NORMAL, 0, &g_Menu_View, 0},
    { 0,            1, menuEncoding,          wxT("menuEncoding"),          _("Encoding: "),           0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Encoding,     0},
    { 0,            2, menuAllEncodings,      wxT("menuAllEncodings"),      _("All Encodings"),        0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_AllEncodings, 0},
    { 0,            1, menuSyntax,            wxT("menuSyntax"),            _("Syntax Type: "),        0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Syntax,       0},
    { 0, 1, menuDocumentHighlighting, wxT("menuDocumentHighlighting"), _("Syntax highlighting for this tab"), 0, wxITEM_NORMAL, -1, &g_Menu_View_Highlighting, 0},
    { 0, 2, menuHighlightInherit, wxT("menuHighlightInherit"), _("Use language or global setting"), wxT(""), wxITEM_CHECK, -1, 0, _("Follow highlighting settings for this tab")},
    { 0, 2, menuHighlightBasic, wxT("menuHighlightBasic"), _("Basic"), wxT(""), wxITEM_CHECK, -1, 0, _("Use basic highlighting for this tab")},
    { 0, 2, menuHighlightFull, wxT("menuHighlightFull"), _("Full"), wxT(""), wxITEM_CHECK, -1, 0, _("Use full highlighting for this tab")},
    { 0, 2, menuHighlightOff, wxT("menuHighlightOff"), _("Off"), wxT(""), wxITEM_CHECK, -1, 0, _("Turn off syntax highlighting for this tab")},
    { 0,            1, 0,                     0,                            0,                         0,                   wxITEM_SEPARATOR, -1,                 0,                         0},
    { 0,            1, menuFontName,          wxT("menuFontName"),          _("Font Name: "),          0,                   wxITEM_NORMAL,    fontname_xpm_idx,   &g_Menu_View_FontName,     0},
    { 0,            2, menuFont0,             wxT("menuFont0"),             _("[@]"),                  0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Font0,        0},
    { 0,            2, menuFont1,             wxT("menuFont1"),             _("[ABCDE]"),              0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Font1,        0},
    { 0,            2, menuFont2,             wxT("menuFont2"),             _("[FGHIJ]"),              0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Font2,        0},
    { 0,            2, menuFont3,             wxT("menuFont3"),             _("[KLMNO]"),              0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Font3,        0},
    { 0,            2, menuFont4,             wxT("menuFont4"),             _("[PQRST]"),              0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Font4,        0},
    { 0,            2, menuFont5,             wxT("menuFont5"),             _("[UVWXYZ]"),             0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Font5,        0},
    { 0,            2, menuFont6,             wxT("menuFont6"),             _("[other]"),              0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_Font6,        0},

    { 0,            1, menuFontSize,          wxT("menuFontSize"),          _("Font Size: "),          0,                   wxITEM_NORMAL,    fontsize_xpm_idx,   &g_Menu_View_FontSize,     0},
    { 0,            2, menuFontSize1,         wxT("menuFontSize1"),         wxT(" 1 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         _("Set font point-size")},
    { 0,            2, menuFontSize1+ 1,      wxT("menuFontSize2"),         wxT(" 2 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+ 2,      wxT("menuFontSize3"),         wxT(" 3 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+ 3,      wxT("menuFontSize4"),         wxT(" 4 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+ 4,      wxT("menuFontSize5"),         wxT(" 5 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+ 5,      wxT("menuFontSize6"),         wxT(" 6 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+ 6,      wxT("menuFontSize7"),         wxT(" 7 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+ 7,      wxT("menuFontSize8"),         wxT(" 8 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+ 8,      wxT("menuFontSize9"),         wxT(" 9 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+ 9,      wxT("menuFontSize10"),        wxT(" 10 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+10,      wxT("menuFontSize11"),        wxT(" 11 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+11,      wxT("menuFontSize12"),        wxT(" 12 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+12,      wxT("menuFontSize13"),        wxT(" 13 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+13,      wxT("menuFontSize14"),        wxT(" 14 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+14,      wxT("menuFontSize15"),        wxT(" 15 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+15,      wxT("menuFontSize16"),        wxT(" 16 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+16,      wxT("menuFontSize17"),        wxT(" 17 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+17,      wxT("menuFontSize18"),        wxT(" 18 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+18,      wxT("menuFontSize19"),        wxT(" 19 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+19,      wxT("menuFontSize20"),        wxT(" 20 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+20,      wxT("menuFontSize21"),        wxT(" 21 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+21,      wxT("menuFontSize22"),        wxT(" 22 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+22,      wxT("menuFontSize23"),        wxT(" 23 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+23,      wxT("menuFontSize24"),        wxT(" 24 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+24,      wxT("menuFontSize25"),        wxT(" 25 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+25,      wxT("menuFontSize26"),        wxT(" 26 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+26,      wxT("menuFontSize27"),        wxT(" 27 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+27,      wxT("menuFontSize28"),        wxT(" 28 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+28,      wxT("menuFontSize29"),        wxT(" 29 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+29,      wxT("menuFontSize30"),        wxT(" 30 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+30,      wxT("menuFontSize31"),        wxT(" 31 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+31,      wxT("menuFontSize32"),        wxT(" 32 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+32,      wxT("menuFontSize33"),        wxT(" 33 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+33,      wxT("menuFontSize34"),        wxT(" 34 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+34,      wxT("menuFontSize35"),        wxT(" 35 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+35,      wxT("menuFontSize36"),        wxT(" 36 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+36,      wxT("menuFontSize37"),        wxT(" 37 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+37,      wxT("menuFontSize38"),        wxT(" 38 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+38,      wxT("menuFontSize39"),        wxT(" 39 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+39,      wxT("menuFontSize40"),        wxT(" 40 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+40,      wxT("menuFontSize41"),        wxT(" 41 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+41,      wxT("menuFontSize42"),        wxT(" 42 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+42,      wxT("menuFontSize43"),        wxT(" 43 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+43,      wxT("menuFontSize44"),        wxT(" 44 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+44,      wxT("menuFontSize45"),        wxT(" 45 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+45,      wxT("menuFontSize46"),        wxT(" 46 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+46,      wxT("menuFontSize47"),        wxT(" 47 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+47,      wxT("menuFontSize48"),        wxT(" 48 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+48,      wxT("menuFontSize49"),        wxT(" 49 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+49,      wxT("menuFontSize50"),        wxT(" 50 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+50,      wxT("menuFontSize51"),        wxT(" 51 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+51,      wxT("menuFontSize52"),        wxT(" 52 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+52,      wxT("menuFontSize53"),        wxT(" 53 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+53,      wxT("menuFontSize54"),        wxT(" 54 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+54,      wxT("menuFontSize55"),        wxT(" 55 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+55,      wxT("menuFontSize56"),        wxT(" 56 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+56,      wxT("menuFontSize57"),        wxT(" 57 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+57,      wxT("menuFontSize58"),        wxT(" 58 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+58,      wxT("menuFontSize59"),        wxT(" 59 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+59,      wxT("menuFontSize60"),        wxT(" 60 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+60,      wxT("menuFontSize61"),        wxT(" 61 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+61,      wxT("menuFontSize62"),        wxT(" 62 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+62,      wxT("menuFontSize63"),        wxT(" 63 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+63,      wxT("menuFontSize64"),        wxT(" 64 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+64,      wxT("menuFontSize65"),        wxT(" 65 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+65,      wxT("menuFontSize66"),        wxT(" 66 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+66,      wxT("menuFontSize67"),        wxT(" 67 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+67,      wxT("menuFontSize68"),        wxT(" 68 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+68,      wxT("menuFontSize69"),        wxT(" 69 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+69,      wxT("menuFontSize70"),        wxT(" 70 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+70,      wxT("menuFontSize71"),        wxT(" 71 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},
    { 0,            2, menuFontSize1+71,      wxT("menuFontSize72"),        wxT(" 72 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set font point-size")},

    { 0,            1, menuSetFont,           wxT("menuSetFont"),           _("Set Font..."),          wxT(""),             wxITEM_NORMAL,    font_xpm_idx,       0,                         _("Change font settings")},
    { 0,            1, menuFixedWidthMode,    wxT("menuFixedWidthMode"),    _("&Fixed Width Mode"),    wxT("Ctrl-Alt-F"),   wxITEM_CHECK,     -1,                 0,                         _("Set/Unset the font with Fixed Width")},

    { 0,            1, menuTabColumn,         wxT("menuTabColumn"),         _("Tab Column: "),         0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_TabColumn,    0},
    { 0,            2, menuTabColumn1,        wxT("menuTabColumn1"),        wxT(" 1 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         _("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 1,     wxT("menuTabColumn2"),        wxT(" 2 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 2,     wxT("menuTabColumn3"),        wxT(" 3 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 3,     wxT("menuTabColumn4"),        wxT(" 4 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 4,     wxT("menuTabColumn5"),        wxT(" 5 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 5,     wxT("menuTabColumn6"),        wxT(" 6 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 6,     wxT("menuTabColumn7"),        wxT(" 7 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 7,     wxT("menuTabColumn8"),        wxT(" 8 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 8,     wxT("menuTabColumn9"),        wxT(" 9 "),                0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+ 9,     wxT("menuTabColumn10"),       wxT(" 10 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+10,     wxT("menuTabColumn11"),       wxT(" 11 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+11,     wxT("menuTabColumn12"),       wxT(" 12 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+12,     wxT("menuTabColumn13"),       wxT(" 13 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+13,     wxT("menuTabColumn14"),       wxT(" 14 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+14,     wxT("menuTabColumn15"),       wxT(" 15 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},
    { 0,            2, menuTabColumn1+15,     wxT("menuTabColumn16"),       wxT(" 16 "),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set column of Tab char")},

    { 0,            1, menuLineSpacing,       wxT("menuLineSpacing"),       _("Line Spacing: "),       0,                   wxITEM_NORMAL,    -1,                 &g_Menu_View_LineSpacing,  0},
    { 0,            2, menuLineSpacing100,    wxT("menuLineSpacing100"),    wxT("100%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         _("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 1, wxT("menuLineSpacing105"),    wxT("105%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 2, wxT("menuLineSpacing110"),    wxT("110%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 3, wxT("menuLineSpacing115"),    wxT("115%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 4, wxT("menuLineSpacing120"),    wxT("120%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 5, wxT("menuLineSpacing125"),    wxT("125%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 6, wxT("menuLineSpacing130"),    wxT("130%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 7, wxT("menuLineSpacing135"),    wxT("135%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 8, wxT("menuLineSpacing140"),    wxT("140%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+ 9, wxT("menuLineSpacing145"),    wxT("145%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+10, wxT("menuLineSpacing150"),    wxT("150%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+11, wxT("menuLineSpacing155"),    wxT("155%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+12, wxT("menuLineSpacing160"),    wxT("160%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+13, wxT("menuLineSpacing165"),    wxT("165%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+14, wxT("menuLineSpacing170"),    wxT("170%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+15, wxT("menuLineSpacing175"),    wxT("175%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+16, wxT("menuLineSpacing180"),    wxT("180%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+17, wxT("menuLineSpacing185"),    wxT("185%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+18, wxT("menuLineSpacing190"),    wxT("190%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+19, wxT("menuLineSpacing195"),    wxT("195%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+20, wxT("menuLineSpacing200"),    wxT("200%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+21, wxT("menuLineSpacing205"),    wxT("205%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+22, wxT("menuLineSpacing210"),    wxT("210%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+23, wxT("menuLineSpacing215"),    wxT("215%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+24, wxT("menuLineSpacing220"),    wxT("220%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+25, wxT("menuLineSpacing225"),    wxT("225%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+26, wxT("menuLineSpacing230"),    wxT("230%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+27, wxT("menuLineSpacing235"),    wxT("235%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+28, wxT("menuLineSpacing240"),    wxT("240%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+29, wxT("menuLineSpacing245"),    wxT("245%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},
    { 0,            2, menuLineSpacing100+30, wxT("menuLineSpacing250"),    wxT("250%"),               0,                   wxITEM_NORMAL,    -1,                 0,                         wxT("Set line spacing")},

    { 0,              1, 0,                     0,                            0,                         0,                   wxITEM_SEPARATOR, -1,                 0,                         0},
    { 0, 1, menuWordWrap, wxT("menuWordWrap"), _("&Word Wrap"), 0, wxITEM_NORMAL, -1, &g_Menu_View_WordWrap, 0},
    { ecNoWrap,       2, menuNoWrap,            wxT("menuNoWrap"),            _("&No Wrap"),             wxT("Ctrl-Q"),       wxITEM_CHECK,     nowrap_xpm_idx,     0,                         _("Do not wrap lines")},
    { ecWrapByWindow, 2, menuWrapByWindow,      wxT("menuWrapByWindow"),      _("Wrap By &Window"),      wxT("Ctrl-W"),       wxITEM_CHECK,     wrapbywin_xpm_idx,  0,                         _("Wrap the lines by the window width")},
    { ecWrapByColumn, 2, menuWrapByColumn,      wxT("menuWrapByColumn"),      _("Wrap By Column"),       wxT("Ctrl-E"),       wxITEM_CHECK,     wrapbycol_xpm_idx,  0,                         _("Wrap the lines by the specified Max Columns")},
    { 0, 1, menuLineMarkers, wxT("menuLineMarkers"), _("Line Numbers and &Markers"), 0, wxITEM_NORMAL, -1, &g_Menu_View_LineMarkers, 0},
    { 0,              2, menuDisplayLineNumber, wxT("menuDisplayLineNumber"), _("&Display Line Number"), wxT("Ctrl-Alt-D"),   wxITEM_CHECK,     -1,                 0,                         _("Display the Line Numbers")},
    { 0,              2, menuShowEndOfLine,     wxT("menuShowEndOfLine"),     _("Show End Of Line"),     wxT("Ctrl-Alt-L"),   wxITEM_CHECK,     -1,                 0,                         _("Show the sign of EndOfLine")},
    { 0,              2, menuShowTabChar,       wxT("menuShowTabChar"),       _("Show Tab Char"),        wxT("Ctrl-Alt-T"),   wxITEM_CHECK,     -1,                 0,                         _("Show the sign of Tab char")},
    { 0,              2, menuShowSpaceChar,     wxT("menuShowSpaceChar"),     _("Show Space Char"),      wxT("Ctrl-Alt-S"),   wxITEM_CHECK,     -1,                 0,                         _("Show the sign of Space char")},
    { 0, 2, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},
    { 0,              2, menuMarkActiveLine,    wxT("menuMarkActiveLine"),    _("Mark Active Line"),     wxT(""),             wxITEM_CHECK,     -1,                 0,                         _("Mark the current line")},
    { 0,              2, menuMarkBracePair,     wxT("menuMarkBracePair"),     _("Mark Brace Pair"),      wxT(""),             wxITEM_CHECK,     -1,                 0,                         _("Mark the BracePair under the caret")},
    { 0, 1, menuChangeTracking, wxT("menuChangeTracking"), _("Change T&racking"), 0, wxITEM_NORMAL, -1, &g_Menu_View_ChangeTracking, 0},
    { 0, 2, menuIncrementalDiff, wxT("menuIncrementalDiff"), _("Incremental Diff"), wxT(""), wxITEM_CHECK, -1, 0, _("Show changes next to line numbers")},
    { 0, 2, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},
    { 0, 2, menuDiffDisk, wxT("menuDiffDisk"), _("Diff Against Disk"), wxT(""), wxITEM_CHECK, -1, 0, _("Compare edits to the saved file")},
    { 0, 2, menuDiffHead, wxT("menuDiffHead"), _("Diff Against Git HEAD"), wxT(""), wxITEM_CHECK, -1, 0, _("Compare edits to the current commit")},
    { 0, 2, menuDiffIndex, wxT("menuDiffIndex"), _("Diff Against Git Index"), wxT(""), wxITEM_CHECK, -1, 0, _("Compare edits to the staged file")},
    { 0, 1, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},

    { 0, 1, menuAppearance, wxT("menuAppearance"), _("&Appearance"), 0, wxITEM_NORMAL, -1, &g_Menu_View_Appearance, 0},
    { 0, 2, menuDarkTheme, wxT("menuDarkTheme"), _("Dark Theme"), wxT(""), wxITEM_CHECK, -1, 0, _("Use dark colors for the editor and workspace")},
    { 0, 2, menuHighContrast, wxT("menuHighContrast"), _("High Contrast Theme"), wxT(""), wxITEM_CHECK, -1, 0, _("Use a black background and brighter syntax and panel colors")},
    { 0, 2, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},
    { 0, 2, menuSideBar, wxT("menuSideBar"), _("Side Bar"), wxT(""), wxITEM_CHECK, -1, 0, _("Show or hide the folder tree")},
    { 0, 2, menuFocusSideBar, wxT("menuFocusSideBar"), _("Focus Side Bar"), wxT(""), wxITEM_NORMAL, -1, 0, _("Move focus to the folder tree")},
    { 0, 2, menuMinimap, wxT("menuMinimap"), _("Minimap"), wxT(""), wxITEM_CHECK, -1, 0, _("Show or hide the document overview")},
    { 0, 2, menuDisplayOptions, wxT("menuDisplayOptions"), _("Display settings..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Appearance and display")},
    { 0, 1, menuViewGroups, wxT("menuViewGroups"), _("Views and Tab &Groups"), 0, wxITEM_NORMAL, -1, &g_Menu_View_ViewGroups, 0},
    { 0, 2, menuSplitView, wxT("menuSplitView"), _("Split View"), wxT("Ctrl-Alt-2"), wxITEM_NORMAL, -1, 0, _("Show two views of the current document")},
    { 0, 2, menuAddView, wxT("menuAddView"), _("Add View"), wxT(""), wxITEM_NORMAL, -1, 0, _("Add a column for the same document")},
    { 0, 2, menuCloseView, wxT("menuCloseView"), _("Close View"), wxT(""), wxITEM_NORMAL, -1, 0, _("Close this view or the last view and its file")},
    { 0, 2, menuOtherView, wxT("menuOtherView"), _("Focus Other View"), wxT("Ctrl-Alt-0"), wxITEM_NORMAL, -1, 0, _("Edit in the other view")},
    { 0, 2, menuSingleView, wxT("menuSingleView"), _("Single View"), wxT("Ctrl-Alt-1"), wxITEM_NORMAL, -1, 0, _("Keep only the active view")},
    { 0, 2, 0, 0, 0, 0, wxITEM_SEPARATOR, -1, 0, 0},
    { 0, 2, menuGroupRight, wxT("menuGroupRight"), _("Move Tab to New Group on Right"), wxT(""), wxITEM_NORMAL, -1, 0, _("Split this tab into a group on the right")},
    { 0, 2, menuGroupBelow, wxT("menuGroupBelow"), _("Move Tab to New Group Below"), wxT(""), wxITEM_NORMAL, -1, 0, _("Split this tab into a group below")},
    { 0, 2, menuMergeGroups, wxT("menuMergeGroups"), _("Merge Tab Groups"), wxT(""), wxITEM_NORMAL, -1, 0, _("Bring all tabs into a single group")},
    { 0, 1, menuFullScreen, wxT("menuFullScreen"), _("Full Screen"), wxT("F11"), wxITEM_CHECK, -1, 0, _("Toggle full screen and keep the workspace visible")},
    { 0, 1, menuFocusMode, wxT("menuFocusMode"), _("Distraction Free Mode"), wxT("Shift-F11"), wxITEM_CHECK, -1, 0, _("Hide the workspace and center the editor")},
    { 0,              1, 0,                     0,                            0,                         0,                   wxITEM_SEPARATOR, -1,                 0,                         0},
    { ecTextMode,     1, menuTextMode,          wxT("menuTextMode"),          _("&Text Mode"),           wxT("Alt-1"),        wxITEM_CHECK,     textmode_xpm_idx,   0,                         _("Change the editing mode to Text-Mode")},
    { ecColumnMode,   1, menuColumnMode,        wxT("menuColumnMode"),        _("&Column Mode"),         wxT("Alt-2"),        wxITEM_CHECK,     columnmode_xpm_idx, 0,                         _("Change the editing mode to Column-Mode")},
    { ecHexMode,      1, menuHexMode,           wxT("menuHexMode"),           _("&Hex Mode"),            wxT("Alt-3"),        wxITEM_CHECK,     hexmode_xpm_idx,    0,                         _("Change the editing mode to Hex-Mode")},

    // Tools
    { 0, 0, 0, 0, _("&Tools"), 0, wxITEM_NORMAL, 0, &g_Menu_Tools, 0},
    { 0, 1, menuBuild, wxT("menuBuild"), _("Build..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Choose and run a project build command")},
    { 0, 1, menuCancelBuild, wxT("menuCancelBuild"), _("Cancel Build"), wxT(""), wxITEM_NORMAL, -1, 0, _("Stop the current project build")},
    { 0, 1, menuBuildOutput, wxT("menuBuildOutput"), _("Show Build Output"), wxT(""), wxITEM_NORMAL, -1, 0, _("Show the last build output")},
    { 0, 1, menuNextBuildError, wxT("menuNextBuildError"), _("Next Build Error"), wxT(""), wxITEM_NORMAL, -1, 0, _("Jump to the next build diagnostic")},
    { 0, 1, menuPreviousBuildError, wxT("menuPreviousBuildError"), _("Previous Build Error"), wxT(""), wxITEM_NORMAL, -1, 0, _("Jump to the previous build diagnostic")},
    { 0, 1, menuConfigureExternal, wxT("menuConfigureExternal"), _("Configure External Commands..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Edit personal commands for selected text")},
    { 0, 1, menuRunExternal, wxT("menuRunExternal"), _("Run External Command..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Send selected text to a trusted program")},
    { 0, 1, menuCancelExternal, wxT("menuCancelExternal"), _("Cancel External Command"), wxT(""), wxITEM_NORMAL, -1, 0, _("Stop the current external text command")},
    { 0, 1, menuExternalOutput, wxT("menuExternalOutput"), _("Show Command Output"), wxT(""), wxITEM_NORMAL, -1, 0, _("Show the last external command output")},
    { 0, 1, menuContextShortcuts, wxT("menuContextShortcuts"), _("Context Shortcuts..."), wxT(""), wxITEM_NORMAL, -1, 0, _("Set shortcuts and two-key sequences for editing contexts")},
    { 0, 1, menuEditingSettings, wxT("menuEditingSettings"), _("Editing Settings..."), wxT(""), wxITEM_NORMAL, -1, 0, _("View and override settings by language, project or document")},
    { 0,               1, menuOptions,            wxT("menuOptions"),            _("&Options..."),                                   wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Change the configuration")},
    { 0, 1, menuCommandPalette, wxT("menuCommandPalette"), _("Command &Palette..."), wxT("Ctrl-Shift-P"), wxITEM_NORMAL, -1, 0, _("Find and run a command")},
    { 0, 1, menuSublimeNavigation, wxT("menuSublimeNavigation"), _("Sublime &Navigation Shortcuts"), wxT(""), wxITEM_CHECK, -1, 0, _("Switch navigation shortcuts")},
    { 0,               1, menuHighlighting,       wxT("menuHighlighting"),       _("&Syntax Highlighting Settings..."),              wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Change syntax highlighting settings")},
#ifdef __WXMSW__
    { 0,               1, menuFileAssociation,    wxT("menuFileAssociation"),    _("&File Type Associations..."),                    wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Change file type associations")},
#endif
    { 0,               1, 0,                      0,                             0,                                                  0,             wxITEM_SEPARATOR, -1, 0,                                0},
    { 0,               1, menuByteOrderMark,      wxT("menuByteOrderMark"),      _("Has Unicode BOM (Byte-Order Mark)"),             0,             wxITEM_NORMAL,    -1, &g_Menu_Tools_BOM,                0},
    { 0,               2, menuToggleBOM,          wxT("menuToggleBOM"),          _("Add/Remove BOM"),                                wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Add/Remove Unicode BOM")},
    { 0,               1, 0,                      0,                             0,                                                  0,             wxITEM_SEPARATOR, -1, 0,                                0},
    { 0,               1, menuNewLineChar,        wxT("menuNewLineChar"),        _("NewLine Char (File Format): "),                  0,             wxITEM_NORMAL,    -1, &g_Menu_Tools_NewLineChar,        0},
    { 0,               2, menuConvertToDOS,       wxT("menuConvertToDOS"),       _("Convert To CRLF/0D0A (&DOS)"),                   wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Convert the file format to DOS format")},
    { 0,               2, menuConvertToMAC,       wxT("menuConvertToMAC"),       _("Convert To CR/0D (&MAC)"),                       wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Convert the file format to MAC format")},
    { 0,               2, menuConvertToUNIX,      wxT("menuConvertToUNIX"),      _("Convert To LF/0A (&UNIX)"),                      wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Convert the file format to UNIX format")},
    { 0,               1, menuInsertNewLineChar,  wxT("menuInsertNewLineChar"),  _("Press Enter to Insert NewLine Char: "),          0,             wxITEM_NORMAL,    -1, &g_Menu_Tools_InsertNewLineChar,  0},
    { 0,               2, menuInsertDOS,          wxT("menuInsertDOS"),          _("Insert CRLF/0D0A (&DOS)"),                       wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Insert CR&LF chars when pressing Enter key")},
    { 0,               2, menuInsertMAC,          wxT("menuInsertMAC"),          _("Insert CR/0D (&MAC)"),                           wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Insert CR char when pressing Enter key")},
    { 0,               2, menuInsertUNIX,         wxT("menuInsertUNIX"),         _("Insert LF/0A (&UNIX)"),                          wxT(""),       wxITEM_NORMAL,    -1, 0,                                _("Insert LF char when pressing Enter key")},
    { 0,               1, 0,                      0,                             0,                                                  0,             wxITEM_SEPARATOR, -1, 0,                                0},
    { 0,               1, menuConvertEncoding,    wxT("menuConvertEncoding"),    _("Convert File &Encoding..."),                     0,             wxITEM_NORMAL,    -1, 0,                                _("Convert to the specified encoding")},
    { 0,               1, 0,                      0,                             0,                                                  0,             wxITEM_SEPARATOR, -1, 0,                                0},
    { 0,               1, menuConvertChineseChar,     wxT("menuConvertChineseChar"),     _("Convert &Chinese Char"),                                 0,             wxITEM_NORMAL,    -1, &g_Menu_Tools_ConvertChineseChar, 0},
    { 0,               2, menuSimp2TradChinese,       wxT("menuSimp2TradChinese"),       _("File: Simplified Chinese to &Traditional Chinese"),      0,             wxITEM_NORMAL,    -1, 0,                                _("Convert simplified Chinese chars to traditional Chinese chars in the file")},
    { 0,               2, menuTrad2SimpChinese,       wxT("menuTrad2SimpChinese"),       _("File: Traditional Chinese to &Simplified Chinese"),      0,             wxITEM_NORMAL,    -1, 0,                                _("Convert traditional Chinese chars to simplified Chinese chars in the file")},
    { 0,               2, menuKanji2TradChinese,      wxT("menuKanji2TradChinese"),      _("File: Japanese Kanji to Tr&aditional Chinese"),          0,             wxITEM_NORMAL,    -1, 0,                                _("Convert Japanese Kanji to traditional Chinese chars in the file")},
    { 0,               2, menuKanji2SimpChinese,      wxT("menuKanji2SimpChinese"),      _("File: Japanese Kanji to Si&mplified Chinese"),           0,             wxITEM_NORMAL,    -1, 0,                                _("Convert Japanese Kanji to simplified Chinese chars in the file")},
    { 0,               2, menuChinese2Kanji,          wxT("menuChinese2Kanji"),          _("File: Chinese to &Japanese Kanji"),                      0,             wxITEM_NORMAL,    -1, 0,                                _("Convert Chinese chars to Japanese Kanji in the file")},
    { 0,               2, 0,                          0,                                 0,                                                          0,             wxITEM_SEPARATOR, -1, 0,                                0},
    { 0,               2, menuSimp2TradClipboard,     wxT("menuSimp2TradClipboard"),     _("Clipboard: Simplified Chinese to T&raditional Chinese"), 0,             wxITEM_NORMAL,    -1, 0,                                _("Convert simplified Chinese chars to traditional Chinese chars in the clipboard")},
    { 0,               2, menuTrad2SimpClipboard,     wxT("menuTrad2SimpClipboard"),     _("Clipboard: Traditional Chinese to S&implified Chinese"), 0,             wxITEM_NORMAL,    -1, 0,                                _("Convert traditional Chinese chars to simplified Chinese chars in the clipboard")},
    { 0,               2, menuKanji2TradClipboard,    wxT("menuKanji2TradClipboard"),    _("Clipboard: Japanese Kanji to Tra&ditional Chinese"),     0,             wxITEM_NORMAL,    -1, 0,                                _("Convert Japanese Kanji to traditional Chinese chars in the clipboard")},
    { 0,               2, menuKanji2SimpClipboard,    wxT("menuKanji2SimpClipboard"),    _("Clipboard: Japanese Kanji to Sim&plified Chinese"),      0,             wxITEM_NORMAL,    -1, 0,                                _("Convert Japanese Kanji to simplified Chinese chars in the clipboard")},
    { 0,               2, menuChinese2KanjiClipboard, wxT("menuChinese2KanjiClipboard"), _("Clipboard: Chinese to Japanese &Kanji"),                 0,             wxITEM_NORMAL,    -1, 0,                                _("Convert Chinese chars to Japanese Kanji in the clipboard")},
    { 0,               1, 0,                      0,                             0,                                                  0,             wxITEM_SEPARATOR, -1, 0,                                0},
    { 0,               1, menuWordCount,          wxT("menuWordCount"),          _("&Word Count"),                                   0,             wxITEM_NORMAL,    -1, 0,                                _("Count the words and chars of the file or selection")},

    // Window
    { 0, 0, 0, 0, _("&Window"), 0, wxITEM_NORMAL, 0, &g_Menu_Window, 0},
    { ecToggleWindow, 1, menuToggleWindow,   wxT("menuToggleWindow"),   _("&Toggle Window"),   wxT("Ctrl-TAB"), wxITEM_NORMAL, -1, 0, _("Switch to the previous active window")},
    { 0,              1, menuPreviousWindow, wxT("menuPreviousWindow"), _("&Previous Window"), wxT("F5"),       wxITEM_NORMAL, -1, 0, _("Activate the previous window")},
    { 0,              1, menuNextWindow,     wxT("menuNextWindow"),     _("&Next Window"),     wxT("F6"),       wxITEM_NORMAL, -1, 0, _("Activate the next window")},

    // Help
    { 0, 0, 0, 0, _("&Help"), 0, wxITEM_NORMAL, 0, &g_Menu_Help, 0},
    { 0, 1, menuUserManual, wxT("menuUserManual"), _("&User Manual"), wxT("F1"), wxITEM_NORMAL, -1, 0, _("Open the offline user manual")},
    { 0, 1, menuAbout, wxT("menuAbout"), _("&About MadEdit Nova..."), wxT(""),       wxITEM_NORMAL, madedit_nova_menu_xpm_idx, 0, wxT("")},
    // end menu

    // begin editor
    { ecLeft,      -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Move caret left one char")},
    { ecRight,     -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Move caret right one char")},
    { ecUp,        -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Move caret up one line")},
    { ecDown,      -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Move caret down one line")},
    { ecBeginLine, -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to begin of line")},
    { ecEndLine,   -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to end of line")},
    { ecBeginDoc,  -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to begin of document")},
    { ecEndDoc,    -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to end of document")},
    { ecPrevPage,  -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to previous page")},
    { ecNextPage,  -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to next page")},
    { ecPrevWord,  -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to previous word")},
    { ecNextWord,  -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to next word")},

    { ecSelLeft,       -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Move caret left one char and select")},
    { ecSelRight,      -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Move caret right one char and select")},
    { ecSelUp,         -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Move caret up one line and select")},
    { ecSelDown,       -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Move caret down one line and select")},
    { ecSelBeginLine,  -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to begin of line and select")},
    { ecSelEndLine,    -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to end of line and select")},
    { ecSelBeginDoc,   -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to begin of document and select")},
    { ecSelEndDoc,     -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to end of document and select")},
    { ecSelPrevPage,   -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to previous page and select")},
    { ecSelNextPage,   -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to next page and select")},
    { ecSelPrevWord,   -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to previous word and select")},
    { ecSelNextWord,   -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to next word and select")},
    { ecSelLeftBrace,  -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to left brace and select")},
    { ecSelRightBrace, -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Go to right brace and select")},

    { ecScrollLineUp,   -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Scroll text up one line")},
    { ecScrollLineDown, -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Scroll text down one line")},
    { ecScrollPageUp,   -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Scroll text up one page")},
    { ecScrollPageDown, -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Scroll text down one page")},
    { ecScrollLeft,     -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Scroll text left")},
    { ecScrollRight,    -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Scroll text right")},

    { ecReturn,         -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Insert one NewLine char")},
    { ecReturnNoIndent, -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Insert one NewLine char without indentation")},
    { ecTab,            -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Insert one Tab char or indent lines")},
    { ecBackSpace,      -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Delete one char to the left of the caret")},

    { ecToggleInsertMode, -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, _("Toggle Insert/Overwrite Mode")},

    // end editor
    { -1, -1, 0, 0, 0, 0, wxITEM_NORMAL , -1, 0, 0},
};

// restore the definition of _(s)
#undef _
#define _(s)    wxGetTranslation(_T(s))
//==========================================================

void LoadDefaultSettings(wxConfigBase *m_Config)
{
    m_Config->SetPath(wxT("/MadEdit"));

    long templong, x,y;
    bool tempbool;
    wxString tempstr;

    long orien;
    m_Config->Read(wxT("PageOrientation"), &orien, wxPORTRAIT);
    g_PageSetupData->GetPrintData().SetOrientation(static_cast<wxPrintOrientation>(orien));

    wxSize psize=g_PageSetupData->GetPaperSize();
    m_Config->Read(wxT("PagePaperSizeW"), &psize.x);
    m_Config->Read(wxT("PagePaperSizeH"), &psize.y);
    if(orien!=wxPORTRAIT)
    {
        long tmp=psize.x;
        psize.x=psize.y;
        psize.y=tmp;
    }
    g_PageSetupData->SetPaperSize(psize);

    m_Config->Read(wxT("PageLeftMargin"), &x, 20);
    m_Config->Read(wxT("PageTopMargin"), &y, 30);
    g_PageSetupData->SetMarginTopLeft(wxPoint(x,y));
    m_Config->Read(wxT("PageRightMargin"), &x, 20);
    m_Config->Read(wxT("PageBottomMargin"), &y, 30);
    g_PageSetupData->SetMarginBottomRight(wxPoint(x,y));


    m_Config->Read(wxT("PrintSyntax"), &tempbool, false);
    m_Config->Read(wxT("PrintLineNumber"), &tempbool, true);
    m_Config->Read(wxT("PrintEndOfLine"), &tempbool, false);
    m_Config->Read(wxT("PrintTabChar"), &tempbool, false);
    m_Config->Read(wxT("PrintSpaceChar"), &tempbool, false);

    m_Config->Read(wxT("PrintOffsetHeader"), &templong, 2);

    m_Config->Read(wxT("PrintPageHeader"), &tempbool, true);
    m_Config->Read(wxT("PageHeaderLeft"), &tempstr, wxT("%f"));
    m_Config->Read(wxT("PageHeaderCenter"), &tempstr, wxEmptyString);
    m_Config->Read(wxT("PageHeaderRight"), &tempstr, wxT("%n/%s"));

    m_Config->Read(wxT("PrintPageFooter"), &tempbool, true);
    m_Config->Read(wxT("PageFooterLeft"), &tempstr, wxEmptyString);
    m_Config->Read(wxT("PageFooterCenter"), &tempstr, wxEmptyString);
    m_Config->Read(wxT("PageFooterRight"), &tempstr, wxT("%d %t"));

    m_Config->SetPath(wxT("/FileCaretPos"));
    g_FileCaretPosManager.Load(m_Config);
}


static bool CanEditSingleSelection();

MadEditFrame::MadEditFrame( wxWindow *parent, wxWindowID id, const wxString &title, const wxPoint &position, const wxSize& size, long style )
    : wxFrame( parent, id, title, position, size, style)
{
#ifndef __WXMSW__
    wxConvFileName=&MadConvFileNameObj;
#endif

    this->SetWindowStyleFlag(this->GetWindowStyleFlag() & ~wxTAB_TRAVERSAL);

    Bind(wxEVT_UPDATE_UI, [](wxUpdateUIEvent &event) {
        auto *edit = g_ActiveMadEdit;
        bool enabled = edit && edit->GetEditMode() == emTextMode && edit->IsTextFile();
        if (enabled && event.GetId() >= menuDuplicateLines)
            enabled = !edit->IsReadOnly() && !edit->MultipleSelections() &&
                      (event.GetId() != menuToggleComment || edit->HasLineComment());
        if (enabled && event.GetId() == menuRemoveSelection) enabled = bool(edit->MultipleSelections());
        if (enabled && event.GetId() == menuSplitLines) enabled = edit->IsSelected() || edit->MultipleSelections();
        event.Enable(enabled);
    }, menuSelectNext, menuToggleComment);
    Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        auto *edit = g_ActiveMadEdit;
        if (!edit) return;
        if (event.GetId() >= menuDuplicateLines) RecordEditorStep(edit, event.GetId(), true);
        switch (event.GetId())
        {
        case menuSelectNext: edit->SelectOccurrence(false); break;
        case menuSkipNext: edit->SelectOccurrence(true); break;
        case menuRemoveSelection: edit->RemovePrimary(); break;
        case menuSplitLines: edit->SplitLines(); break;
        case menuDuplicateLines: edit->EditLines(MadEdit::Lines::Duplicate); break;
        case menuMoveLinesUp: edit->EditLines(MadEdit::Lines::Up); break;
        case menuMoveLinesDown: edit->EditLines(MadEdit::Lines::Down); break;
        case menuJoinLines: edit->EditLines(MadEdit::Lines::Join); break;
        case menuToggleComment: edit->EditLines(MadEdit::Lines::Comment); break;
        }
    }, menuSelectNext, menuToggleComment);

    Bind(wxEVT_UPDATE_UI, [](wxUpdateUIEvent &event) {
        event.Enable(CanEditSingleSelection() && g_ActiveMadEdit->GetEditMode() == emTextMode &&
                     !g_ActiveMadEdit->IsSelected());
    }, menuCompleteWord, menuInsertSnippet);
    Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        auto *edit = g_ActiveMadEdit;
        if (!edit) return;
        const bool snippets = event.GetId() == menuInsertSnippet;
        struct Completions : MadQuickSource
        {
            std::map<wxString, wxString> choices;
            wxString result;
            MadQuickCandidates Query(const wxString &filter) override
            {
                MadQuickCandidates list{filter, {}};
                for (const auto &item : choices)
                    list.items.push_back({item.first, item.first, item.second.BeforeFirst('\n').Left(100), {}});
                return list;
            }
            void Confirm(const wxString &id) override { result = id; }
        } source;
        auto version = edit->Document().Version();
        auto pos = edit->GetCaretPosition();
        wxFileOffset from;
        source.choices = snippets ? edit->Completions(true, from) : m_Completion.Query(*edit, from);
        MadQuickPanel panel(this, snippets ? _("Insert Snippet") : _("Complete Word"), source);
        panel.Run();
        if (edit == g_ActiveMadEdit && !source.result.empty() && version == edit->Document().Version() &&
            pos == edit->GetCaretPosition() && !edit->IsSelected())
            edit->ExpandTemplate(from, source.choices.at(source.result), snippets);
    }, menuCompleteWord, menuInsertSnippet);

    Bind(wxEVT_UPDATE_UI, [](wxUpdateUIEvent &event) {
        auto *edit = g_ActiveMadEdit;
        event.Enable(edit && edit->GetEditMode() == emTextMode && edit->IsTextFile() &&
            (event.GetId() == menuFold ? !edit->MultipleSelections() : edit->HasFolds()));
    }, menuFold, menuUnfoldAll);
    Bind(wxEVT_MENU, [](wxCommandEvent &event) {
        if (!g_ActiveMadEdit) return;
        if (event.GetId() == menuFold) g_ActiveMadEdit->FoldBlock();
        else g_ActiveMadEdit->Unfold(event.GetId() == menuUnfoldAll);
    }, menuFold, menuUnfoldAll);

    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        event.Check(m_Recording);
        event.Enable(m_Recording || CanUseMacro());
    }, menuRecordMacro);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        event.Enable(!m_Recording && CanUseMacro() && !m_Macro.empty());
    }, menuReplayMacro);
    Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        if (!m_Recording && !CanUseMacro()) return;
        if (!m_Recording) m_Macro.clear();
        m_Recording = !m_Recording;
        SetStatusText(m_Recording ? _("Recording macro") : _("Macro recording stopped"));
    }, menuRecordMacro);
    Bind(wxEVT_MENU, [this](wxCommandEvent &) { RunMacro(); }, menuReplayMacro);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        event.Enable(!m_Playing && !m_Recording &&
            (event.GetId() == menuSaveMacro ? !m_Macro.empty() :
             event.GetId() == menuDeleteMacro || CanUseMacro()));
    }, menuSaveMacro, menuDeleteMacro);
    Bind(wxEVT_MENU, &MadEditFrame::OnNamedMacro, this, menuSaveMacro, menuDeleteMacro);

    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        auto *edit = g_ActiveMadEdit;
        event.Enable(edit && !Previewing() && edit->GetEditMode() == emTextMode && edit->IsTextFile() &&
                     (event.GetId() == menuSplitView ? !edit->IsSplit() : edit->IsSplit()));
    }, menuSplitView, menuSingleView);
    Bind(wxEVT_MENU, [](wxCommandEvent &event) {
        if (!g_ActiveMadEdit) return;
        if (event.GetId() == menuSplitView) g_ActiveMadEdit->SplitView();
        else if (event.GetId() == menuOtherView) g_ActiveMadEdit->SwitchView();
        else g_ActiveMadEdit->SingleView();
    }, menuSplitView, menuSingleView);

    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        auto *edit = g_ActiveMadEdit;
        bool enabled = edit && !Previewing();
        if (enabled && event.GetId() == menuAddView)
            enabled = edit->IsTextFile() && edit->GetEditMode() == emTextMode && edit->ViewCount() < 4;
        if (enabled && event.GetId() == menuMergeGroups)
            enabled = m_Notebook->GetAllTabCtrls().size() > 1;
        if (enabled && (event.GetId() == menuGroupBelow || event.GetId() == menuGroupRight))
        {
            auto current = m_Notebook->GetPagePosition(m_Notebook->GetSelection());
            enabled = current && current.tabCtrl->GetPageCount() > 1;
        }
        event.Enable(enabled);
    }, menuAddView, menuMergeGroups);
    Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        if (!g_ActiveMadEdit || Previewing()) return;
        const int page = m_Notebook->GetSelection();
        switch (event.GetId())
        {
        case menuAddView: g_ActiveMadEdit->SplitView(); break;
        case menuCloseView:
            if (g_ActiveMadEdit->IsSplit()) g_ActiveMadEdit->CloseView();
            else CloseFile(page);
            break;
        case menuGroupRight: m_Notebook->Split(page, wxRIGHT); break;
        case menuGroupBelow: m_Notebook->Split(page, wxBOTTOM); break;
        case menuMergeGroups: m_Notebook->UnsplitAll(); break;
        }
        if (event.GetId() >= menuGroupRight) SetPageFocus(page);
    }, menuAddView, menuMergeGroups);

    m_NewFileCount=0;
    m_Config=wxConfigBase::Get(false);
    m_Performance = MadPerformance::Load(*m_Config);
    m_Settings.Load(*m_Config);
    MadEncoding::InitEncodings();

    const auto &paths = MadPaths::Get();
    MadSyntax::SetAttributeFilePath(paths.DataDir() + "syntax/");
    MadSyntax::AddSyntaxFilesPath(paths.DataDir() + "syntax/");
    MadSyntax::AddSyntaxFilesPath(paths.ResourceDir() + "syntax/");
    for (const auto &dir : paths.SystemDataDirs())
        MadSyntax::AddSyntaxFilesPath(dir + "syntax/");
#ifdef DATA_DIR
    if (!paths.IsPortable()) MadSyntax::AddSyntaxFilesPath(wxT(DATA_DIR "/madedit-nova/syntax/"));
#endif

    CreateGUIControls();

    //g_PrintData = new wxPrintData;
    g_PageSetupData = new wxPageSetupDialogData;

    LoadDefaultSettings(m_Config);

    SetDropTarget(new DnDFile());

    m_PageClosing=false;
    g_MainFrame=this;
    m_Changes = std::make_unique<MadChanges>(*this, m_Tasks);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        event.Enable(g_ActiveMadEdit && !Previewing());
    }, menuEditingSettings);
    Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        if (g_ActiveMadEdit && !Previewing()) m_Settings.Show(*this, *g_ActiveMadEdit);
    }, menuEditingSettings);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &event) {
        auto *edit = g_ActiveMadEdit;
        event.Enable(edit && !Previewing());
        if (!edit || Previewing()) return;
        switch (event.GetId())
        {
        case menuTabAutoIndent: event.Check(edit->GetAutoIndent()); break;
        case menuTabUseSpaces: event.Check(edit->GetInsertSpacesInsteadOfTab()); break;
        case menuInheritIndentation:
        {
            const auto values = m_Settings.Get(*this, *edit).document;
            event.Enable(values[MadSettings::TabColumns] || values[MadSettings::IndentColumns] ||
                         values[MadSettings::AutoIndent] || values[MadSettings::Spaces]);
            break;
        }
        }
    }, menuTabAutoIndent, menuInheritIndentation);
    Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        if (!g_ActiveMadEdit || Previewing()) return;
        using F = MadSettings;
        auto draft = m_Settings.Begin(*this, g_ActiveMadEdit);
        auto &values = draft.layers.document;
        switch (event.GetId())
        {
        case menuTabAutoIndent: values[F::AutoIndent] = event.IsChecked(); break;
        case menuTabUseSpaces: values[F::Spaces] = event.IsChecked(); break;
        case menuTabWidth:
        case menuIndentWidth:
        {
            const auto field = event.GetId() == menuTabWidth ? F::TabColumns : F::IndentColumns;
            const auto &info = F::Describe(field);
            const long value = wxGetNumberFromUser(_("Document (this tab only)"), wxGetTranslation(info.label),
                _("Tab and indentation"), draft.layers.Resolve()[field].Value(), info.minimum, info.maximum, this);
            if (!info.Valid(value)) return;
            values[field] = value;
            break;
        }
        case menuInheritIndentation:
            if (!MadDialog::Confirm(this, _("Remove this tab's indentation and Tab overrides? Character pairing and trim-on-save settings will be kept."))) return;
            for (auto field : {F::TabColumns, F::IndentColumns, F::Spaces, F::AutoIndent}) values[field].reset();
            break;
        }
        if (!m_Settings.Save(*this, draft))
            wxMessageBox(_("Settings could not be saved. Refresh the project and try again."),
                         _("Editing Settings"), wxOK | wxICON_WARNING, this);
    }, menuTabAutoIndent, menuInheritIndentation);
    Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        event.SetString(event.GetId() == menuIndentOptions ? "AutoIndent" : "LocalViewChanges");
        OnToolsOptions(event);
    }, menuIndentOptions, menuDisplayOptions);
    Bind(wxEVT_UPDATE_UI, [](wxUpdateUIEvent &event) {
        const bool enabled = g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode() != emHexMode;
        event.Enable(enabled);
        if (event.GetId() == menuDocumentHighlighting) return;
        auto level = enabled ? g_ActiveMadEdit->DocumentHighlighting() : std::nullopt;
        event.Check(enabled && event.GetId() == (level ? menuHighlightBasic + int(*level) : menuHighlightInherit));
    }, menuDocumentHighlighting, menuHighlightOff);
    Bind(wxEVT_MENU, [this](wxCommandEvent &event) {
        if (!g_ActiveMadEdit || g_ActiveMadEdit->GetEditMode() == emHexMode) return;
        std::optional<MadHighlightLevel> level;
        if (event.GetId() != menuHighlightInherit) level = MadHighlightLevel(event.GetId() - menuHighlightBasic);
        g_ActiveMadEdit->SetDocumentHighlighting(level);
        m_Display->RefreshMinimap();
    }, menuHighlightInherit, menuHighlightOff);
    Bind(wxEVT_MENU, [this](wxCommandEvent &) { m_Shortcuts.Show(); }, menuContextShortcuts);
    Bind(wxEVT_ACTIVATE, [this](wxActivateEvent &event) {
        if (!event.GetActive()) m_Shortcuts.Cancel();
        event.Skip();
    });
    m_Display = std::make_unique<MadDisplay>(*this);
    m_Build.BindCommands();
    m_External.BindCommands();
}

MadEditFrame::~MadEditFrame()
{}


#ifdef __WXMSW__
static void FitDropdownToWorkArea(wxMenuEvent &event)
{
    event.Skip();
    auto *menu = event.GetMenu();
    if (!menu || menu->GetParent()) return;

    auto *bar = menu->GetMenuBar();
    const int pos = bar->MSWGetTopMenuPos(menu->GetHMenu());
    MENUINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = MIM_MAXHEIGHT;

    // Opening Edit at the pointer should restore the system height limit.
    MENUBARINFO item{};
    item.cbSize = sizeof(item);
    if (!menu->GetInvokingWindow() &&
        ::GetMenuBarInfo((HWND)bar->GetFrame()->GetHandle(), OBJID_MENU, pos + 1, &item))
    {
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        if (::GetMonitorInfo(::MonitorFromRect(&item.rcBar, MONITOR_DEFAULTTONEAREST), &monitor))
        {
            const int space = monitor.rcWork.bottom - item.rcBar.bottom - 2 * ::GetSystemMetrics(SM_CYEDGE);
            if (space >= 3 * ::GetSystemMetrics(SM_CYMENU)) info.cyMax = space;
        }
    }
    ::SetMenuInfo((HMENU)menu->GetHMenu(), &info);
}
#elif defined(GDK_VERSION_3_22)
static int DropdownSpace(wxMenu *menu)
{
    // Edit also serves as the editor's context menu at the pointer.
    if (menu->m_popupShown) return 0;

    const auto *bar = menu->GetMenuBar();
    const wxRect rect = bar->GetScreenRect();
    const int space = wxDisplay(bar).GetClientArea().GetBottom() - rect.GetBottom();
    // Allow native placement if the scroll arrows and a row would barely fit.
    return space >= 3 * rect.height ? space : 0;
}

static void UpdateDropdownAnchor(GtkWidget *widget, GParamSpec *, wxMenu *menu)
{
    int hints;
    g_object_get(widget, "anchor-hints", &hints, nullptr);
    const int vertical = GDK_ANCHOR_FLIP_Y | GDK_ANCHOR_SLIDE_Y;
    const bool below = gtk_widget_get_visible(widget) && DropdownSpace(menu);
    const int adjusted = below ? (hints & ~vertical) | GDK_ANCHOR_RESIZE_Y : hints | vertical;
    if (hints != adjusted) g_object_set(widget, "anchor-hints", adjusted, nullptr);
}

static void PrepareViewMenu(GtkWidget *, wxMenu *menu)
{
    // wxGTK sends the open event on map, after GTK has sized the popup.
    // Include the current encoding, syntax and font labels in the first layout.
    menu->UpdateUI();
}

static void OnDropdownSize(GtkWidget *widget, GtkAllocation *size, wxMenu *menu)
{
    // GTK 3.24.5 can reallocate the full content height on reopening.
    if (!gtk_widget_get_mapped(widget)) return;
    const int space = DropdownSpace(menu);
    if (space && size->height > space) gtk_menu_reposition(GTK_MENU(widget));
}
#endif

void MadEditFrame::CreateGUIControls(void)
{
#if 0
    //Do not add custom Code here
    //wx-devcpp designer will remove them.
    //Add the custom code before or after the Blocks
    ////GUI Items Creation Start

	WxStatusBar1 = new wxStatusBar(this, ID_WXSTATUSBAR1);

	WxToolBar1 = new wxToolBar(this, ID_WXTOOLBAR1, wxPoint(0, 0), wxSize(482, 29));
	WxToolBar1->SetFont(wxFont(12, wxSWISS, wxNORMAL, wxNORMAL, false));

	WxMenuBar1 = new wxMenuBar();

	WxToolBar1->Realize();
	SetToolBar(WxToolBar1);
	SetStatusBar(WxStatusBar1);
	SetTitle(_("MadEdit Nova"));
	SetIcon(wxNullIcon);
	SetSize(8,8,490,487);
	Center();
	
    ////GUI Items Creation End
#endif


    WxStatusBar1 = new wxStatusBar(this, ID_WXSTATUSBAR1);
    g_StatusBar = WxStatusBar1;

#if defined(__WXGTK__)
    const wxFont &font=WxStatusBar1->GetFont();
    int pt=font.GetPointSize();
    if(pt>10) pt=10;
    wxFont *pf=wxTheFontList->FindOrCreateFont(pt, font.GetFamily(), font.GetStyle(), font.GetWeight(), font.GetUnderlined(), wxT("Serif"));
    WxStatusBar1->SetFont(*pf);
#endif

    WxToolBar1 = new wxToolBar(this, ID_WXTOOLBAR1, wxPoint(0,0), wxSize(392,29));

    m_Notebook = new wxMadAuiNotebook(this, ID_NOTEBOOK, wxPoint(0,29),wxSize(392,320), wxWANTS_CHARS |wxAUI_NB_TOP|wxAUI_NB_TAB_SPLIT|wxAUI_NB_TAB_MOVE|wxAUI_NB_SCROLL_BUTTONS|wxAUI_NB_WINDOWLIST_BUTTON|wxAUI_NB_CLOSE_ON_ACTIVE_TAB|wxAUI_NB_MIDDLE_CLICK_CLOSE);
    m_Notebook->wxControl::SetWindowStyleFlag(m_Notebook->wxControl::GetWindowStyleFlag() & ~wxTAB_TRAVERSAL);
    m_Notebook->SetDropTarget(new DnDFile());
    m_Notebook->SetArtProvider(new wxAuiSimpleTabArt);

    WxMenuBar1 = new wxMenuBar();
    this->SetMenuBar(WxMenuBar1);
#ifdef __WXMSW__
    WxMenuBar1->Bind(wxEVT_MENU_OPEN, FitDropdownToWorkArea);
#endif

    WxToolBar1->Realize();
    this->SetToolBar(WxToolBar1);
    this->SetStatusBar(WxStatusBar1);
    this->SetTitle(wxT("MadEdit Nova "));

#if defined(__WXMSW__)
    SetIcon(wxIcon(wxT("appicon")));
#else
    SetIcon(wxIcon(madedit_nova_xpm));
#endif

    // load MenuText
    {
        CommandData *cd = &CommandTable[0];
        do
        {
            if(cd->menuid_name!=0)
            {
                MadKeyBindings::AddMenuTextCommand(cd->menu_id, wxString(cd->menuid_name), cd->command);
            }
            ++cd;
        }while(cd->menu_level >= 0);
    }

    // load keybindings
    if(m_Config->Exists(wxT("/KeyBindings")))
    {
        m_Config->SetPath(wxT("/KeyBindings"));
        MadEdit::ms_KeyBindings.LoadFromConfig_New(m_Config);
        MadEdit::ms_KeyBindings.AddDefaultBindings(false);
    }
    else if(m_Config->Exists(wxT("/MenuKeys")))
    {
        m_Config->SetPath(wxT("/MenuKeys"));
        LoadMenuKeys(m_Config);
    }

    //m_ImageList
    m_ImageList=new wxImageList(16,15);
    m_ImageList->Add(wxBitmap(null_xpm));
    m_ImageList->Add(wxBitmap(new_xpm));
    m_ImageList->Add(wxBitmap(fileopen_xpm));
    m_ImageList->Add(wxBitmap(filesave_xpm));
    m_ImageList->Add(wxBitmap(saveall_xpm));
    m_ImageList->Add(wxBitmap(fileclose_xpm));
    m_ImageList->Add(wxBitmap(closeall_xpm));
    m_ImageList->Add(wxBitmap(preview_xpm));
    m_ImageList->Add(wxBitmap(print_xpm));
    m_ImageList->Add(wxBitmap(quit_xpm));
    m_ImageList->Add(wxBitmap(undo_xpm));
    m_ImageList->Add(wxBitmap(redo_xpm));
    m_ImageList->Add(wxBitmap(cut_xpm));
    m_ImageList->Add(wxBitmap(copy_xpm));
    m_ImageList->Add(wxBitmap(paste_xpm));
    m_ImageList->Add(wxBitmap(indent_xpm));
    m_ImageList->Add(wxBitmap(unindent_xpm));
    m_ImageList->Add(wxBitmap(comment_xpm));
    m_ImageList->Add(wxBitmap(uncomment_xpm));
    m_ImageList->Add(wxBitmap(find_xpm));
    m_ImageList->Add(wxBitmap(findnext_xpm));
    m_ImageList->Add(wxBitmap(findprev_xpm));
    m_ImageList->Add(wxBitmap(replace_xpm));
    m_ImageList->Add(wxBitmap(fontname_xpm));
    m_ImageList->Add(wxBitmap(fontsize_xpm));
    m_ImageList->Add(wxBitmap(font_xpm));
    m_ImageList->Add(wxBitmap(nowrap_xpm));
    m_ImageList->Add(wxBitmap(wrapbywin_xpm));
    m_ImageList->Add(wxBitmap(wrapbycol_xpm));
    m_ImageList->Add(wxBitmap(textmode_xpm));
    m_ImageList->Add(wxBitmap(columnmode_xpm));
    m_ImageList->Add(wxBitmap(hexmode_xpm));
    m_ImageList->Add(wxBitmap(madedit_nova_menu_xpm));


    // add menuitems
    list<wxMenu*> menu_stack;
    CommandData *cd = &CommandTable[0];
    do
    {
        if (cd->menu_ptr)
            *cd->menu_ptr = new wxMenu();

        if(cd->menu_level==0)
        {
            menu_stack.clear();
            menu_stack.push_back(*cd->menu_ptr);
            WxMenuBar1->Append(*cd->menu_ptr, wxGetTranslation(cd->text));
#ifdef GDK_VERSION_3_22
            if (!gtk_check_version(3, 22, 0))
            {
                // GtkMenuItem can reset the hints after initially showing the menu.
                auto *menu = menu_stack.back();
                if (menu == g_Menu_View)
                    g_signal_connect(menu->m_menu, "show", G_CALLBACK(PrepareViewMenu), menu);
                g_signal_connect(menu->m_menu, "notify::visible", G_CALLBACK(UpdateDropdownAnchor), menu);
                g_signal_connect(menu->m_menu, "notify::anchor-hints", G_CALLBACK(UpdateDropdownAnchor), menu);
                g_signal_connect_after(menu->m_menu, "size-allocate", G_CALLBACK(OnDropdownSize), menu);
            }
#endif
            ++cd;
            continue;
        }
        else if(cd->menu_level < int(menu_stack.size()))
        {
            do
            {
                menu_stack.pop_back();
            }
            while(cd->menu_level < int(menu_stack.size()));
        }

        if(cd->menu_ptr != 0)
        {
            menu_stack.back()->Append(cd->menu_id, wxGetTranslation(cd->text), *cd->menu_ptr);
            menu_stack.push_back(*cd->menu_ptr);
        }
        else if(cd->kind == wxITEM_SEPARATOR)
        {
            menu_stack.back()->AppendSeparator();
        }
        else
        {
            wxMenuItem *mit=new wxMenuItem(menu_stack.back(), cd->menu_id, wxString(wxGetTranslation(cd->text)) + GetMenuKey(cd->menuid_name,cd->key), wxGetTranslation(cd->hint), cd->kind);

            if(cd->image_idx >= 0 && cd->kind==wxITEM_NORMAL)
            {
                mit->SetBitmap(m_ImageList->GetBitmap(cd->image_idx));
            }

            menu_stack.back()->Append(mit);
        }

        ++cd;
    }
    while(cd->menu_level>=0);

    // set FindNext/FindPrev keys for search/replace dialog
    g_AccelFindNext.Set(0, 0, 0, 0);
    g_AccelFindPrev.Set(0, 0, 0, 0);

    wxAcceleratorEntry *ent=GetAccelFromString(g_Menu_Search->GetLabel(menuFindNext));
    if(ent!=NULL)
    {
        g_AccelFindNext=*ent;
        delete ent;
    }
    ent=GetAccelFromString(g_Menu_Search->GetLabel(menuFindPrevious));
    if(ent!=NULL)
    {
        g_AccelFindPrev=*ent;
        delete ent;
    }

    {
        size_t cnt=MadEncoding::GetEncodingsCount();
        for(size_t i=0;i<cnt;i++)
        {
            wxString enc=wxString(wxT('['))+ MadEncoding::GetEncodingName(i) + wxT("] ");
            wxString des=wxGetTranslation(MadEncoding::GetEncodingDescription(i).c_str());

            g_Menu_View_AllEncodings->Append(menuEncoding1 + int(i), enc+des);
        }
    }

    {
        size_t cnt=MadSyntax::GetSyntaxCount();
        for(size_t i=0;i<cnt;i++)
        {
            const auto title = MadSyntax::GetSyntaxTitle(i);
            wxString label = title;
            label.Replace("&", "&&");
            label.Replace("\t", " ");
            if (i <= size_t(menuSyntax199 - menuSyntax1))
                g_Menu_View_Syntax->Append(menuSyntax1 + int(i), label);
            else
            {
                // Personal definitions may exceed the original range.
                // Never dispatch them as the next group of commands.
                auto *item = g_Menu_View_Syntax->Append(wxID_ANY, label);
                Bind(wxEVT_MENU, [title](wxCommandEvent &) {
                    if (g_ActiveMadEdit) g_ActiveMadEdit->SetSyntax(title);
                }, item->GetId());
            }
        }
    }

    {
        MadFontEnumerator fontenumerator;
        fontenumerator.EnumerateFacenames(); // get all fontnames

        size_t count=g_FontNames.Count();
        for(size_t i=0;i<count; i++)
        {
            wxString &name=g_FontNames[i];
            wxChar firstchar=name[0];
            if(firstchar<='Z' && firstchar>='A')
            {
                firstchar |= 0x20; // to lower case
            }

            wxMenu *menu=g_Menu_View_Font6;
            if(firstchar==wxT('@'))
            {
                menu=g_Menu_View_Font0;
            }
            else if(firstchar<='z' && firstchar>='a')
            {
                if(firstchar<='e') menu=g_Menu_View_Font1;
                else if(firstchar<='j') menu=g_Menu_View_Font2;
                else if(firstchar<='o') menu=g_Menu_View_Font3;
                else if(firstchar<='t') menu=g_Menu_View_Font4;
                else if(firstchar<='z') menu=g_Menu_View_Font5;
            }

            menu->Append(menuFontName1 + int(i), name);
        }
    }

    if(!m_Config->Exists(wxT("/KeyBindings")))
    {
        if(m_Config->Exists(wxT("/EditKeys")))
        {
            m_Config->SetPath(wxT("/EditKeys"));
            MadEdit::ms_KeyBindings.LoadFromConfig(m_Config);
        }
        else
        {
            MadEdit::ms_KeyBindings.AddDefaultBindings(false);
        }
    }
    SetSublimeNavigation(m_Config->ReadBool("/MadEdit/SublimeNavigation", false));


    /***/
    m_RecentFiles=new wxFileHistory();
    m_RecentFiles->UseMenu(g_Menu_File_RecentFiles);
    m_Config->SetPath(wxT("/RecentFiles"));
    m_RecentFiles->Load(*m_Config);
    m_Config->SetPath("/RecentWorkspaces");
    m_RecentWorkspaces.Load(*m_Config);
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) {
        if (Watching()) m_Workspace.Poll(m_Tasks);
    }, m_FolderTimer.GetId());

    m_RecentEncodings=new wxFileHistory(9, menuRecentEncoding1);
    m_RecentEncodings->UseMenu(g_Menu_View_Encoding);
    m_Config->SetPath(wxT("/RecentEncodings"));
    m_RecentEncodings->Load(*m_Config);

    m_RecentFonts=new wxFileHistory(9, menuRecentFont1);
    m_RecentFonts->UseMenu(g_Menu_View_FontName);
    m_Config->SetPath(wxT("/RecentFonts"));
    m_RecentFonts->Load(*m_Config);


    // Keep all fields visible when the window is narrower than the status text.
    const int widths[] = { -3, -5, -5, -3, -3, -2, -1 };
    WxStatusBar1->SetFieldsCount(WXSIZEOF(widths), widths);

    /*
    // load plugins
    wxPluginLibrary *lib = wxPluginManager::LoadLibrary(wxT("./plugin"));
    if(lib)
    {
        wxLogWarning(wxString::Format(wxT("Loaded [ %s ]\n"), wxT("plugin")));
                          //wxString(path + filename).c_str()));

        if(lib->HasSymbol(wxT("PluginProc")))
        {
            //typedef const wchar_t* (*GetNameProc)();
            typedef int (*PluginProc_Proc)(int PluginID, int nMsg, void* pParam);
            PluginProc_Proc PluginProc=(PluginProc_Proc)lib->GetSymbol(wxT("PluginProc"));

            if(PluginProc)
            {
                wchar_t *name;

                PluginProc(0, PL_GET_NAME, (void*)&name);
                wxLogWarning(wxString::Format(wxT("GetName: [%s]\n"), name));

                char **xpm;
                PluginProc(0, PL_GET_XPM, (void*)&xpm);
                m_ImageList->Add(wxBitmap(xpm));

            }
        }
    }
    */


    //WxToolBar1
    //WxToolBar1->AddSeparator();
    WxToolBar1->AddTool(menuNew,  _T("New"), m_ImageList->GetBitmap(new_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("New File") );
    WxToolBar1->AddTool(menuOpen, _T("Open"), m_ImageList->GetBitmap(fileopen_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Open File") );
    WxToolBar1->AddTool(menuSave, _T("Save"), m_ImageList->GetBitmap(filesave_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Save File") );
    WxToolBar1->AddTool(menuSaveAll, _T("SaveAll"), m_ImageList->GetBitmap(saveall_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Save All Files") );
    WxToolBar1->AddTool(menuClose, _T("Close"), m_ImageList->GetBitmap(fileclose_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Close File") );
    WxToolBar1->AddTool(menuCloseAll, _T("CloseAll"), m_ImageList->GetBitmap(closeall_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Close All Files") );
    WxToolBar1->AddSeparator();
    WxToolBar1->AddTool(menuUndo, _T("Undo"), m_ImageList->GetBitmap(undo_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Undo") );
    WxToolBar1->AddTool(menuRedo, _T("Redo"), m_ImageList->GetBitmap(redo_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Redo") );
    WxToolBar1->AddSeparator();
    WxToolBar1->AddTool(menuCut, _T("Cut"), m_ImageList->GetBitmap(cut_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Cut") );
    WxToolBar1->AddTool(menuCopy, _T("Copy"), m_ImageList->GetBitmap(copy_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Copy") );
    WxToolBar1->AddTool(menuPaste, _T("Paste"), m_ImageList->GetBitmap(paste_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Paste") );
    WxToolBar1->AddSeparator();
    WxToolBar1->AddTool(menuIncreaseIndent, _T("IncIndent"), m_ImageList->GetBitmap(indent_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Increase Indent") );
    WxToolBar1->AddTool(menuDecreaseIndent, _T("DecIndent"), m_ImageList->GetBitmap(unindent_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Decrease Indent") );
    WxToolBar1->AddSeparator();
    WxToolBar1->AddTool(menuComment, _T("Comment"), m_ImageList->GetBitmap(comment_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Comment") );
    WxToolBar1->AddTool(menuUncomment, _T("Uncomment"), m_ImageList->GetBitmap(uncomment_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Uncomment") );
    WxToolBar1->AddSeparator();
    WxToolBar1->AddTool(menuFind, _T("Find"), m_ImageList->GetBitmap(find_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Find") );
    WxToolBar1->AddTool(menuFindNext, _T("FindNext"), m_ImageList->GetBitmap(findnext_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Find Next") );
    WxToolBar1->AddTool(menuFindPrevious, _T("FindPrev"), m_ImageList->GetBitmap(findprev_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Find Previous") );
    WxToolBar1->AddTool(menuReplace, _T("Replace"), m_ImageList->GetBitmap(replace_xpm_idx),wxNullBitmap, wxITEM_NORMAL, _("Replace") );
    WxToolBar1->AddSeparator();
    WxToolBar1->AddTool(menuNoWrap, _T("NoWrap"), m_ImageList->GetBitmap(nowrap_xpm_idx),wxNullBitmap, wxITEM_CHECK, _("No Line Wrap") );
    WxToolBar1->AddTool(menuWrapByWindow, _T("WrapByWindow"), m_ImageList->GetBitmap(wrapbywin_xpm_idx),wxNullBitmap, wxITEM_CHECK, _("Wrap Lines by Window") );
    WxToolBar1->AddTool(menuWrapByColumn, _T("WrapByColumn"), m_ImageList->GetBitmap(wrapbycol_xpm_idx),wxNullBitmap, wxITEM_CHECK, _("Wrap Lines by Max Columns") );
    WxToolBar1->AddSeparator();
    WxToolBar1->AddTool(menuTextMode, _T("TextMode"), m_ImageList->GetBitmap(textmode_xpm_idx),wxNullBitmap, wxITEM_CHECK, _("Text Mode") );
    WxToolBar1->AddTool(menuColumnMode, _T("ColumnMode"), m_ImageList->GetBitmap(columnmode_xpm_idx),wxNullBitmap, wxITEM_CHECK, _("Column Mode") );
    WxToolBar1->AddTool(menuHexMode, _T("HexMode"), m_ImageList->GetBitmap(hexmode_xpm_idx),wxNullBitmap, wxITEM_CHECK, _("Hex Mode") );
    WxToolBar1->Realize();

    //WxToolBar1->EnableTool(wxID_NEW, false);
    //WxToolBar1->ToggleTool(wxID_NEW, true);


    // information window
    int infoW = 300, infoH = 130;
    m_Config->Read(wxT("/MadEdit/InfoWindowWidth"), &infoW);
    m_Config->Read(wxT("/MadEdit/InfoWindowHeight"), &infoH);
    wxSize nbsize(infoW, infoH);
    m_InfoNotebook = new wxAuiNotebook(this, ID_OUTPUTNOTEBOOK, wxDefaultPosition, nbsize, wxAUI_NB_TOP|wxAUI_NB_SCROLL_BUTTONS);

    m_FindInFilesResults = new wxTreeCtrl(m_InfoNotebook, ID_FINDINFILESRESULTS, wxDefaultPosition, wxSize(infoW,4), wxTR_DEFAULT_STYLE|wxTR_HIDE_ROOT);
    m_FindInFilesResults->AddRoot(wxT("Root"));
    m_FindInFilesResults->Bind(wxEVT_LEFT_DCLICK, &MadEditFrame::OnFindInFilesResultsDClick, this);

    m_InfoNotebook->AddPage(m_FindInFilesResults, _("Find/Replace in Files Results"));
    m_InfoNotebook->Bind(wxEVT_SIZE, &MadEditFrame::OnInfoNotebookSize, this);

    // wxAUI
    m_AuiManager.SetManagedWindow(this);
    m_AuiManager.SetFlags(m_AuiManager.GetFlags() | wxAUI_MGR_ALLOW_ACTIVE_PANE);
    m_AuiManager.SetDockSizeConstraint(0.75, 0.75);
    m_AuiManager.AddPane(m_Notebook, wxCENTER);
    m_SideBar = new MadSideBar(*this);
    m_AuiManager.AddPane(m_SideBar, wxAuiPaneInfo().Name("workspace").Caption(_("Side Bar"))
        .Left().BestSize(FromDIP(wxSize(260, 400))).Floatable(false).Hide());
    m_Workspace.Bind(wxEVT_MAD_WORKSPACE, [this](wxCommandEvent &event) {
        m_SideBar->UpdateFolder();
        if (m_Changes) m_Changes->WorkspaceChanged();
        if (m_Performance.Enabled(MadFeature::BackgroundIndex)) RefreshSymbols();
        event.Skip();
    });
    m_AuiManager.AddPane(m_InfoNotebook, wxBOTTOM, _("Information Window"));
    m_AuiManager.GetPane(m_InfoNotebook).Show(false).FloatingSize(nbsize);
    m_AuiManager.Update();
}

namespace
{
wxString SessionProblem(MadSessionResult status)
{
    switch (status)
    {
    case MadSessionResult::NoSpace: return _("There is not enough disk space.");
    case MadSessionResult::InUse: return _("The draft folder is in use by another instance.");
    case MadSessionResult::Access: return _("The private draft folder is inaccessible or unsafe.");
    case MadSessionResult::Corrupt: return _("The saved session is damaged.");
    case MadSessionResult::Unsupported: return _("The saved session uses an unsupported format or encoding.");
    case MadSessionResult::TooLarge: return _("The session exceeds the size limit or contains a file backed by disk.");
    default: return _("The session could not be read or written.");
    }
}

size_t SessionBudget(wxConfigBase *config, unsigned mode)
{
    long limit = config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000);
    if (mode != emHexMode)
        limit = std::min(limit, config->ReadLong("/MadEdit/MaxTextFileSize", 10000000));
    return size_t(std::max(0L, limit));
}

wxString SessionPath(const wxString &path)
{
#ifdef __WXMSW__
    return path.Lower();
#else
    return path;
#endif
}
}

extern bool g_DoNotSaveSettings;

namespace
{
struct TabLayout : wxAuiBookSerializer, wxAuiBookDeserializer
{
    std::vector<wxAuiTabLayoutInfo> groups;
    void BeforeSaveNotebook(const wxString &) override {}
    void SaveNotebookTabControl(const wxAuiTabLayoutInfo &group) override { groups.push_back(group); }
    std::vector<wxAuiTabLayoutInfo> LoadNotebookTabs(const wxString &) override { return groups; }
};
}

// Layouts describe already-open documents only. A config entry cannot
// cause a file to open or override an active draft with a copy from disk.
wxString MadEditFrame::CaptureLayout()
{
    if (g_DoNotSaveSettings || !OpenedFileCount() || OpenedFileCount() > 1024) return {};
    TabLayout layout;
    m_Notebook->SaveLayout("book", layout);
    if (layout.groups.size() > 16) return {};
    bool multiple = layout.groups.size() > 1;
    wxString data = "v1";
    for (auto &group : layout.groups)
    {
        data += wxString::Format("|g %d %d %d %d %d %d", group.dock_direction, group.dock_layer,
                                 group.dock_row, group.dock_pos, group.dock_proportion, group.dock_size);
        if (group.pages.empty())
            for (int i = 0; i < OpenedFileCount(); ++i) group.pages.push_back(i);
        for (int i : group.pages)
        {
            auto *editor = EditorAt(i);
            auto key = SessionPath(editor->GetFileName());
            if (key.empty())
            {
                if (!m_Config->ReadBool("/MadEdit/HotExit", false)) continue;
                key = wxString::Format("#%llu", static_cast<unsigned long long>(editor->Document().Id()));
            }
            if (key.Contains("\n") || key.Contains("\r")) continue;
            key.Replace("%", "%25");
            key.Replace("|", "%7C");
            multiple |= editor->IsSplit();
            data += wxString::Format("|p%d ", group.active == i) + editor->ViewLayout() + " " + key;
            if (data.size() > 256 * 1024) return {};
        }
    }
    return multiple ? data : wxString();
}

void MadEditFrame::RestoreLayout(const wxString &data)
{
    if (g_DoNotSaveSettings || data.size() > 256 * 1024 || !data.StartsWith("v1|") ||
        !OpenedFileCount()) return;
    std::map<wxString, int> open;
    for (int i = 0; i < OpenedFileCount(); ++i)
    {
        auto *editor = EditorAt(i);
        const auto name = SessionPath(editor->GetFileName());
        if (!name.empty()) open.emplace(name, i);
        else
        {
            auto found = m_Restored.find(editor->Document().Id());
            if (found != m_Restored.end())
                open.emplace(wxString::Format("#%llu", static_cast<unsigned long long>(found->second)), i);
        }
    }
    TabLayout layout;
    std::map<int, wxString> views;
    int centers = 0;
    wxStringTokenizer lines(data.Mid(3), "|");
    while (lines.HasMoreTokens())
    {
        auto line = lines.GetNextToken();
        if (line.StartsWith("g "))
        {
            if (layout.groups.size() >= 16) return;
            auto fields = wxSplit(line.Mid(2), ' ', 0);
            if (fields.size() != 6) return;
            auto &group = layout.groups.emplace_back();
            int *values[] = {&group.dock_direction, &group.dock_layer, &group.dock_row,
                             &group.dock_pos, &group.dock_proportion, &group.dock_size};
            for (size_t i = 0; i < fields.size(); ++i)
            {
                long value;
                const long limit[] = {wxAUI_DOCK_CENTER, 32, 32, 32768, 1000000, 32768};
                if (!fields[i].ToLong(&value) || value < 0 || value > limit[i]) return;
                *values[i] = int(value);
            }
            if (!group.dock_direction) return;
            if (group.dock_direction == wxAUI_DOCK_CENTER) ++centers;
        }
        else
        {
            if (layout.groups.empty() || (!line.StartsWith("p0 ") && !line.StartsWith("p1 "))) return;
            auto &group = layout.groups.back();
            const auto item = line.Mid(3);
            auto key = item.AfterFirst(' ');
            key.Replace("%7C", "|");
            key.Replace("%25", "%");
            auto found = open.find(key);
            if (found == open.end()) continue;
            const int page = found->second;
            if (!views.emplace(page, item.BeforeFirst(' ')).second) return;
            if (group.pages.empty() || line[1] == '1') group.active = page;
            group.pages.push_back(page);
        }
    }
    if (centers != 1 || views.empty()) return;
    auto &groups = layout.groups;
    groups.erase(std::remove_if(groups.begin(), groups.end(), [](const auto &g) {
        return g.pages.empty();
    }), groups.end());
    if (std::none_of(groups.begin(), groups.end(), [](const auto &g) {
        return g.dock_direction == wxAUI_DOCK_CENTER;
    })) groups.front().dock_direction = wxAUI_DOCK_CENTER;
    const int selected = m_Notebook->GetSelection();
    if (groups.size() > 1 || m_Notebook->GetAllTabCtrls().size() > 1)
        m_Notebook->LoadLayout("book", layout);
    for (const auto &item : views)
        EditorAt(item.first)->RestoreViews(item.second);
    if (selected >= 0) SetPageFocus(selected);
}

void MadEditFrame::RestoreSession(wxString &reload)
{
    if (g_DoNotSaveSettings) return;
    MadSession session, drafts;
    auto recovery = m_Recovery.Open(drafts);
    if (recovery != MadSessionResult::Ok && recovery != MadSessionResult::Disabled)
    {
        drafts.tabs.clear();
        wxMessageBox(SessionProblem(recovery), _("Periodic crash recovery"), wxOK | wxICON_WARNING, this);
    }
    auto status = MadSessionResult::Missing;
    if (m_Config->ReadBool("/MadEdit/HotExit", false))
    {
        m_Session = std::make_unique<MadSessionStore>(true, MadPaths::Get().StateDir() + "session",
                                                      MadPaths::Get().RuntimeDir());
        status = m_Session->Load(session);
    }
    if (status == MadSessionResult::Ok)
    {
        for (const auto &tab : session.tabs)
        {
            if (tab.document.bytes.size() > SessionBudget(m_Config, tab.mode))
                status = MadSessionResult::TooLarge;
            if (MadEncoding::EncodingToName(MadEncoding::NameToEncoding(tab.document.encoding))
                != tab.document.encoding)
                status = MadSessionResult::Unsupported;
        }
    }
    if (status != MadSessionResult::Ok && status != MadSessionResult::Missing)
    {
        // Never replace a batch we couldn't restore, including a newer version.
        m_SessionBlocked = true;
        wxMessageBox(SessionProblem(status) + "\n" + _("Hot Exit is unavailable for this session."),
                     _("Hot Exit"), wxOK | wxICON_WARNING, this);
        session = {};
    }

    // A periodic revision can supersede an older Hot Exit draft, including
    // an unnamed buffer. Keep both storage identities until save or discard.
    std::set<MadDocumentId> batch;
    std::map<MadDocumentId, MadDocumentId> slots;
    for (auto &tab : session.tabs) batch.insert(tab.document.id);
    for (auto &draft : drafts.tabs)
    {
        const auto slot = draft.document.id;
        auto it = std::find_if(session.tabs.begin(), session.tabs.end(), [&](const auto &tab) {
            return tab.document.id == slot || (!tab.modified && !draft.document.path.empty() &&
                SessionPath(tab.document.path) == SessionPath(draft.document.path));
        });
        if (it != session.tabs.end())
        {
            draft.document.id = it->document.id;
            slots[draft.document.id] = slot;
            *it = std::move(draft);
        }
        else
        {
            slots[slot] = slot;
            session.tabs.push_back(std::move(draft));
        }
    }
    if (session.tabs.empty()) return;

    MadEdit *active = nullptr;
    std::set<wxString> restored;
    wxString conflicts;
    for (auto &tab : session.tabs)
    {
        const auto &doc = tab.document;
        bool unique = doc.path.empty() || restored.insert(SessionPath(doc.path)).second;
        if (tab.modified || doc.path.empty())
        {
            OpenFile(wxEmptyString, false);
            if (!doc.path.empty()) --m_NewFileCount; // this placeholder will have its own title
            g_ActiveMadEdit->RestoreDraft(tab, unique);
            if (!doc.path.empty() && g_ActiveMadEdit->GetFileName().empty())
            {
                const auto title = wxString::Format(_("Recovered - %s"), wxFileName(doc.path).GetFullName());
                m_Notebook->SetPageText(GetIdByEdit(g_ActiveMadEdit), title);
                OnEditStatusChanged(g_ActiveMadEdit);
                conflicts += "\n" + doc.path;
            }
            if (batch.count(doc.id)) m_Restored[g_ActiveMadEdit->Document().Id()] = doc.id;
            if (slots.count(doc.id)) m_Recovery.Track(*g_ActiveMadEdit, slots.at(doc.id));
        }
        else
        {
            if (!unique || !wxFileExists(doc.path)) continue;
            OpenFile(doc.path, true, true);
            if (!g_ActiveMadEdit || g_ActiveMadEdit->GetFileName() != doc.path) continue;
            if (g_ActiveMadEdit->IsTextFile() || tab.mode == emHexMode)
                g_ActiveMadEdit->SetEditMode(MadEditMode(tab.mode));
            MadViewState view;
            view.caret.pos = tab.caret;
            g_ActiveMadEdit->Visit(view);
        }
        if (doc.id == session.active) active = g_ActiveMadEdit;
    }

    // ReloadFilesList may repeat the active file at the end. Also suppress
    // its original path when a conflicting draft was detached above.
    wxStringTokenizer paths(reload, "|");
    while (paths.HasMoreTokens())
    {
        auto path = paths.GetNextToken();
        if (restored.insert(SessionPath(path)).second && wxFileExists(path))
            OpenFile(path, true, true);
    }
    reload.clear();
    if (active) SetPageFocus(GetIdByEdit(active));
    if (!conflicts.empty())
        wxMessageBox(_("The original files changed or are missing. Use Save As to keep these recovered copies.")
                     + conflicts, slots.empty() ? _("Hot Exit") : _("Periodic crash recovery"),
                     wxOK | wxICON_WARNING, this);
}

MadSessionResult MadEditFrame::SaveSession()
try
{
    if (m_SessionBlocked || g_DoNotSaveSettings || !m_Config->ReadBool("/MadEdit/HotExit", false))
        return MadSessionResult::Disabled;
    if (!m_Session)
    {
        // Enabled after startup. Do not overwrite a session from another run.
        auto store = std::make_unique<MadSessionStore>(true, MadPaths::Get().StateDir() + "session",
                                                      MadPaths::Get().RuntimeDir());
        MadSession previous;
        auto result = store->Load(previous);
        if (result == MadSessionResult::Ok) return MadSessionResult::InUse;
        if (result != MadSessionResult::Missing) return result;
        m_Session = std::move(store);
    }
    const auto pages = m_Notebook->GetPagesList();
    if (pages.size() != m_Notebook->GetPageCount()) return MadSessionResult::IO;
    const bool reload = m_Config->ReadBool("/MadEdit/ReloadFiles", true);
    MadSession session;
    size_t remaining = MadSession::MaxBytes;
    for (size_t page : pages)
    {
        auto *editor = m_Notebook->EditorAt(page);
        if (!reload && !editor->IsModified() && !editor->GetFileName().empty()) continue;
        auto &tab = session.tabs.emplace_back();
        size_t budget = std::min(remaining, SessionBudget(m_Config, editor->GetEditMode()));
        if (!editor->CaptureSessionTab(tab, budget)) return MadSessionResult::TooLarge;
        remaining -= tab.document.bytes.size();
        if (editor == g_ActiveMadEdit || !session.active) session.active = tab.document.id;
    }
    // A newly enabled setting must survive restart before we skip prompts.
    wxLogNull quiet;
    if (!m_Config->Flush()) return MadSessionResult::IO;
    return m_Session->Save(session);
}
catch (const std::bad_alloc &) { return MadSessionResult::TooLarge; }

bool MadEditFrame::ForgetDraft(MadEdit *editor)
{
    if (!m_Recovery.Forget(editor->Document().Id())) return false;
    auto it = m_Restored.find(editor->Document().Id());
    if (it == m_Restored.end()) return true;
    auto status = m_Session->Forget(it->second);
    if (status != MadSessionResult::Ok && status != MadSessionResult::Missing)
    {
        wxMessageBox(SessionProblem(status) + "\n" + _("A previous draft could not be removed."),
                     _("Hot Exit"), wxOK | wxICON_WARNING, this);
        return false;
    }
    m_Restored.erase(it);
    return true;
}

void MadEditFrame::MadEditFrameClose(wxCloseEvent& event)
{
    m_Completion.Cancel();
    m_Shortcuts.Cancel();
    // --> Don't use Close with a Frame,
    // use Destroy instead.

    if(event.CanVeto())
    {
        if(QueryCloseAllFiles(true)==false)
        {
            event.Veto(true);
            return;
        }
    }


    RememberProject();
    if (!g_DoNotSaveSettings)
    {
        const bool restore = m_Config->ReadBool("/MadEdit/ReloadFiles", true) ||
                             m_Config->ReadBool("/MadEdit/HotExit", false);
        m_Config->Write("/MadEdit/ViewLayout", restore ? CaptureLayout() : wxString());
    }
    m_Display->Stop();
    // save ReloadFilesList
    wxString files;
    int count=int(m_Notebook->GetPageCount());
    bool bb=true;
    m_Config->Read(wxT("/MadEdit/ReloadFiles"), &bb);
    if(bb && count>0)
    {
        count = m_Notebook->GetFilesList(files);

        wxString selname = g_ActiveMadEdit->GetFileName();
        if(count!=1 && !selname.IsEmpty())
        {
            files += selname; // append selname to activate it
            files += wxT('|');
        }
    }
    m_Config->Write(wxT("/MadEdit/ReloadFilesList"), files );

    m_Config->SetPath(wxT("/FileCaretPos"));
    g_FileCaretPosManager.Save(m_Config);

    m_Config->SetPath(wxT("/RecentFiles"));
    m_RecentFiles->Save(*m_Config);
    m_Config->SetPath("/RecentWorkspaces");
    m_RecentWorkspaces.Save(*m_Config);
    m_Performance.Save(*m_Config);

    m_Config->SetPath(wxT("/RecentEncodings"));
    m_RecentEncodings->Save(*m_Config);

    m_Config->SetPath(wxT("/RecentFonts"));
    m_RecentFonts->Save(*m_Config);

    if(g_SearchDialog!=NULL)
    {
        g_SearchDialog->Show(false);
        m_Config->SetPath(wxT("/RecentFindText"));
        g_SearchDialog->m_RecentFindText->Save(*m_Config);
    }
    if(g_ReplaceDialog!=NULL)
    {
        g_ReplaceDialog->Show(false);
        m_Config->SetPath(wxT("/RecentReplaceText"));
        g_ReplaceDialog->m_RecentReplaceText->Save(*m_Config);
    }
    if(g_FindInFilesDialog!=NULL)
    {
        g_FindInFilesDialog->Show(false);
        m_Config->SetPath(wxT("/RecentFindDir"));
        g_FindInFilesDialog->m_RecentFindDir->Save(*m_Config);
        m_Config->SetPath(wxT("/RecentFindFilter"));
        g_FindInFilesDialog->m_RecentFindFilter->Save(*m_Config);
        m_Config->SetPath(wxT("/RecentFindExcludeFilter"));
        g_FindInFilesDialog->m_RecentFindExclude->Save(*m_Config);
    }

    // reset SearchInSelection
    m_Config->Write(wxT("/MadEdit/SearchInSelection"), false);
    m_Config->Write(wxT("/MadEdit/SearchFrom"), wxEmptyString);
    m_Config->Write(wxT("/MadEdit/SearchTo"), wxEmptyString);


    delete m_RecentFiles;
    m_RecentFiles=NULL;
    delete m_RecentEncodings;
    m_RecentEncodings=NULL;
    delete m_RecentFonts;
    m_RecentFonts=NULL;

    delete m_ImageList;

    FreeConvertChineseTable();

    //delete g_PrintData;
    delete g_PageSetupData;

    m_FolderTimer.Stop();
    m_SymbolIndex.Clear();
    m_Changes->Stop();
    m_Folding.StopAnalysis();
    m_Recovery.Disable();
    m_External.Reset();
    m_Build.Reset();
    m_Tasks.Shutdown();
    m_AuiManager.UnInit();
    g_MainFrame = nullptr;
    Destroy();
}

/*
 * MadEditFrameKeyDown
 */
void MadEditFrame::MadEditFrameKeyDown(wxKeyEvent& event)
{
    int key=event.GetKeyCode();

    switch(key)
    {
    case WXK_ESCAPE:
    {
        const bool dialog = (g_SearchDialog && g_SearchDialog->IsShown()) ||
            (g_ReplaceDialog && g_ReplaceDialog->IsShown()) ||
            (g_FindInFilesDialog && g_FindInFilesDialog->IsShown());
        if(g_SearchDialog && g_SearchDialog->IsShown())
        {
            g_SearchDialog->Show(false);
        }
        else if (g_SearchDialog) g_SearchDialog->CancelSearch();
        if(g_ReplaceDialog && g_ReplaceDialog->IsShown())
        {
            g_ReplaceDialog->Show(false);
        }
        if(g_FindInFilesDialog && g_FindInFilesDialog->IsShown())
        {
            g_FindInFilesDialog->Show(false);
        }
        if (IsFullScreen() && !event.HasAnyModifiers())
        {
            if (dialog) return;
            if (!g_ActiveMadEdit && ExecuteCommand("menuFullScreen")) return;
        }
        break;
    }
    }

    event.Skip();
}

void MadEditFrame::SetPageFocus(int pageId)
{
    int selid=m_Notebook->GetSelection();
    if(pageId>=0 && pageId<int(m_Notebook->GetPageCount()))
    {
        if (pageId != selid) m_Notebook->SetSelection(pageId);

        MadEdit *cme=m_Notebook->EditorAt(m_Notebook->GetSelection());
        if(cme!=g_ActiveMadEdit)
        {
            wxAuiNotebookEvent event(wxEVT_AUINOTEBOOK_PAGE_CHANGED, m_Notebook->GetId());
            event.SetSelection(pageId);
            event.SetOldSelection(selid);
            event.SetEventObject(this);
            OnNotebookPageChanged(event);
        }
    }
}

MadEdit *MadEditFrame::GetEditByFileName(const wxString &filename, int &id)
{
    int count=int(m_Notebook->GetPageCount());
    wxString fn;
    for(id=0; id<count; id++)
    {
        MadEdit *me=m_Notebook->EditorAt(id);
        fn = me->GetFileName();
#ifdef __WXMSW__
        if(fn.Lower()==filename.Lower())
#else
        if(fn==filename)
#endif
        {
            return me;
        }
    }
    id=-1;
    return NULL;
}

namespace
{
const MadMenuOverrides navigationKeys = {
    {ShortCut(wxACCEL_ALT, '-'), menuNavigateBack},
    {ShortCut(wxACCEL_ALT | wxACCEL_SHIFT, '-'), menuNavigateForward},
    {ShortCut(wxACCEL_CTRL | wxACCEL_SHIFT, 'L'), menuSplitLines},
    {ShortCut(wxACCEL_CTRL | wxACCEL_SHIFT, WXK_UP), menuMoveLinesUp},
    {ShortCut(wxACCEL_CTRL | wxACCEL_SHIFT, WXK_DOWN), menuMoveLinesDown},
    {ShortCut(wxACCEL_CTRL, 'U'), menuRemoveSelection},
    {ShortCut(wxACCEL_CTRL, WXK_F2), menuToggleBookmark},
    {ShortCut(wxACCEL_NORMAL, WXK_F2), menuNextBookmark},
    {ShortCut(wxACCEL_SHIFT, WXK_F2), menuPreviousBookmark},
    {ShortCut(wxACCEL_CTRL, 'P'), menuGotoAnything},
    {ShortCut(wxACCEL_CTRL, 'W'), menuClose},
    {ShortCut(wxACCEL_CTRL, WXK_PAGEUP), menuPreviousWindow},
    {ShortCut(wxACCEL_CTRL, WXK_PAGEDOWN), menuNextWindow},
};

wxString CommandId(const CommandData &cd)
{
    if(cd.menu_ptr || cd.kind == wxITEM_SEPARATOR)
        return {};
    if(cd.menu_id)
        return cd.menuid_name;
    return MadKeyBindings::CommandToText(cd.command);
}

bool CommandEnabled(MadEditFrame &frame, const CommandData &cd, bool &checked)
{
    if(!cd.menu_id)
    {
        if(!g_ActiveMadEdit)
            return false;
        switch(cd.command)
        {
        case ecTab:
            // In Hex mode Tab switches between the byte and text areas.
            return g_ActiveMadEdit->GetEditMode() == emHexMode || !g_ActiveMadEdit->IsReadOnly();
        case ecReturn: case ecReturnNoIndent: case ecBackSpace:
            return !g_ActiveMadEdit->IsReadOnly() && g_ActiveMadEdit->GetEditMode() != emHexMode;
        case ecToggleInsertMode:
            return g_ActiveMadEdit->GetEditMode() != emHexMode;
        case ecSelLeftBrace: case ecSelRightBrace:
            return g_ActiveMadEdit->HasBracePair() && g_ActiveMadEdit->GetEditMode() != emHexMode;
        default:
            return true;
        }
    }

    // The menu handlers own the availability rules. Query them again when
    // accepting a candidate, even if a menu has never been opened.
    wxUpdateUIEvent update(cd.menu_id);
    update.SetEventObject(&frame);
    frame.ProcessWindowEvent(update);
    checked = update.GetSetChecked() ? update.GetChecked() :
              cd.kind == wxITEM_CHECK && frame.GetMenuBar()->IsChecked(cd.menu_id);
    return !update.GetSetEnabled() || update.GetEnabled();
}
}

std::vector<MadCommandInfo> MadEditFrame::ListCommands()
{
    std::vector<MadCommandInfo> result;
    for(auto *cd = CommandTable; cd->command >= 0; ++cd)
    {
        const wxString id = CommandId(*cd);
        if(id.empty())
            continue;
        const wxString label = cd->menu_id ? cd->text : cd->hint;
        wxString original = wxMenuItem::GetLabelText(label);
        wxString title = wxMenuItem::GetLabelText(wxGetTranslation(label));
        if((cd->menu_id >= menuFontSize1 && cd->menu_id <= menuFontSize99) ||
           (cd->menu_id >= menuTabColumn1 && cd->menu_id <= menuTabColumn16) ||
           (cd->menu_id >= menuLineSpacing100 && cd->menu_id <= menuLineSpacing250))
        {
            // Numeric font size, tab and spacing choices need their context.
            original = wxString(cd->hint) + " " + original;
            title = wxGetTranslation(cd->hint) + " " + title;
        }
        bool checked;
        result.push_back({id, original, title,
                          MadEdit::ms_KeyBindings.EffectiveKeys(cd->menu_id, cd->command),
                          CommandEnabled(*this, *cd, checked)});
    }
    m_External.Append(result);
    for (auto &item : result) m_Shortcuts.AppendKeys(item.id, item.keys);
    return result;
}

const CommandData *MadEditFrame::FindCommandById(const wxString &id)
{
    static const auto commands = [] {
        std::map<wxString, const CommandData *> index;
        for (auto *cd = CommandTable; cd->command >= 0; ++cd)
        {
            const auto name = CommandId(*cd);
            if (!name.empty()) index.emplace(name, cd);
        }
        return index;
    }();
    auto found = commands.find(id);
    return found == commands.end() ? nullptr : found->second;
}

bool MadEditFrame::ExecuteCommand(const wxString &id)
{
    if (id.StartsWith("external:")) return m_External.Run(id);
    const auto *cd = FindCommandById(id);
    bool checked;
    if (!cd || !CommandEnabled(*this, *cd, checked)) return false;
    if (cd->menu_id)
    {
        wxCommandEvent event(wxEVT_MENU, cd->menu_id);
        event.SetEventObject(this);
        if (cd->kind == wxITEM_CHECK)
            event.SetInt(!checked);
        return ProcessWindowEvent(event);
    }
    g_ActiveMadEdit->ProcessCommand(cd->command);
    return true;
}

bool MadEditFrame::CanUseMacro() const
{
    return !m_Playing && !Previewing() && CanEditSingleSelection() &&
           g_ActiveMadEdit->GetEditMode() == emTextMode;
}

namespace
{
bool ValidMacroName(const wxString &name)
{
    if (name.empty() || name.size() > 64 || name[0] == ' ' || name.Last() == ' ') return false;
    for (auto c : name)
        if (!wxIsalnum(c) && c != ' ' && c != '-' && c != '_') return false;
    return true;
}
}

bool MadEditFrame::Recordable(int command, bool lineMenu)
{
    // Persistence and recording share a positive list. Never dispatch an
    // arbitrary menu name or numeric command obtained from a config file.
    if (lineMenu) return command >= menuDuplicateLines && command <= menuToggleComment;
    return (command >= ecCharFirst && command <= ecCharLast && !(command >= 0xd800 && command <= 0xdfff)) ||
           (command > ecCaretCommandFirst && command < ecCaretCommandLast) ||
           (command > ecSelCommandFirst && command < ecSelCommandLast) ||
           (command >= ecReturn && command <= ecBackSpace) ||
           (command >= ecIncreaseIndent && command <= ecInvertCase) ||
           command == ecDeleteLine || command == ecSelectAll;
}

bool MadEditFrame::SaveMacro(const wxString &name)
{
    if (!ValidMacroName(name) || m_Recording || m_Playing || m_Macro.empty()) return false;
    wxString data = "v1";
    for (const auto &step : m_Macro)
    {
        const auto token = step.lineMenu ? MadKeyBindings::MenuIdToText(step.command) :
            step.command <= ecCharLast ? wxString::Format("U+%X", unsigned(step.command)) :
                                          MadKeyBindings::CommandToText(step.command);
        if (token.empty()) return false;
        data += " " + token;
    }
    return m_Config->Write("/Macros/" + name, data);
}

bool MadEditFrame::LoadMacro(const wxString &name)
{
    wxString data;
    if (!ValidMacroName(name) || m_Recording || m_Playing || !m_Config->Read("/Macros/" + name, &data) ||
        data.size() > 512 * 1024 || !data.StartsWith("v1 ")) return false;
    std::vector<MacroStep> steps;
    wxStringTokenizer tokens(data.Mid(3), " ");
    while (tokens.HasMoreTokens())
    {
        const auto token = tokens.GetNextToken();
        const bool menu = token.StartsWith("menu");
        int command;
        if (token.StartsWith("U+"))
        {
            long code;
            if (!token.Mid(2).ToLong(&code, 16) || code < ecCharFirst || code > ecCharLast ||
                wxString::Format("U+%X", unsigned(code)) != token) return false;
            command = int(code);
        }
        else command = menu ? MadKeyBindings::TextToMenuId(token) : MadKeyBindings::TextToCommand(token);
        if (!Recordable(command, menu) || steps.size() == 8192) return false;
        steps.push_back({command, menu});
    }
    if (steps.empty()) return false;
    m_Macro.swap(steps);
    return true;
}

void MadEditFrame::OnNamedMacro(wxCommandEvent &event)
{
    if (m_Recording || m_Playing) return;
    if (event.GetId() == menuSaveMacro)
    {
        const auto name = wxGetTextFromUser(_("Macro name (letters, numbers, spaces, - or _)"),
                                            _("Save Macro"), {}, this);
        if (name.empty()) return;
        if (ValidMacroName(name) && m_Config->HasEntry("/Macros/" + name) &&
            wxMessageBox(_("Replace this saved macro?"), _("Save Macro"), wxYES_NO | wxNO_DEFAULT, this) != wxYES)
            return;
        if (!SaveMacro(name)) wxMessageBox(_("Invalid macro name or recording."), _("Save Macro"),
                                           wxOK | wxICON_WARNING, this);
        return;
    }
    wxArrayString names;
    if (m_Config->HasGroup("/Macros"))
    {
        const auto path = m_Config->GetPath();
        m_Config->SetPath("/Macros");
        long cookie;
        wxString name;
        for (bool more = m_Config->GetFirstEntry(name, cookie); more; more = m_Config->GetNextEntry(name, cookie))
            if (ValidMacroName(name)) names.Add(name);
        m_Config->SetPath(path);
    }
    if (names.empty()) { SetStatusText(_("No saved macros.")); return; }
    names.Sort();
    const bool remove = event.GetId() == menuDeleteMacro;
    const auto title = remove ? _("Delete Saved Macro") : _("Run Saved Macro");
    wxSingleChoiceDialog dialog(this, _("Choose a saved macro"), title, names);
    if (dialog.ShowModal() != wxID_OK) return;
    const auto name = dialog.GetStringSelection();
    if (remove)
    {
        if (wxMessageBox(_("Delete this saved macro?"), title, wxYES_NO | wxNO_DEFAULT, this) == wxYES)
            m_Config->DeleteEntry("/Macros/" + name);
    }
    else if (CanUseMacro() && LoadMacro(name)) RunMacro();
    else wxMessageBox(_("Cannot run this macro. Check the commands and the active document."),
                      title, wxOK | wxICON_WARNING, this);
}

void MadEditFrame::RecordEditorStep(MadEdit *edit, int command, bool lineMenu)
{
    if (!m_Recording || edit != g_ActiveMadEdit || !CanUseMacro() || !Recordable(command, lineMenu)) return;
    if (m_Macro.size() == 8192)
    {
        m_Recording = false;
        SetStatusText(_("Macro limit reached. Recording stopped."));
        return;
    }
    m_Macro.push_back({command, lineMenu});
}

void MadEditFrame::RunMacro()
{
    if (m_Recording || !CanUseMacro()) return;
    auto *target = g_ActiveMadEdit;
    m_Playing = true;
    for (const auto &step : m_Macro)
    {
        if (target != g_ActiveMadEdit || target->IsReadOnly() ||
            target->GetEditMode() != emTextMode || target->MultipleSelections()) break;
        if (step.lineMenu)
        {
            if (!ExecuteCommand(MadKeyBindings::MenuIdToText(step.command))) break;
        }
        else target->ProcessCommand(step.command);
    }
    m_Playing = false;
}

void MadEditFrame::OnDiffFiles(wxCommandEvent &event)
{
    struct Source : MadQuickSource
    {
        std::vector<std::pair<MadQuickItem, MadViewState>> entries;
        wxString selected;
        MadQuickCandidates Query(const wxString &input) override
        {
            MadQuickCandidates result{input, {}, 16};
            result.items.push_back({"browse", _("Choose File..."), {}, {}});
            for (const auto &entry : entries) result.items.push_back(entry.first);
            return result;
        }
        void Confirm(const wxString &id) override { selected = id; }
    };
    MadViewState sides[2];
    if (event.GetEventObject() == m_SideBar)
    {
        const auto files = m_SideBar->SelectedFiles();
        if (files.size() != 2) return;
        for (int i = 0; i < 2; ++i) sides[i].path = files[i];
    }
    else for (int i = 0; i < 2; ++i)
    {
        const auto title = i ? _("Diff Files - Right") : _("Diff Files - Left");
        auto &side = sides[i];
        if (OpenedFileCount())
        {
            Source source;
            for (int index = 0; index < OpenedFileCount(); ++index)
            {
                auto *editor = m_Notebook->EditorAt(index);
                MadViewState target;
                target.id = editor->Document().Id();
                target.path = editor->GetFileName();
                if (i && target.id == sides[0].id) continue;
                MadQuickItem item{wxString::Format("%d", index), m_Notebook->GetPageText(index),
                    editor->IsModified() ? _("Modified") : _("Open"), target.path};
                source.entries.emplace_back(item, target);
            }
            MadQuickPanel panel(this, title, source);
            panel.Run();
            if (source.selected.empty()) return;
            for (const auto &entry : source.entries)
                if (entry.first.id == source.selected) side = entry.second;
        }
        if (!side.id)
        {
            wxFileDialog file(this, title, {}, {}, wxFileSelectorDefaultWildcardStr,
                              wxFD_OPEN | wxFD_FILE_MUST_EXIST);
            if (file.ShowModal() != wxID_OK) return;
            side.path = file.GetPath();
        }
    }
    ++m_PreviewDepth;
    MadCompareFiles(*this, m_Tasks, sides[0], sides[1]);
    CallAfter([this] { --m_PreviewDepth; });
}

void MadEditFrame::OnUpdateSideBar(wxUpdateUIEvent &event)
{
    event.Enable(!InFocusMode() && !m_Workspace.Root().empty());
    if (event.GetId() == menuSideBar)
        event.Check(m_SideBar && m_AuiManager.GetPane(m_SideBar).IsShown());
}

void MadEditFrame::OnSideBar(wxCommandEvent &event)
{
    if (InFocusMode()) return;
    const bool show = event.GetId() == menuFocusSideBar || event.IsChecked();
    m_AuiManager.GetPane(m_SideBar).Show(show);
    m_AuiManager.Update();
    if (show) m_SideBar->FocusTree();
    else if (g_ActiveMadEdit) g_ActiveMadEdit->SetFocus();
}

void MadEditFrame::ApplyPerformance(MadPerformance options)
{
    m_Completion.Cancel();
    options.LoadLimits(*m_Config);
    const bool indexing = options.Enabled(MadFeature::BackgroundIndex);
    const bool limitsChanged = options.TextLimit(MadSymbols::MaxBytes) !=
                               m_Performance.TextLimit(MadSymbols::MaxBytes);
    const bool refresh = indexing != m_Performance.Enabled(MadFeature::BackgroundIndex) || limitsChanged;
    if (!options.Enabled(MadFeature::ExternalCommands) || limitsChanged) m_External.Reset();
    const bool highlightChanged = options.Highlighting() != m_Performance.Highlighting() ||
                                  options.LanguageLevels() != m_Performance.LanguageLevels();
    m_Performance = options;
    m_Performance.Save(*m_Config);
    if (highlightChanged)
        for (size_t i = 0; i < m_Notebook->GetPageCount(); ++i)
            m_Notebook->EditorAt(i)->RefreshHighlighting();
    m_Recovery.Configure();
    m_Display->RefreshMinimap();
    if (!options.Enabled(MadFeature::WatchWorkspace))
    {
        m_FolderTimer.Stop();
        m_Workspace.StopWatching();
    }
    else if (!Watching() && !m_Workspace.Root().empty()) m_FolderTimer.Start(2000);
    if (refresh)
    {
        if (indexing) RefreshSymbols();
        else m_SymbolIndex.Clear();
    }
    m_Changes->Configure(limitsChanged);
    m_Folding.Refresh();
}

void MadEditFrame::ToggleFeature(MadFeature feature)
{
    auto options = m_Performance;
    options.Set(feature, !options.Selected(feature));
    ApplyPerformance(options);
}

void MadEditFrame::OnUpdateFolder(wxUpdateUIEvent &event)
{
    if (event.GetId() == menuWatchWorkspace) event.Check(m_Performance.Enabled(MadFeature::WatchWorkspace));
    else if (event.GetId() == menuSwitchWorkspace) event.Enable(m_RecentWorkspaces.GetCount() != 0);
    else event.Enable(!m_Workspace.Root().empty());
}

void MadEditFrame::OnFolder(wxCommandEvent &event)
{
    if (event.GetId() == menuOpenProject)
    {
        wxFileDialog dialog(this, _("Open Project"), {}, {}, _("MadEdit Nova projects (*.mad-project)|*.mad-project"),
                            wxFD_OPEN | wxFD_FILE_MUST_EXIST);
        if (dialog.ShowModal() == wxID_OK) OpenProject(dialog.GetPath());
        return;
    }
    if (event.GetId() == menuSaveProjectAs || event.GetId() == menuAddProjectFolder)
    {
        MadProject project = m_Project;
        if (project.roots.empty()) return;
        if (project.file.empty())
        {
            project.roots.clear();
            if (!project.Add(m_Workspace.Root())) return;
        }
        if (event.GetId() == menuAddProjectFolder)
        {
            wxDirDialog add(this, _("Add Folder to Project"), {}, wxDD_DIR_MUST_EXIST);
            if (add.ShowModal() != wxID_OK) return;
            if (!project.Add(add.GetPath()))
            {
                SetStatusText(_("Cannot add this folder. Check for duplicates and the project limit."));
                return;
            }
        }
        wxFileName name(project.file);
        wxFileDialog save(this, _("Save Project As"), name.GetPath(), name.GetFullName(),
                          _("MadEdit Nova projects (*.mad-project)|*.mad-project"), wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
        if (save.ShowModal() == wxID_OK)
        {
            if (project.SaveAs(save.GetPath())) OpenProject(save.GetPath());
            else SetStatusText(_("Cannot save the project."));
        }
        return;
    }
    if (event.GetId() == menuWatchWorkspace)
    {
        ToggleFeature(MadFeature::WatchWorkspace);
        return;
    }
    if (event.GetId() == menuSwitchWorkspace)
    {
        struct Recent : MadQuickSource
        {
            std::vector<MadQuickItem> items;
            wxString selected;
            MadQuickCandidates Query(const wxString &filter) override { return {filter, items}; }
            void Confirm(const wxString &id) override { selected = id; }
        } source;
        for (size_t i = 0; i < m_RecentWorkspaces.GetCount(); ++i)
        {
            const auto path = m_RecentWorkspaces.GetHistoryFile(i);
            source.items.push_back({path, path, path == (m_Project.file.empty() ? m_Workspace.Root() : m_Project.file) ? _("Current workspace") : wxString(), {}});
        }
        MadQuickPanel panel(this, _("Switch Workspace"), source);
        panel.Run();
        if (source.selected.empty()) return;
        if (wxFileExists(source.selected)) { OpenProject(source.selected); return; }
        if (!wxDirExists(source.selected))
        {
            SetStatusText(_("Workspace folder is unavailable"));
            return;
        }
        OpenFolder(source.selected);
        return;
    }
    if (event.GetId() == menuRefreshFolder)
    {
        if (!m_Project.file.empty()) OpenProject(m_Project.file);
        else if (!m_Workspace.Root().empty()) RefreshWorkspace();
        return;
    }
    wxDirDialog dialog(this, _("Open Folder"), m_Workspace.Root(), wxDD_DIR_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK)
    {
        OpenFolder(dialog.GetPath());
        ExecuteCommand("menuFocusSideBar");
    }
}

void MadEditFrame::RememberProject()
{
    if (g_DoNotSaveSettings || m_Project.file.empty()) return;
    auto view = m_Project.Recall(*m_Config);
    if (!InFocusMode()) view.sidebar = m_AuiManager.GetPane(m_SideBar).IsShown();
    view.active = g_ActiveMadEdit ? g_ActiveMadEdit->GetFileName() : wxString();
    view.layout = CaptureLayout();
    m_Project.Remember(*m_Config, view);
}

void MadEditFrame::OpenFolder(const wxString &root)
{
    UseProject(MadProject::Folder(root));
}

bool MadEditFrame::OpenProject(const wxString &file)
{
    MadProject project;
    if (!project.Load(file))
    {
        SetStatusText(_("Invalid or unreadable MadEdit Nova project."));
        return false;
    }
    auto first = std::find_if(project.roots.begin(), project.roots.end(),
        [](const MadRoot &root) { return wxDirExists(root.path); });
    if (first == project.roots.end())
    {
        SetStatusText(_("No project folders are available."));
        return false;
    }
    UseProject(std::move(project));
    return true;
}

void MadEditFrame::UseProject(MadProject project)
{
    m_External.Reset();
    m_Build.Reset();
    m_Completion.Cancel();
    m_Shortcuts.Cancel();
    const auto &path = project.file.empty() ? project.roots.front().path : project.file;
    const bool same = path == (m_Project.file.empty() ? m_Workspace.Root() : m_Project.file);
    if (!same) RememberProject();
    auto view = g_DoNotSaveSettings ? MadProject::View{} : project.Recall(*m_Config);
    if (!same && !InFocusMode())
    {
        m_AuiManager.GetPane(m_SideBar).Show(view.sidebar);
        m_AuiManager.Update();
    }
    m_RecentWorkspaces.AddFileToHistory(path);
    m_Project = std::move(project);
    RefreshWorkspace();
    m_Settings.WorkspaceChanged(*this);
    if (!same) RestoreLayout(view.layout);
    if (!same && !view.active.empty())
    {
        int page;
        if (GetEditByFileName(view.active, page)) m_Notebook->SetSelection(page);
    }
}

void MadEditFrame::RefreshWorkspace()
{
    if (m_Project.roots.empty()) return;
    if (m_Performance.Enabled(MadFeature::WatchWorkspace)) m_FolderTimer.Start(2000);
    m_Workspace.OpenProject(m_Tasks, m_Project, MadExclusions(
        m_Config->Read("/MadEdit/WorkspaceExclude", ".git;.svn;.hg;node_modules") + ";" + m_Project.exclude),
        Watching());
}

bool MadGotoSource::Changed() const
{
    return !scanning || folderVersion != frame.Workspace().Version() ||
           (indexing && indexVersion != frame.SymbolIndex().Version());
}

MadGotoSource::MadGotoSource(MadEditFrame &owner, Mode use)
    : frame(owner), origin(g_ActiveMadEdit ? g_ActiveMadEdit->CaptureView() : MadViewState{}),
      mode(use), previousPage(g_PrevPageID)
{
    ++frame.m_PreviewDepth;
}

MadGotoSource::~MadGotoSource()
{
    if (manualIndex && !frame.Performance().Enabled(MadFeature::BackgroundIndex)) frame.SymbolIndex().Clear();
    // The native dialog may post its activation event after ShowModal
    // returns. Keep reload prompts suppressed through that event.
    frame.CallAfter([owner = &frame] { --owner->m_PreviewDepth; });
}

void MadGotoSource::AddFile(MadQuickCandidates &result, const wxString &path, int line)
{
    wxString key = "file:" + path;
#ifdef __WXMSW__
    key.MakeLower();
#endif
    if (targets.count(key) || !wxFileExists(path)) return;
    int page;
    auto *editor = frame.GetEditByFileName(path, page);
    if (editor && editor != temporary) return;
    auto &state = targets[key];
    state.path = path;
    state.line = line;
    result.items.push_back({key, wxFileName(path).GetFullName(), _("Recent"), path});
}

void MadGotoSource::RestoreSearch()
{
    if (savedMarks)
    {
        auto *editor = frame.FindDocument(origin.id);
        if (editor && scan.Current(editor->Document()))
            editor->SetTextMarks(std::move(*savedMarks));
        savedMarks.reset();
    }
    scan = MadMatchScan{};
}

MadQuickCandidates MadGotoSource::Search(const wxString &text)
{
    MadQuickCandidates result;
    auto *editor = frame.FindDocument(origin.id);
    if (!editor || editor->GetEditMode() != emTextMode || !editor->IsTextFile())
    {
        status = _("Text mode is required.");
        return result;
    }
    if (!scan.Current(editor->Document()) || scan.query.text != text)
    {
        RestoreSearch();
        savedMarks = editor->TextMarks();
        editor->SetTextMarks({});
        scan = MadMatchScan({text});
    }
    if (scan.state == MadScanState::Pending)
    {
        editor->FindTextAll(scan);
        if (scan.state == MadScanState::Complete) editor->SetTextMarks(scan.marks);
    }
    if (Pending()) status = _("Searching...");
    if (scan.state == MadScanState::TooMany) status = _("Too many matches. Narrow the search.");
    const auto *matches = scan.CompleteMatches(editor->Document());
    if (!matches) return result;
    // Limit only the list of previews. All matches are marked in the editor.
    const size_t count = std::min<size_t>(matches->size(), 1000);
    for (size_t index = 0; index < count; ++index)
    {
        const auto range = (*matches)[index];
        const auto key = wxString::Format("%zu", index);
        auto &target = targets[key];
        target.id = origin.id;
        target.caret.pos = range.end;
        target.selection = MadDirectedRegion{range, false};
        const int line = editor->GetLineByPos(range.begin);
        wxString context;
        editor->GetLine(context, line, 120);
        result.items.push_back({key, context, wxString::Format(_("Line %d"), line + 1), {}});
    }
    return result;
}

MadQuickCandidates MadGotoSource::Query(const wxString &input)
{
    targets.clear();
    revisions.clear();
    indexing = false;
    status.clear();
    scanning = false;
    folderVersion = frame.Workspace().Version();
    std::set<wxString> opened;
    if (mode == Mode::Project) return Project({}, input);
    if (mode == Mode::Definition || mode == Mode::References) return LookupSymbol(input);
    if (input.StartsWith("#")) return Search(input.Mid(1));
    RestoreSearch();
    if (input.StartsWith("@")) return Symbols(input.Mid(1));
    const auto separator = input.find('@');
    if (separator != wxString::npos && !frame.Workspace().Root().empty())
        return Project(input.Left(separator), input.Mid(separator + 1));
    const auto query = MadGotoQuery::Parse(input);
    MadQuickCandidates result{query.file, {}, 16};
    if (!query.valid) return result;
    const bool currentOnly = query.file.empty() && query.line;
    for (int index = 0; index < frame.OpenedFileCount(); ++index)
    {
        auto *editor = frame.m_Notebook->EditorAt(index);
        if (editor == temporary) continue;
        auto path = editor->GetFileName();
#ifdef __WXMSW__
        path.MakeLower();
#endif
        if (!path.empty()) opened.insert(path);
        const auto id = editor->Document().Id();
        if (currentOnly && id != origin.id) continue;
        const wxString key = wxString::Format("tab:%llu", static_cast<unsigned long long>(id));
        auto &state = targets[key];
        state.id = id;
        state.line = query.line;
        auto title = frame.m_Notebook->GetPageText(index);
        if (title.EndsWith("*")) title.RemoveLast();
        MadQuickItem item{key, title, editor->IsModified() ? _("Modified") : _("Open"), editor->GetFileName()};
        if (id == origin.id)
            result.items.insert(result.items.begin(), item);
        else
            result.items.push_back(item);
    }
    if (!currentOnly)
        for (size_t i = 0; i < frame.m_RecentFiles->GetCount(); ++i)
            AddFile(result, frame.m_RecentFiles->GetHistoryFile(i), query.line);
    if (!currentOnly)
    {
        const auto &folder = frame.Workspace();
        scanning = folder.Scanning();
        if (scanning) status = _("Scanning folder...");
        else if (folder.Status() == MadTaskStatus::Limit) status = _("Folder limit reached. Some files may be missing.");
        else if (folder.Status() != MadTaskStatus::Ok) status = _("Cannot read folder.");
        for (const auto &relative : folder.Paths())
        {
            const auto path = folder.Absolute(relative);
            auto normalized = path;
#ifdef __WXMSW__
            normalized.MakeLower();
#endif
            const auto key = "file:" + normalized;
            if (opened.count(normalized) || targets.count(key)) continue;
            auto &target = targets[key];
            target.path = path;
            target.line = query.line;
            result.items.push_back({key, relative, _("Folder"), {}});
        }
    }
    return result;
}

void MadGotoSource::Restore()
{
    if (saved)
    {
        if (auto *editor = frame.FindDocument(saved->id)) editor->Visit(*saved);
        saved.reset();
    }
    if (temporary)
    {
        const bool check = g_CheckModTimeForReload;
        g_CheckModTimeForReload = false;
        frame.m_Notebook->DeletePage(GetIdByEdit(temporary));
        temporary = nullptr;
        frame.UpdateAfterPageClose();
        g_CheckModTimeForReload = check;
    }
    if (origin.id && !frame.Navigate(origin, MadVisit::Preview))
        frame.SetStatusText(_("The original tab is no longer available."));
    g_PrevPageID = previousPage;
}

std::unique_ptr<MadEdit> MadEditFrame::LoadPreview(wxWindow *parent, const wxString &path, wxString &status)
{
    const auto budget = std::min(m_Config->ReadLong("/MadEdit/MaxTextFileSize", 10000000),
                                 m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000));
    const auto size = wxFileName::GetSize(path);
    if (size == wxInvalidSize || !wxFile::Access(path, wxFile::read))
    {
        status = _("Cannot read file.");
        return {};
    }
    if (budget <= 0 || size.GetValue() > static_cast<unsigned long long>(budget))
    {
        status = _("Too large to preview. Press Enter to open.");
        return {};
    }
    // Avoid OpenFile, which updates recent files and may reuse an empty draft.
    auto preview = std::make_unique<MadEdit>(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS);
    preview->Hide();
    preview->SetStorePropertiesToGlobalConfig(false);
    wxString encoding, font;
    int sizeHint;
    g_FileCaretPosManager.GetRestoreData(path, encoding, font, sizeHint);
    if (!preview->LoadFromFile(path, encoding) || !preview->IsTextFile())
    {
        status = _("Text preview unavailable. Press Enter to open.");
        return {};
    }
    preview->SetReadOnly(true);
    return preview;
}

void MadGotoSource::Preview(const wxString &id)
{
    Restore();
    auto it = targets.find(id);
    retry = it != targets.end() && !it->second.path.empty() && folderVersion != frame.Workspace().Version();
    if (retry || it == targets.end() || !Current(id)) return;
    auto target = it->second;
    if (auto *editor = frame.FindDocument(target.id))
        saved = editor->CaptureView();
    else if (!target.path.empty())
    {
        temporary = frame.LoadPreview(frame.m_Notebook, target.path, status).release();
        if (!temporary) return;
        target.id = temporary->Document().Id();
        frame.m_Notebook->AddPage(temporary, wxFileName(target.path).GetFullName(), false);
    }
    if (!frame.Navigate(target, MadVisit::Preview)) status = _("Preview unavailable.");
    else if (savedMarks)
    {
        unsigned long index;
        if (id.ToULong(&index))
        {
            g_ActiveMadEdit->SetCurrentMatch(index);
            const auto count = scan.marks.ranges.size();
            status = wxString::Format("%lu / %zu", index + 1, count);
            if (count > targets.size()) status += _(" (showing first 1000)");
        }
    }
}

void MadGotoSource::Confirm(const wxString &id)
{
    Restore();
    auto it = targets.find(id);
    auto *editor = frame.FindDocument(origin.id);
    if (it == targets.end() || !Current(id) ||
        (!it->second.path.empty() && folderVersion != frame.Workspace().Version()) ||
        (savedMarks && (!editor || !scan.Current(editor->Document()))) ||
        !frame.Navigate(it->second))
    {
        RestoreSearch();
        frame.SetStatusText(_("The navigation target is no longer available."));
        return;
    }
    if (savedMarks)
    {
        unsigned long index;
        if (id.ToULong(&index)) scan.marks.current = index;
        if (!g_SearchDialog) g_SearchDialog = new MadSearchDialog(&frame, -1);
        g_SearchDialog->AdoptMatches(std::move(scan));
        savedMarks.reset();
    }
    else if (g_SearchDialog && g_ActiveMadEdit->Document().Id() != origin.id)
        g_SearchDialog->RequestUpdate();
}

void MadGotoSource::Cancel()
{
    RestoreSearch();
    Restore();
}

void MadEditFrame::OnGotoAnything(wxCommandEvent &)
{
    MadGotoSource source(*this);
    MadQuickPanel panel(this, _("Goto Anything"), source);
    panel.Run();
}

void MadEditFrame::OnCommandPalette(wxCommandEvent &)
{
    class CommandSource : public MadQuickSource
    {
    public:
        explicit CommandSource(MadEditFrame &frame) : m_frame(frame) {}

        MadQuickCandidates Query(const wxString &input) override
        {
            MadQuickCandidates result{input, {}};
            for(const auto &command : m_frame.ListCommands())
            {
                if(command.enabled && command.id != "menuCommandPalette")
                    result.items.push_back({command.id, command.title, wxJoin(command.keys, ',', 0),
                                            command.title == command.original ? wxString() : command.original});
            }
            if (!input.empty())
                for (const auto &topic : MadOptionsDialog::Topics())
                    if (topic.Matches(input))
                    {
                        const auto label = _("Options") + L"  ›  " + topic.title;
                        result.items.push_back({"setting:" + topic.key, label, {},
                                                MadQuickMatches(label, input) ? wxString() : input});
                    }
            return result;
        }

        void Confirm(const wxString &id) override
        {
            wxString key;
            if (id.StartsWith("setting:", &key))
            {
                wxCommandEvent open(wxEVT_MENU, menuOptions);
                open.SetString(key);
                m_frame.ProcessWindowEvent(open);
            }
            else m_frame.ExecuteCommand(id);
        }

    private:
        MadEditFrame &m_frame;
    };

    CommandSource source(*this);
    MadQuickPanel panel(this, _("Command Palette"), source);
    panel.Run();
}

wxString MadEditFrame::NavigationPrompt()
{
    wxString prompt = _("Apply these shortcuts? Turn this option off to restore your shortcuts.");
    prompt += "\n";
    const auto commands = ListCommands();
    for(const auto &binding : navigationKeys)
    {
        const auto key = ShortCutToString(binding.first);
        const auto target = MadKeyBindings::MenuIdToText(binding.second);
        wxString from, to;
        for(const auto &command : commands)
        {
            if(command.id == target)
                to = command.title;
            else if(command.keys.Index(key) != wxNOT_FOUND)
                from = command.title;
        }
        prompt += "\n" + key + "   ";
        if(!from.empty())
            prompt += from + " -> ";
        prompt += to;
    }
    return prompt;
}

void MadEditFrame::OnSublimeNavigation(wxCommandEvent &)
{
    if (!m_SublimeNavigation &&
        wxMessageBox(NavigationPrompt(), _("Sublime Navigation Shortcuts"),
                     wxOK | wxCANCEL | wxCANCEL_DEFAULT | wxICON_QUESTION, this) != wxOK)
    {
        WxMenuBar1->Check(menuSublimeNavigation, false);
        return;
    }
    SetSublimeNavigation(!m_SublimeNavigation);
}

void MadEditFrame::SetSublimeNavigation(bool enabled)
{
    m_SublimeNavigation = enabled;
    m_Config->Write("/MadEdit/SublimeNavigation", enabled);
    WxMenuBar1->Check(menuSublimeNavigation, enabled);
    MadEdit::ms_KeyBindings.SetMenuOverrides(enabled ? navigationKeys : MadMenuOverrides{});
    ResetAcceleratorTable();
}

void MadEditFrame::ResetAcceleratorTable()
{
    m_Shortcuts.Reload();
    for(auto *cd = CommandTable; cd->menu_level >= 0; ++cd)
    {
        if(!cd->menu_id || cd->menu_ptr)
            continue;
        const auto keys = MadEdit::ms_KeyBindings.EffectiveKeys(cd->menu_id, cd->command);
        auto *item = WxMenuBar1->FindItem(cd->menu_id);
        const wxString label = item->GetItemLabel().BeforeFirst('\t') +
                               (keys.empty() ? wxString() : "\t" + keys[0]);
        if(label != item->GetItemLabel())
            item->SetItemLabel(label);
    }

    vector<wxAcceleratorEntry> entries;
    MadEdit::ms_KeyBindings.BuildAccelEntries(true, entries);
    if(entries.size()>0)
    {
        wxAcceleratorTable accel(int(entries.size()), &entries[0]);
        this->SetAcceleratorTable(accel);
    }
    else
        SetAcceleratorTable(wxNullAcceleratorTable);
}

void MadEditFrame::OnNotebookPageChanging(wxAuiNotebookEvent& event)
{
    m_Completion.Cancel();
    m_Shortcuts.Cancel();
	g_PrevPageID = event.GetOldSelection();
}

void MadEditFrame::OnNotebookPageChanged(wxAuiNotebookEvent& event)
{
    m_Notebook->ConnectMouseClick();
    g_ActiveMadEdit=m_Notebook->EditorAt(m_Notebook->GetSelection());
    if (g_ActiveMadEdit) g_ActiveMadEdit->EnsureViews();
    m_Folding.Refresh();
    if (g_SearchDialog && !Previewing()) g_SearchDialog->RequestUpdate();

    int now=event.GetSelection();
    int old=event.GetOldSelection();
    if(event.GetEventObject()==this)
    {
        old=event.GetOldSelection();
    }

    //wxLogDebug(wxT("curr :%d,  prev: %d"), now, old);

    if(old!=now && old>=0)
    {
        g_PrevPageID=old;
    }

    //wxLogMessage( wxString()<<int(g_ActiveMadEdit));
    if(g_ActiveMadEdit!=NULL)
    {
        g_ActiveMadEdit->SetFocus();

        wxString title=g_ActiveMadEdit->GetFileName();
        if (!Previewing() && m_SideBar) m_SideBar->Reveal(title);
        if(title.IsEmpty())
        {
            title=m_Notebook->GetPageText(event.GetSelection());
        }

        if(g_ActiveMadEdit->IsModified() && title[title.Len()-1]!=wxT('*'))
            title += wxT('*');

        SetTitle(wxString(wxT("MadEdit Nova - ["))+ title +wxString(wxT("] ")));

        OnEditSelectionChanged(g_ActiveMadEdit);
        OnEditStatusChanged(g_ActiveMadEdit);

        if(g_CheckModTimeForReload && !m_PreviewDepth)
        {
            g_ActiveMadEdit->ReloadByModificationTime();
        }
    }
    else
    {
        SetTitle(wxString(wxT("MadEdit Nova ")));
    }
}

void MadEditFrame::OnNotebookPageClosing(wxAuiNotebookEvent& event)
{
    if(m_PageClosing)
    {
        return;
    }

    m_PageClosing=true;
    if(QueryCloseFile(event.GetSelection())==false)
    {
        event.Veto();
    }
    m_PageClosing=false;
}

void MadEditFrame::OnNotebookPageClosed(wxAuiNotebookEvent&)
{
    UpdateAfterPageClose();
}

void MadEditFrame::UpdateAfterPageClose()
{
    if(m_Notebook->GetPageCount()==0)
    {
        g_ActiveMadEdit=NULL;
        SetTitle(wxString(wxT("MadEdit Nova ")));
        OnEditSelectionChanged(NULL);
        OnEditStatusChanged(NULL);
    }
    else
    {
        MadEdit *madedit=m_Notebook->EditorAt(m_Notebook->GetSelection());
        if(g_ActiveMadEdit != madedit)
        {
            g_ActiveMadEdit=madedit;
            OnEditSelectionChanged(g_ActiveMadEdit);
            OnEditStatusChanged(g_ActiveMadEdit);

            wxString title=g_ActiveMadEdit->GetFileName();
            if(title.IsEmpty())
            {
                title=m_Notebook->GetPageText( m_Notebook->GetSelection() );
            }

            if(g_ActiveMadEdit->IsModified() && title[title.Len()-1]!=wxT('*'))
                title += wxT('*');

            SetTitle(wxString(wxT("MadEdit Nova - ["))+ title +wxString(wxT("] ")));
        }
        if (!m_PreviewDepth) g_ActiveMadEdit->ReloadByModificationTime();
    }
}

void MadEditFrame::OnActivate(wxActivateEvent &evt)
{
    if(evt.GetActive() && g_ActiveMadEdit && !m_PreviewDepth)
    {
        g_ActiveMadEdit->SetFocus();
        g_ActiveMadEdit->ReloadByModificationTime();
    }
    evt.Skip();
}

//---------------------------------------------------------------------------

void MadEditFrame::LoadMenuKeys(wxConfigBase *config)
{
    wxString key, menu;
    long idx=0;
    bool kcont=config->GetNextEntry(key, idx);
    while(kcont)
    {
        config->Read(key, &menu);

        int menuid=MadKeyBindings::TextToMenuId(menu);
        MadEditShortCut sc=StringToShortCut(key);
        if(menuid!=0 && sc!=0)
        {
            MadEdit::ms_KeyBindings.Add(sc, true, menuid, true);
        }

        kcont=config->GetNextEntry(key, idx);
    }
}

wxString MadEditFrame::GetMenuKey(const wxString &menu, const wxString &defaultkey)
{
    wxString key = MadEdit::ms_KeyBindings.GetKeyByMenuText(menu);
    if(!key.IsEmpty())
    {
        return wxString(wxT("\t"))+key;
    }

    // defaultkey is empty
    if(defaultkey.IsEmpty())
    {
        return wxEmptyString;
    }

    // check the defaultkey is applied to other menuitem or not
    if(MadEdit::ms_KeyBindings.KeyIsAssigned(defaultkey))
    {
        return wxEmptyString;
    }

    // the defaultkey doesn't apply yet, add it
    int menuid=MadKeyBindings::TextToMenuId(menu);
    MadEditShortCut sc=StringToShortCut(defaultkey);
    if(menuid!=0 && sc!=0)
    {
        MadEdit::ms_KeyBindings.Add(sc, true, menuid, true);
    }

    return wxString(wxT("\t"))+defaultkey;
}

void MadEditFrame::OnInfoNotebookSize(wxSizeEvent &evt)
{
    wxAuiPaneInfo &pinfo=g_MainFrame->m_AuiManager.GetPane(g_MainFrame->m_InfoNotebook);
    if(pinfo.IsOk())// && pinfo.IsShown())
    {
        wxSize size;
        if(pinfo.IsDocked())
        {
            size=g_MainFrame->m_InfoNotebook->GetSize();
        }
        else
        {
            if(pinfo.frame != NULL)
            {
                size=pinfo.frame->GetSize();
            }
            else
            {
                size.x=0;
            }
        }

        if(size.x>16 && size.y>16)
        {
            if(pinfo.IsDocked())
            {
                if(pinfo.dock_direction==wxAUI_DOCK_TOP || pinfo.dock_direction==wxAUI_DOCK_BOTTOM)
                {
                    pinfo.floating_size.y = size.y;
                    pinfo.best_size.y = size.y;
                    g_MainFrame->m_Config->Write(wxT("/MadEdit/InfoWindowHeight"), size.y);
                }
                else
                {
                    pinfo.floating_size.x = size.x;
                    pinfo.best_size.x = size.x;
                    g_MainFrame->m_Config->Write(wxT("/MadEdit/InfoWindowWidth"), size.x);
                }
            }
            else //IsFloating()
            {
                pinfo.BestSize(size);
                g_MainFrame->m_Config->Write(wxT("/MadEdit/InfoWindowWidth"), size.x);
                g_MainFrame->m_Config->Write(wxT("/MadEdit/InfoWindowHeight"), size.y);
            }
        }
    }
    evt.Skip();
}

void MadEditFrame::OnFindInFilesResultsDClick(wxMouseEvent& event)
{
    int flags;
    auto item = m_FindInFilesResults->HitTest(event.GetPosition(), flags);
    if (!item.IsOk() || !m_FindInFilesResults->GetItemData(item)) event.Skip();
    else if (!GoToFindResult(item)) SetStatusText(_("The search result is stale. Run the search again."));
}

bool MadEditFrame::GoToFindResult(wxTreeItemId item)
{
    if (!item.IsOk()) return false;
    auto *data = static_cast<CaretPosData *>(m_FindInFilesResults->GetItemData(item));
    if (!data || (data->revision && !data->revision->Current(*this))) return false;
    MadViewState target;
    target.id = data->draft;
    if (!target.id) target.path = data->filename;
    target.caret.pos = data->epos;
    target.selection = MadDirectedRegion{{data->bpos, data->epos}, false};
    return Navigate(target, MadVisit::Confirm, data->revision ? data->revision->encoding : wxString());
}

void MadEditFrame::ResetFindInFilesResults()
{
    m_InfoNotebook->SetSelection(0);
    m_FindInFilesResults->DeleteAllItems();
    m_FindInFilesResults->AddRoot(wxT("Root"));
}

void MadEditFrame::AddItemToFindInFilesResults(const wxString &text, size_t index, const wxString &filename, int pageid, const wxFileOffset &begpos, wxFileOffset &endpos,
                                            std::shared_ptr<const MadSearchRevision> revision)
{
    static wxTreeItemId fileid;

    if(index==0)
    {
        if (revision) // Workspace keys arrive in sorted order.
            fileid = m_FindInFilesResults->AppendItem(m_FindInFilesResults->GetRootItem(), revision->key);
        else if(m_FindInFilesResults->GetChildrenCount(m_FindInFilesResults->GetRootItem(), false)==0)
        {
            fileid = m_FindInFilesResults->AppendItem(m_FindInFilesResults->GetRootItem(), filename);
        }
        else
        {
            // sort the results
            wxTreeItemIdValue cookie;
            wxTreeItemId id=m_FindInFilesResults->GetFirstChild(m_FindInFilesResults->GetRootItem(), cookie);
            size_t before=0;
            while(id.IsOk())
            {
                wxString idname=m_FindInFilesResults->GetItemText(id);
#ifdef __WXMSW__
                if(filename.Lower() < idname.Lower())
#else
                if(filename < idname)
#endif
                {
                    break;
                }
                id=m_FindInFilesResults->GetNextChild(m_FindInFilesResults->GetRootItem(), cookie);
                ++before;
            }

            if(!id.IsOk()) // append item
            {
                fileid = m_FindInFilesResults->AppendItem(m_FindInFilesResults->GetRootItem(), filename);
            }
            else // insert item
            {
                fileid = m_FindInFilesResults->InsertItem(m_FindInFilesResults->GetRootItem(), before, filename);
            }
        }
    }

    MadDocumentId draft = 0;
    if (pageid >= 0 && pageid < OpenedFileCount())
        draft = m_Notebook->EditorAt(pageid)->Document().Id();
    auto *data = new CaretPosData(filename, draft, begpos, endpos);
    data->revision = std::move(revision);
    m_FindInFilesResults->AppendItem(fileid, text, -1, -1, data);
}


//---------------------------------------------------------------------------

MadEdit *MadEditFrame::FindDocument(MadDocumentId id)
{
    for (int i = 0; i < OpenedFileCount(); ++i)
    {
        auto *editor = m_Notebook->EditorAt(i);
        if (editor->Document().Id() == id) return editor;
    }
    return nullptr;
}

int MadEditFrame::OpenedFileCount()
{
    return (int)m_Notebook->GetPageCount();
}

bool MadEditFrame::Navigate(const MadViewState &target, MadVisit visit, const wxString &encoding)
{
    const auto origin = g_ActiveMadEdit ? g_ActiveMadEdit->CaptureView() : MadViewState{};
    auto *editor = FindDocument(target.id);
    if (!editor && !target.path.empty())
    {
        int index;
        editor = GetEditByFileName(target.path, index);
        if (!editor && visit != MadVisit::Preview && wxFileExists(target.path) &&
            wxFile::Access(target.path, wxFile::read))
        {
            OpenFile(target.path, true, true, encoding);
            editor = GetEditByFileName(target.path, index);
        }
    }
    if (!editor) return false;
    const bool check = g_CheckModTimeForReload;
    g_CheckModTimeForReload = false;
    SetPageFocus(GetIdByEdit(editor));
    g_CheckModTimeForReload = check;
    editor->Visit(target);
    if (visit == MadVisit::Confirm) m_History->Record(origin, editor->CaptureView());
    if (visit != MadVisit::Preview) m_SideBar->Reveal(editor->GetFileName());
    if (visit != MadVisit::Preview) editor->SetFocus();
    return true;
}

void MadEditFrame::OnUpdateBookmark(wxUpdateUIEvent &event)
{
    auto *editor = g_ActiveMadEdit;
    event.Enable(editor && editor->IsTextFile() && editor->GetEditMode() != emHexMode &&
                 (event.GetId() == menuToggleBookmark || !editor->GutterMarks().empty()));
}

void MadEditFrame::OnBookmark(wxCommandEvent &event)
{
    auto *editor = g_ActiveMadEdit;
    if (!editor || !editor->IsTextFile() || editor->GetEditMode() == emHexMode) return;
    const auto lineAt = [editor](wxFileOffset pos) { return editor->GetLineByPos(pos); };
    const int line = lineAt(editor->GetCaretPosition());
    if (event.GetId() == menuClearBookmarks)
        editor->SetGutterMarks({});
    else if (event.GetId() == menuToggleBookmark)
    {
        auto marks = editor->GutterMarks();
        auto it = std::lower_bound(marks.begin(), marks.end(), line,
            [&](MadAnchor mark, int value) { return lineAt(mark.pos) < value; });
        if (it != marks.end() && lineAt(it->pos) == line)
            marks.erase(it);
        else
            marks.insert(it, MadAnchor{editor->LineStart(line)});
        editor->SetGutterMarks(std::move(marks));
    }
    else
    {
        const int destination = MadBookmarkLine(editor->GutterMarks(), line,
                                                 event.GetId() == menuPreviousBookmark, lineAt);
        if (destination < 0) return;
        MadViewState target;
        target.id = editor->Document().Id();
        target.line = destination + 1;
        Navigate(target);
    }
}

void MadEditFrame::OnUpdateHistory(wxUpdateUIEvent &event)
{
    event.Enable(m_History->CanVisit(event.GetId() == menuNavigateBack));
}

void MadEditFrame::OnHistory(wxCommandEvent &event)
{
    const auto origin = g_ActiveMadEdit ? g_ActiveMadEdit->CaptureView() : MadViewState{};
    if (!m_History->Revisit(event.GetId() == menuNavigateBack, origin,
            [this](const MadViewState &state) { return Navigate(state, MadVisit::Revisit); }))
        SetStatusText(_("The navigation target is no longer available."));
}

void MadEditFrame::OpenFile(const wxString &filename, bool mustExist, bool preserveDraft, const wxString &encoding)
{
    wxString title;
    if(filename.IsEmpty())
    {
        title.Printf(_("NoName%d"), ++m_NewFileCount);
    }
    else
    {
        int selid=m_Notebook->GetSelection();

        // check this file is opened or not
        int count=int(m_Notebook->GetPageCount());
        for(int id=0;id<count;id++)
        {
            MadEdit *me=m_Notebook->EditorAt(id);
#ifdef __WXMSW__
            if(me->GetFileName().Lower()==filename.Lower())
#else
            if(me->GetFileName()==filename)
#endif
            {   // YES, it's opened. Activate it.
                g_CheckModTimeForReload=false;
                m_Notebook->SetSelection(id);

                MadEdit *madedit=m_Notebook->EditorAt(m_Notebook->GetSelection());
                if(madedit!=g_ActiveMadEdit)
                {
                    wxAuiNotebookEvent event(wxEVT_AUINOTEBOOK_PAGE_CHANGED, m_Notebook->GetId());
                    event.SetSelection(m_Notebook->GetSelection());
                    event.SetOldSelection(selid);
                    event.SetEventObject(this);
                    OnNotebookPageChanged(event);
                }

                g_CheckModTimeForReload=true;
                g_ActiveMadEdit->ReloadByModificationTime();
                m_RecentFiles->AddFileToHistory(filename);  // bring the filename to top of list
                g_ActiveMadEdit->SetFocus();
                return;
            }
        }

        if(MadDirExists(filename)!=0)
        {
            wxLogError(wxString(_("This is a Directory:")) + wxT("\n\n") + filename);
            return;
        }

        int utf8test=MadFileNameIsUTF8(filename);
        bool exists= (wxFileExists(filename) || (utf8test!=0));

        if(mustExist && !exists)
        {
            wxLogError(wxString(_("This file does not exist:")) + wxT("\n\n") + filename);
            return;
        }

        wxFileName fn(filename);
        title=fn.GetFullName();

        // test parent dir
        if(MadDirExists(fn.GetPath(wxPATH_GET_VOLUME))==0)
        {
            wxLogError(wxString(_("The Parent Directory of this file does not exist:")) + wxT("\n\n") + filename);
            return;
        }

        // test access mode
        MadConvFileName_WC2MB_UseLibc uselibc(utf8test<0);
        if(exists && wxFile::Access(filename.c_str(), wxFile::read)==false)
        {
            wxLogError(wxString(_("Cannot access this file:")) + wxT("\n\n") + filename);
            return;
        }
    }

    MadEdit *madedit=g_ActiveMadEdit;

    if(!preserveDraft && !filename.IsEmpty() && madedit!=NULL
        && !madedit->IsModified() && madedit->GetFileName().IsEmpty())
    {
        // load file in g_ActiveMadEdit
    }
    else
    {
        // create a new MadEdit
        auto *page = new MadEditorPage(m_Notebook);
        madedit = page->editor;
        madedit->SetWindowStyleFlag(madedit->GetWindowStyleFlag() & ~wxTAB_TRAVERSAL);
        //madedit->SetDropTarget(new DnDFile());
        std::weak_ptr<MadHistory> history = m_History;
        madedit->Document().Observe([history, madedit](const MadDocumentChange &event) {
            if (auto live = history.lock())
            {
                live->OnChange(event, madedit->GetFileName());
                if (g_MainFrame && !event.closed) g_MainFrame->Recovery().Changed(*madedit);
                if (g_MainFrame && !event.closed && g_ActiveMadEdit == madedit &&
                    g_MainFrame->Performance().Enabled(MadFeature::ColourMinimap))
                    g_MainFrame->Display().Edited(event);
                if (g_MainFrame) g_MainFrame->Completion().Cancel();
                if (g_MainFrame && g_ActiveMadEdit == madedit && g_MainFrame->Performance().Enabled(MadFeature::AutoFold))
                {
                    if (event.closed) g_MainFrame->Folding().StopAnalysis();
                    else g_MainFrame->Folding().Refresh();
                }
                if (g_MainFrame && event.closed)
                {
                    g_MainFrame->Settings().Forget(event.id);
                    g_MainFrame->Display().Forget(event.id);
                }
                if (g_MainFrame && !event.closed && g_ActiveMadEdit == madedit && g_MainFrame->Changes() &&
                    g_MainFrame->Performance().Enabled(MadFeature::IncrementalDiff))
                    g_MainFrame->Changes()->Edited();
                if (g_SearchDialog && !event.closed && g_ActiveMadEdit == madedit)
                    g_SearchDialog->RequestUpdate();
            }
        });
        madedit->SetOnSaved([](MadEdit *editor) {
            if (!g_MainFrame) return;
            g_MainFrame->Settings().Update(*g_MainFrame, *editor);
            if (g_MainFrame->Changes()) g_MainFrame->Changes()->Refresh();
            if (!g_MainFrame->Performance().Enabled(MadFeature::BackgroundIndex)) return;
            auto &folder = g_MainFrame->Workspace();
            const auto relative = folder.Relative(editor->GetFileName());
            if (relative.empty()) return;
            if (std::binary_search(folder.Paths().begin(), folder.Paths().end(), relative))
                g_MainFrame->m_SymbolIndex.Refresh(g_MainFrame->m_Tasks, *g_MainFrame, relative);
            else g_MainFrame->RefreshWorkspace();
        });
        madedit->SetOnSelectionChanged(&OnEditSelectionChanged);
        madedit->SetOnStatusChanged(&OnEditStatusChanged);
        madedit->SetOnToggleWindow(&OnEditToggleWindow);
        madedit->SetOnMouseRightUp(&OnEditMouseRightUp);

        madedit->Bind(wxEVT_CHAR_HOOK, [this, madedit](wxKeyEvent &event) {
            if (madedit == g_ActiveMadEdit && m_Completion.Handle(*madedit, event)) return;
            if (madedit != g_ActiveMadEdit || Previewing() || !m_Shortcuts.Handle(*madedit, event))
                event.Skip();
        });
        madedit->Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent &event) {
            m_Completion.Cancel();
            m_Shortcuts.Cancel();
            event.Skip();
        });
        madedit->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent &event) {
            m_Completion.Cancel();
            m_Shortcuts.Cancel();
            event.Skip();
        });
        madedit->Bind(wxEVT_KEY_DOWN, &MadEditFrame::MadEditFrameKeyDown, this);

        g_PrevPageID=m_Notebook->GetSelection();

        m_Notebook->AddPage(page, title, true);
        m_Notebook->SetSelection(m_Notebook->GetPageCount()-1);
    }

    if(!filename.IsEmpty())
    {
        wxString enc, fn;
        wxFileOffset pos;
        int fs;
        pos = g_FileCaretPosManager.GetRestoreData(filename, enc, fn, fs);
        if (!encoding.empty()) enc = encoding;

        if(!fn.IsEmpty() && fs > 0)
        {
            madedit->SetTextFont(fn, fs, false);
        }

        if(!madedit->LoadFromFile(filename, enc) && mustExist)
        {
            wxLogError(wxString(_("Cannot load this file:")) + wxT("\n\n") + filename);
        }
        else
        {
            // The notebook activates a new page before its path is assigned.
            m_SideBar->Reveal(madedit->GetFileName());
            // add filename, fontname, and encoding to recentlist
            m_RecentFiles->AddFileToHistory(filename);

            bool rcp;
            m_Config->Read(wxT("/MadEdit/RestoreCaretPos"), &rcp, true);
            if(rcp)
            {
                if (preserveDraft)
                {
                    MadViewState state;
                    state.caret.pos = pos;
                    madedit->Visit(state);
                }
                else madedit->SetCaretPosition(pos);
            }
        }
    }
    wxString str;
    int size;
    madedit->GetFont(str, size);
    m_RecentFonts->AddFileToHistory(str);

    str= wxString(wxT('['))+ madedit->GetEncodingName() + wxT("] ")+ wxGetTranslation(madedit->GetEncodingDescription().c_str());
    m_RecentEncodings->AddFileToHistory(str);

    madedit->SetFocus();

    if(g_ActiveMadEdit != madedit)
    {
        g_ActiveMadEdit=madedit;
        OnEditSelectionChanged(g_ActiveMadEdit);
        OnEditStatusChanged(g_ActiveMadEdit);
    }

    title=g_ActiveMadEdit->GetFileName();
    if(title.IsEmpty())
    {
        title=m_Notebook->GetPageText( GetIdByEdit(g_ActiveMadEdit) );
    }

    if(g_ActiveMadEdit->IsModified() && title[title.Len()-1]!=wxT('*'))
        title += wxT('*');

    SetTitle(wxString(wxT("MadEdit Nova - ["))+ title +wxString(wxT("] ")));
}

void MadEditFrame::CloseFile(int pageId)
{
    if(QueryCloseFile(pageId))
    {
        m_PageClosing=true;
        g_CheckModTimeForReload=false;
        m_Notebook->DeletePage(pageId);
        UpdateAfterPageClose();
        g_CheckModTimeForReload=true;
        m_PageClosing=false;
    }
}

bool MadEditFrame::QueryCloseFile(int idx)
{
    MadEdit *madedit=m_Notebook->EditorAt(idx);
    if(madedit==NULL)
        return false;

    wxString name=m_Notebook->GetPageText(idx);
    if(name[name.Len()-1]==wxT('*'))
            name.Truncate(name.Len()-1);

    if(madedit->Save(true, name, false)==wxID_CANCEL)
        return false;

    if (!ForgetDraft(madedit)) return false;
    g_FileCaretPosManager.Add(madedit);

    return true;
}

bool MadEditFrame::QueryCloseAllFiles(bool exiting)
{
    if (exiting)
    {
        auto result = SaveSession();
        if (result == MadSessionResult::Ok)
        {
            for (size_t i = 0; i < m_Notebook->GetPageCount(); ++i)
                g_FileCaretPosManager.Add(m_Notebook->EditorAt(i));
            return m_Recovery.Clear();
        }
        if (result != MadSessionResult::Disabled)
            wxMessageBox(SessionProblem(result) + "\n" + _("Hot Exit failed. Please review your unsaved changes."),
                         _("Hot Exit"), wxOK | wxICON_WARNING, this);
    }
    if(m_Notebook->GetPageCount()==0) return true;

    int selid=m_Notebook->GetSelection();
    if(selid==-1) return true;

    MadEdit *madedit=m_Notebook->EditorAt(selid);
    wxString name;
    if(madedit->IsModified())
    {
        name=m_Notebook->GetPageText(selid);
        if(name[name.Len()-1]==wxT('*'))
            name.Truncate(name.Len()-1);

        if(madedit->Save(true, name, false)==wxID_CANCEL)
            return false;
    }
    g_FileCaretPosManager.Add(madedit);

    int count=int(m_Notebook->GetPageCount());
    int id=0, sid=selid;
    do
    {
        if(id!=selid)
        {
            madedit=m_Notebook->EditorAt(id);
            if(madedit->IsModified())
            {
                m_Notebook->SetSelection(id);

                MadEdit *cme=m_Notebook->EditorAt(m_Notebook->GetSelection());
                if(cme!=g_ActiveMadEdit)
                {
                    wxAuiNotebookEvent event(wxEVT_AUINOTEBOOK_PAGE_CHANGED, m_Notebook->GetId());
                    event.SetSelection(id);
                    event.SetOldSelection(sid);
                    event.SetEventObject(this);
                    OnNotebookPageChanged(event);
                }

                name=m_Notebook->GetPageText(id);
                if(name[name.Len()-1]==wxT('*'))
                    name.Truncate(name.Len()-1);

                if(madedit->Save(true, name, false)==wxID_CANCEL)
                    return false;

                sid=id;
            }
            g_FileCaretPosManager.Add(madedit);
        }
    }
    while(++id<count);

    // The user accepted every prompt. Never discard the old batch on Cancel.
    if (m_Session && !m_SessionBlocked)
    {
        auto status = m_Session->Save({});
        if (status != MadSessionResult::Ok &&
            wxMessageBox(SessionProblem(status) + "\n" + _("Previous drafts may reopen. Close anyway?"),
                         _("Hot Exit"), wxYES_NO | wxNO_DEFAULT | wxICON_WARNING, this) != wxYES)
            return false;
        m_Restored.clear();
    }
    return m_Recovery.Clear();
}

//---------------------------------------------------------------------------

void MadEditFrame::OnUpdateUI_MenuFile_CheckCount(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
}

void MadEditFrame::OnUpdateUI_MenuFileReload(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL &&
                 !g_ActiveMadEdit->GetFileName().IsEmpty());
}

void MadEditFrame::OnUpdateUI_MenuFileRecentFiles(wxUpdateUIEvent& event)
{
    event.Enable(m_RecentFiles->GetCount()!=0);
}

void MadEditFrame::OnUpdateUI_MenuEditUndo(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit && g_ActiveMadEdit->CanUndo());
}
void MadEditFrame::OnUpdateUI_MenuEditRedo(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit && g_ActiveMadEdit->CanRedo());
}

static bool CanEditSingleSelection()
{
    return g_ActiveMadEdit && !g_ActiveMadEdit->MultipleSelections() && !g_ActiveMadEdit->IsReadOnly();
}

void MadEditFrame::OnUpdateUI_MenuEdit_CheckSelection(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit && g_ActiveMadEdit->IsSelected() &&
                 (event.GetId() == menuCopy || CanEditSingleSelection()));
}

void MadEditFrame::OnUpdateUI_MenuEdit_CheckSelSize(wxUpdateUIEvent& event)
{
    const bool textOnly = event.GetId() == menuTabToSpace || event.GetId() == menuSpaceToTab;
    event.Enable(CanEditSingleSelection() && g_ActiveMadEdit->GetSelectionSize() > 0 &&
                 (!textOnly || g_ActiveMadEdit->GetEditMode() != emHexMode));
}

void MadEditFrame::OnUpdateUI_MenuEditPaste(wxUpdateUIEvent& event)
{
#ifdef __WXMSW__
    event.Enable(g_ActiveMadEdit && !g_ActiveMadEdit->IsReadOnly() && g_ActiveMadEdit->CanPaste());
#else
    event.Enable(g_ActiveMadEdit && !g_ActiveMadEdit->IsReadOnly()); // avoid polling the clipboard on Linux
#endif
}
void MadEditFrame::OnUpdateUI_Menu_CheckSize(wxUpdateUIEvent& event)
{
    bool enabled = g_ActiveMadEdit && g_ActiveMadEdit->GetFileSize();
    if(enabled && event.GetId() != menuSelectAll)
    {
        const bool hex = g_ActiveMadEdit->GetEditMode() == emHexMode;
        enabled = !g_ActiveMadEdit->IsReadOnly();
        if(event.GetId() == menuDelete)
            enabled = enabled && (!hex || g_ActiveMadEdit->IsSelected());
        else
            enabled = CanEditSingleSelection() && !hex &&
                      (event.GetId() != menuNewLineToWordWrap || g_ActiveMadEdit->IsSelected());
    }
    event.Enable(enabled);
}

void MadEditFrame::OnUpdateUI_MenuEditDeleteLine(wxUpdateUIEvent& event)
{
    event.Enable(CanEditSingleSelection() && g_ActiveMadEdit->GetEditMode()!=emHexMode);
}

void MadEditFrame::OnUpdateUI_MenuEditInsertTabChar(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit && !g_ActiveMadEdit->IsReadOnly() && g_ActiveMadEdit->GetEditMode()!=emHexMode);
}
void MadEditFrame::OnUpdateUI_MenuEditInsertDateTime(wxUpdateUIEvent& event)
{
    event.Enable(CanEditSingleSelection() && g_ActiveMadEdit->GetEditMode()!=emHexMode);
}

void MadEditFrame::OnUpdateUI_Menu_CheckTextFile(wxUpdateUIEvent& event)
{
    event.Enable(CanEditSingleSelection() && g_ActiveMadEdit->GetEditMode()!=emHexMode);
}

void MadEditFrame::OnUpdateUI_MenuEditCopyAsHexString(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit && //g_ActiveMadEdit->GetEditMode()==emHexMode &&
        g_ActiveMadEdit->IsSelected());
}

void MadEditFrame::OnUpdateUI_MenuIndent(wxUpdateUIEvent& event)
{
    event.Enable(CanEditSingleSelection() &&
        g_ActiveMadEdit->GetEditMode()!=emHexMode );
}

void MadEditFrame::OnUpdateUI_MenuComment(wxUpdateUIEvent& event)
{
    event.Enable(CanEditSingleSelection() &&
        g_ActiveMadEdit->HasLineComment() && g_ActiveMadEdit->GetEditMode()!=emHexMode );
}

void MadEditFrame::OnUpdateUI_MenuSearchGoTo(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
}

void MadEditFrame::OnUpdateUI_MenuSearchGoToBrace(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL && g_ActiveMadEdit->HasBracePair() &&
        g_ActiveMadEdit->GetEditMode()!=emHexMode);
}

void MadEditFrame::OnUpdateUI_MenuViewEncoding(wxUpdateUIEvent& event)
{
    if(g_ActiveMadEdit)
    {
        event.Enable(true);
        wxString str=wxString(wxT('[')) + g_ActiveMadEdit->GetEncodingName() + wxT("] ") + wxGetTranslation(g_ActiveMadEdit->GetEncodingDescription().c_str());
        event.SetText(wxString(_("Encoding: ")) + str);

        //m_RecentEncodings->AddFileToHistory(str);
    }
    else
    {
        event.Enable(false);
        event.SetText(wxString(_("Encoding: ")) + _("None") );
    }
}

void MadEditFrame::OnUpdateUI_MenuViewSyntax(wxUpdateUIEvent& event)
{
    if(g_ActiveMadEdit)
    {
        event.Enable(true);
        event.SetText(wxString(_("Syntax Type: ")) + g_ActiveMadEdit->GetSyntaxTitle());
    }
    else
    {
        event.Enable(false);
        event.SetText(wxString(_("Syntax Type: ")) + _("None") );
    }
}

void MadEditFrame::OnUpdateUI_MenuViewFontName(wxUpdateUIEvent& event)
{
    if(g_ActiveMadEdit)
    {
        event.Enable(true);
        wxString name;
        int size;
        g_ActiveMadEdit->GetFont(name, size);
        event.SetText(wxString(_("Font Name: ")) + name);
    }
    else
    {
        event.Enable(false);
        event.SetText(wxString(_("Font Name: ")) + _("None") );
    }
}
void MadEditFrame::OnUpdateUI_MenuViewFontSize(wxUpdateUIEvent& event)
{
    if(g_ActiveMadEdit)
    {
        event.Enable(true);
        wxString name;
        int size;
        g_ActiveMadEdit->GetFont(name, size);
        event.SetText(wxString(_("Font Size: ")) << size);
    }
    else
    {
        event.Enable(false);
        event.SetText(wxString(_("Font Size: ")) + _("None") );
    }
}
void MadEditFrame::OnUpdateUI_MenuViewSetFont(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
}

void MadEditFrame::OnUpdateUI_MenuViewFixedWidthMode(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetFixedWidthMode());
}

static bool UseDocumentTabWidth(MadEditFrame &frame, const MadSettings::Layers &layers)
{
    return frame.m_Config->ReadBool("/MadEdit/LocalViewChanges", false) ||
           layers.Resolve()[MadSettings::TabColumns].Source() > MadSettingScope::User;
}

void MadEditFrame::OnUpdateUI_MenuViewTabColumn(wxUpdateUIEvent& event)
{
    if(g_ActiveMadEdit!=NULL)
    {
        event.Enable(true);
        const bool local = UseDocumentTabWidth(*this, m_Settings.Get(*this, *g_ActiveMadEdit));
        event.SetText(wxString(_("Tab Column: ")) << g_ActiveMadEdit->GetTabColumns() << "  ("
                      << (local ? _("Document") : _("User")) << ")");
    }
    else
    {
        event.Enable(false);
        event.SetText(wxString(_("Tab Column: ")) + _("None") );
    }
}

void MadEditFrame::OnUpdateUI_MenuViewLineSpacing(wxUpdateUIEvent& event)
{
    if(g_ActiveMadEdit!=NULL)
    {
        event.Enable(true);
        event.SetText(wxString(_("Line Spacing: ")) << g_ActiveMadEdit->GetLineSpacing() << wxT('%'));
    }
    else
    {
        event.Enable(false);
        event.SetText(wxString(_("Line Spacing: ")) + _("None") );
    }
}

void MadEditFrame::OnUpdateUI_MenuViewNoWrap(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetWordWrapMode()==wwmNoWrap);
}
void MadEditFrame::OnUpdateUI_MenuViewWrapByWindow(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetWordWrapMode()==wwmWrapByWindow);
}
void MadEditFrame::OnUpdateUI_MenuViewWrapByColumn(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetWordWrapMode()==wwmWrapByColumn);
}

void MadEditFrame::OnUpdateUI_MenuViewDisplayLineNumber(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetDisplayLineNumber());
}
void MadEditFrame::OnUpdateUI_MenuViewShowEndOfLine(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetShowEndOfLine());
}
void MadEditFrame::OnUpdateUI_MenuViewShowTabChar(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetShowTabChar());
}
void MadEditFrame::OnUpdateUI_MenuViewShowSpaceChar(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetShowSpaceChar());
}
void MadEditFrame::OnUpdateUI_MenuViewMarkActiveLine(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetMarkActiveLine());
}
void MadEditFrame::OnUpdateUI_MenuViewMarkBracePair(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetMarkBracePair());
}

void MadEditFrame::OnUpdateUI_MenuViewTextMode(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()==emTextMode);
}
void MadEditFrame::OnUpdateUI_MenuViewColumnMode(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()==emColumnMode);
}
void MadEditFrame::OnUpdateUI_MenuViewHexMode(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit!=NULL);
    event.Check(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()==emHexMode);
}

void MadEditFrame::OnUpdateUI_MenuToolsByteOrderMark(wxUpdateUIEvent& event)
{
    MadEncodingType type;
    if(g_ActiveMadEdit && g_ActiveMadEdit->IsTextFile()
        && (type=g_ActiveMadEdit->GetEncodingType())!=etSingleByte
        && type!=etDoubleByte)      // unicode format
    {
        event.Enable(true);
        if(g_ActiveMadEdit->HasBOM())
        {
            event.SetText(_("Has Unicode BOM (Byte-Order Mark)"));
        }
        else
        {
            event.SetText(_("Has No Unicode BOM (Byte-Order Mark)"));
        }
    }
    else
    {
        event.Enable(false);
        event.SetText(_("Has No Unicode BOM (Byte-Order Mark)"));
    }
}
void MadEditFrame::OnUpdateUI_MenuToolsNewLineChar(wxUpdateUIEvent& event)
{
    wxString text(_("NewLine Char (File Format): "));
    if(g_ActiveMadEdit && g_ActiveMadEdit->IsTextFile())
    {
        event.Enable(true);

        switch(g_ActiveMadEdit->GetNewLineType())
        {
        case nltDOS:  text += wxT("CRLF/0D0A (DOS)"); break;
        case nltUNIX: text += wxT("LF/0A (UNIX)"); break;
        case nltMAC:  text += wxT("CR/0D (MAC)"); break;
        default: break;
        }
        event.SetText(text);
    }
    else
    {
        event.Enable(false);
        event.SetText(text + _("None"));
    }
}
void MadEditFrame::OnUpdateUI_MenuToolsInsertNewLineChar(wxUpdateUIEvent& event)
{
    wxString text(_("Press Enter to Insert NewLine Char: "));
    if(g_ActiveMadEdit && g_ActiveMadEdit->IsTextFile())
    {
        event.Enable(true);

        switch(g_ActiveMadEdit->GetInsertNewLineType())
        {
        case nltDOS:  text += wxT("CRLF/0D0A (DOS)"); break;
        case nltUNIX: text += wxT("LF/0A (UNIX)"); break;
        case nltMAC:  text += wxT("CR/0D (MAC)"); break;
        default: break;
        }
        event.SetText(text);
    }
    else
    {
        event.Enable(false);
        event.SetText(text + _("None"));
    }
}

void MadEditFrame::OnUpdateUI_MenuToolsConvertNL(wxUpdateUIEvent& event)
{
    event.Enable(g_ActiveMadEdit && g_ActiveMadEdit->IsTextFile() && !g_ActiveMadEdit->IsReadOnly());
}

void MadEditFrame::OnUpdateUI_MenuToolsConvertEncoding(wxUpdateUIEvent& event)
{
    bool enabled = g_ActiveMadEdit && !g_ActiveMadEdit->IsReadOnly() && g_ActiveMadEdit->IsTextFile();
    if(enabled && event.GetId() == menuToggleBOM)
    {
        const auto type = g_ActiveMadEdit->GetEncodingType();
        enabled = type != etSingleByte && type != etDoubleByte;
    }
    event.Enable(enabled);
}

void MadEditFrame::OnUpdateUI_MenuWindow_CheckCount(wxUpdateUIEvent& event)
{
    event.Enable(m_Notebook->GetPageCount()>=2);
}

//---------------------------------------------------------------------------

void MadEditFrame::OnFileNew(wxCommandEvent& event)
{
    OpenFile(wxEmptyString, false);
}

void MadEditFrame::OnFileOpen(wxCommandEvent& event)
{
    wxString dir;
    if(m_RecentFiles->GetCount())
    {
        wxFileName filename(m_RecentFiles->GetHistoryFile(0));
        dir=filename.GetPath(wxPATH_GET_VOLUME|wxPATH_GET_SEPARATOR);
    }

    wxFileDialog dlg(this, _("Open File"), dir, wxEmptyString, wxFileSelectorDefaultWildcardStr,
#if wxCHECK_VERSION(2,8,0)
    wxFD_OPEN|wxFD_MULTIPLE );
#else
    wxOPEN|wxMULTIPLE );
#endif

    if (dlg.ShowModal()==wxID_OK)
    {
        wxArrayString filenames;

        g_MB2WC_check_dir_filename=true;
        dlg.GetPaths(filenames);
        g_MB2WC_check_dir_filename=false;

        size_t count=filenames.GetCount();
        for(size_t i=0;i<count;i++)
        {
            OpenFile(filenames[i], false);
        }
    }
}

void MadEditFrame::OnFileSave(wxCommandEvent& event)
{
    if(g_ActiveMadEdit!=NULL)
    {
        wxString name=m_Notebook->GetPageText(m_Notebook->GetSelection());
        if(name[name.Len()-1]==wxT('*'))
            name.Truncate(name.Len()-1);

        if(g_ActiveMadEdit->Save(false, name, false)==wxID_YES)
        {
            m_RecentFiles->AddFileToHistory(g_ActiveMadEdit->GetFileName());
        }
    }
}

void MadEditFrame::OnFileSaveAs(wxCommandEvent& event)
{
    if(g_ActiveMadEdit!=NULL)
    {
        wxString name=m_Notebook->GetPageText(m_Notebook->GetSelection());
        if(name[name.Len()-1]==wxT('*'))
            name.Truncate(name.Len()-1);

        if(g_ActiveMadEdit->Save(false, name, true)==wxID_YES)
        {
            m_RecentFiles->AddFileToHistory(g_ActiveMadEdit->GetFileName());
        }
    }
}

void MadEditFrame::OnFileSaveAll(wxCommandEvent& event)
{
    int selid=m_Notebook->GetSelection();
    if(selid==-1) return; // no file was opened

    MadEdit *madedit=m_Notebook->EditorAt(selid);
    wxString name;
    if(madedit->IsModified())
    {
        name=m_Notebook->GetPageText(selid);
        if(name[name.Len()-1]==wxT('*'))
            name.Truncate(name.Len()-1);

        if(madedit->Save(false, name, false)==wxID_CANCEL)
            return;
    }

    int count=int(m_Notebook->GetPageCount());
    int id=0, sid=selid;
    do
    {
        if(id!=selid)
        {
            madedit=m_Notebook->EditorAt(id);
            if(madedit->IsModified())
            {
                if(madedit->GetFileName().IsEmpty())
                {
                    m_Notebook->SetSelection(id);

                    MadEdit *cme=m_Notebook->EditorAt(m_Notebook->GetSelection());
                    if(cme!=g_ActiveMadEdit)
                    {
                        wxAuiNotebookEvent event(wxEVT_AUINOTEBOOK_PAGE_CHANGED, m_Notebook->GetId());
                        event.SetSelection(id);
                        event.SetOldSelection(sid);
                        event.SetEventObject(this);
                        OnNotebookPageChanged(event);
                    }

                }
                name=m_Notebook->GetPageText(id);
                if(name[name.Len()-1]==wxT('*'))
                    name.Truncate(name.Len()-1);

                if(madedit->Save(false, name, false)==wxID_CANCEL)
                    return;

                sid=id;
            }
        }
    }
    while(++id<count);
}

void MadEditFrame::OnFileReload(wxCommandEvent& event)
{
    if(g_ActiveMadEdit)
    {
        g_ActiveMadEdit->Reload();
    }
}

void MadEditFrame::OnFileClose(wxCommandEvent& event)
{
    int idx=m_Notebook->GetSelection();
    CloseFile(idx);
}

void MadEditFrame::OnFileCloseAll(wxCommandEvent& event)
{
    if(QueryCloseAllFiles())
    {
        m_PageClosing=true;
        //m_Notebook->DeleteAllPages();
        while(m_Notebook->GetPageCount()!=0)
        {
            m_Notebook->DeletePage(0);
        }
        m_PageClosing=false;

        g_ActiveMadEdit=NULL;
        SetTitle(wxString(wxT("MadEdit Nova ")));
        OnEditSelectionChanged(NULL);
        OnEditStatusChanged(NULL);
    }
}

void MadEditFrame::OnFilePageSetup(wxCommandEvent& event)
{
    //(*g_PageSetupData) = *g_PrintData;

    wxPageSetupDialog pageSetupDialog(this, g_PageSetupData);
    if(pageSetupDialog.ShowModal()==wxID_OK)
    //pageSetupDialog.ShowModal();
    {
        //(*g_PrintData) = pageSetupDialog.GetPageSetupData().GetPrintData();
        (*g_PageSetupData) = pageSetupDialog.GetPageSetupData();
        //g_PageSetupData->SetPrintData( pageSetupDialog.GetPageSetupData().GetPrintData() );

        wxString oldpath=m_Config->GetPath();
        m_Config->SetPath(wxT("/MadEdit"));

        m_Config->Write(wxT("PageOrientation"), static_cast<int>(g_PageSetupData->GetPrintData().GetOrientation()));

        //((wxFrame*)wxTheApp->GetTopWindow())->SetTitle(wxString::Format(wxT("%d"), g_PageSetupData->GetPaperId()));
        wxSize size=g_PageSetupData->GetPaperSize();
        m_Config->Write(wxT("PagePaperSizeW"), size.x);
        m_Config->Write(wxT("PagePaperSizeH"), size.y);

        wxPoint p=g_PageSetupData->GetMarginTopLeft();
        m_Config->Write(wxT("PageLeftMargin"), p.x);
        m_Config->Write(wxT("PageTopMargin"), p.y);
        p=g_PageSetupData->GetMarginBottomRight();
        m_Config->Write(wxT("PageRightMargin"), p.x);
        m_Config->Write(wxT("PageBottomMargin"), p.y);

        m_Config->SetPath(oldpath);
    }
}

void MadEditFrame::OnFilePrintPreview(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    // Pass two printout objects: for preview, and possible printing.
    wxPrintDialogData printDialogData(g_PageSetupData->GetPrintData());//*g_PrintData);

    wxPrintPreview *preview = new wxPrintPreview(new MadPrintout, new MadPrintout, &printDialogData);

//#ifdef __WXMSW__
    //preview->SetZoom(30);
//#endif

    if (!preview->Ok())
    {
        delete preview;
        wxMessageBox(_("There was a problem previewing.\nPerhaps your current printer is not set correctly?"), _("Previewing"), wxOK);
    }
    else
    {
        wxPreviewFrame *frame = new wxPreviewFrame(preview, this, _T("MadEdit Nova Print Preview"),
            wxPoint(0, 0),
#ifdef __WXMSW__
            wxSize(600, 720)
#else
            wxSize(600, 620)
#endif
        );

        frame->Centre(wxBOTH);
        frame->Initialize();
        frame->Show();
    }
}


void PrintOut(wxWindow *parentWin)
{
    wxPrintDialogData printDialogData(g_PageSetupData->GetPrintData());//*g_PrintData);
    wxPrinter printer(&printDialogData);
    MadPrintout printout;

    if (!printer.Print(parentWin, &printout, true /*prompt*/))
    {
        if (wxPrinter::GetLastError() == wxPRINTER_ERROR)
            wxMessageBox(_("There was a problem printing.\nPerhaps your current printer is not set correctly?"), _("Printing"), wxOK);
    }
    else
    {
        //(*g_PrintData) = printer.GetPrintDialogData().GetPrintData();
        g_PageSetupData->SetPrintData(printer.GetPrintDialogData().GetPrintData());
    }
}

#if defined(__WXMSW__)
/* temp modal-dialog for printing */
class TempPrintDialog : public wxDialog
{
private:
    DECLARE_EVENT_TABLE()
public:
    TempPrintDialog(wxWindow *parent, wxWindowID id = 1, const wxString &title = wxT("TopPrintDialog"),
        const wxPoint& pos = wxPoint(10,10),//wxDefaultPosition,
        const wxSize& size = wxSize(1, 1),//wxDefaultSize,
        long style = wxDIALOG_NO_PARENT)
        : wxDialog(parent, id, title, pos, size, style), m_Printed(false) { }
    virtual ~TempPrintDialog() { }

    void OnPaint(wxPaintEvent &evt);

    bool m_Printed;
};

BEGIN_EVENT_TABLE(TempPrintDialog,wxDialog)
    EVT_PAINT(TempPrintDialog::OnPaint)
END_EVENT_TABLE()

void TempPrintDialog::OnPaint(wxPaintEvent &evt)
{
    if(!m_Printed)
    {
        m_Printed=true;

        PrintOut(this);

        Close(); //EndModal(wxID_OK);
    }
    evt.Skip();
}
#endif

void MadEditFrame::OnFilePrint(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

#if defined(__WXMSW__)
    // using a temp modal-dialog to avoid the user change the contents of Edit
    TempPrintDialog *dlg=new TempPrintDialog(this);
    dlg->ShowModal();
    delete dlg;
#else
    PrintOut(this);
#endif
}


void MadEditFrame::OnFileRecentFile(wxCommandEvent& event)
{
    int idx=event.GetId()-wxID_FILE1;
    wxString file=m_RecentFiles->GetHistoryFile(idx);
    if(!file.IsEmpty())
    {
        OpenFile(file, true);
    }
}

void MadEditFrame::OnFileExit(wxCommandEvent& event)
{
    Close(false);
}

void MadEditFrame::OnEditUndo(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->Undo();
}

void MadEditFrame::OnEditRedo(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->Redo();
}

void MadEditFrame::OnEditCut(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->CutToClipboard();
}

void MadEditFrame::OnEditCopy(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->CopyToClipboard();
}

void MadEditFrame::OnEditPaste(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->PasteFromClipboard();
}

void MadEditFrame::OnEditDelete(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->Delete();
}

void MadEditFrame::OnEditCutLine(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->CutLine();
}

void MadEditFrame::OnEditDeleteLine(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->DeleteLine();
}

void MadEditFrame::OnEditSelectAll(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ProcessCommand(ecSelectAll);
}

void MadEditFrame::OnEditInsertTabChar(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;
    g_ActiveMadEdit->InsertTabChar();
}

void MadEditFrame::OnEditInsertDateTime(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;
    g_ActiveMadEdit->InsertDateTime();
}

void MadEditFrame::OnEditSortAscending(wxCommandEvent& event)
{
    if(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()!=emHexMode)
    {
        int begin, end;
        g_ActiveMadEdit->GetSelectionLineId(begin, end);
        g_ActiveMadEdit->SortLines(sfAscending, begin, end);
    }
}

void MadEditFrame::OnEditSortDescending(wxCommandEvent& event)
{
    if(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()!=emHexMode)
    {
        int begin, end;
        g_ActiveMadEdit->GetSelectionLineId(begin, end);
        g_ActiveMadEdit->SortLines(sfDescending, begin, end);
    }
}

void MadEditFrame::OnEditSortAscendingCase(wxCommandEvent& event)
{
    if(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()!=emHexMode)
    {
        int begin, end;
        g_ActiveMadEdit->GetSelectionLineId(begin, end);
        g_ActiveMadEdit->SortLines(sfAscending|sfCaseSensitive, begin, end);
    }
}

void MadEditFrame::OnEditSortDescendingCase(wxCommandEvent& event)
{
    if(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()!=emHexMode)
    {
        int begin, end;
        g_ActiveMadEdit->GetSelectionLineId(begin, end);
        g_ActiveMadEdit->SortLines(sfDescending|sfCaseSensitive, begin, end);
    }
}

void MadEditFrame::OnEditSortByOptions(wxCommandEvent& event)
{
    if(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()!=emHexMode)
    {
        wxString oldpath=m_Config->GetPath();
        m_Config->SetPath(wxT("/MadEdit"));

        int order;
        bool cs, num, rem;
        m_Config->Read(wxT("SortOrder"), &order, sfAscending);
        m_Config->Read(wxT("SortCaseSensitive"), &cs, false);
        m_Config->Read(wxT("SortNumeric"), &num, false);
        m_Config->Read(wxT("SortRemoveDup"), &rem, false);
        m_Config->SetPath(oldpath);

        MadSortFlags flags = order |
            (cs ? sfCaseSensitive : 0) |
            (num ? sfNumericSort : 0) |
            (rem ? sfRemoveDuplicate : 0) ;

        int begin, end;
        g_ActiveMadEdit->GetSelectionLineId(begin, end);

        g_ActiveMadEdit->SortLines(flags, begin, end);
    }
}

void MadEditFrame::OnEditSortOptions(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL || g_ActiveMadEdit->GetEditMode()==emHexMode)
        return;

    MadSortDialog dialog(this, -1);

    wxString oldpath=m_Config->GetPath();
    m_Config->SetPath(wxT("/MadEdit"));

    int order;
    bool cs, num, rem;
    m_Config->Read(wxT("SortOrder"), &order, sfAscending);
    dialog.WxRadioBoxOrder->SetSelection(order);

    m_Config->Read(wxT("SortCaseSensitive"), &cs, false);
    dialog.WxCheckBoxCase->SetValue(cs);

    m_Config->Read(wxT("SortNumeric"), &num, false);
    dialog.WxCheckBoxNumeric->SetValue(num);

    m_Config->Read(wxT("SortRemoveDup"), &rem, false);
    dialog.WxCheckBoxRemoveDup->SetValue(rem);

    if(dialog.ShowModal()==wxID_OK)
    {
        order = dialog.WxRadioBoxOrder->GetSelection();
        cs = dialog.WxCheckBoxCase->GetValue();
        num = dialog.WxCheckBoxNumeric->GetValue();
        rem = dialog.WxCheckBoxRemoveDup->GetValue();

        m_Config->Write(wxT("SortOrder"), order);
        m_Config->Write(wxT("SortCaseSensitive"), cs);
        m_Config->Write(wxT("SortNumeric"), num);
        m_Config->Write(wxT("SortRemoveDup"), rem);

        int flags = order |
            (cs ? sfCaseSensitive : 0) |
            (num ? sfNumericSort : 0) |
            (rem ? sfRemoveDuplicate : 0) ;

        int begin, end;
        g_ActiveMadEdit->GetSelectionLineId(begin, end);

        g_ActiveMadEdit->SortLines(flags, begin, end);
    }

    m_Config->SetPath(oldpath);
}

void MadEditFrame::OnEditCopyAsHexString(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->CopyAsHexString(false);
}
void MadEditFrame::OnEditCopyAsHexStringWithSpace(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->CopyAsHexString(true);
}

void MadEditFrame::OnEditIncIndent(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ProcessCommand(ecIncreaseIndent);
}
void MadEditFrame::OnEditDecIndent(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ProcessCommand(ecDecreaseIndent);
}

void MadEditFrame::OnEditComment(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ProcessCommand(ecComment);
}
void MadEditFrame::OnEditUncomment(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ProcessCommand(ecUncomment);
}

void MadEditFrame::OnEditWordWrapToNewLine(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ConvertWordWrapToNewLine();
}
void MadEditFrame::OnEditNewLineToWordWrap(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ConvertNewLineToWordWrap();
}

void MadEditFrame::OnEditToUpperCase(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ProcessCommand(ecToUpperCase);
}

void MadEditFrame::OnEditToLowerCase(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ProcessCommand(ecToLowerCase);
}

void MadEditFrame::OnEditInvertCase(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ProcessCommand(ecInvertCase);
}

void MadEditFrame::OnEditToHalfWidth(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ToHalfWidth();
}

void MadEditFrame::OnEditToHalfWidthByOptions(wxCommandEvent& event)
{
    if(g_ActiveMadEdit == NULL) return;

    static wxArrayInt selections;
    static bool inited = false;
    if(!inited)
    {
        selections.Add(0);
        selections.Add(1);
        selections.Add(2);
        selections.Add(3);
        inited = true;
    }

    wxString choices[4] = { _("ASCII characters"), _("Japanese characters"),
                            _("Korean characters"), _("other characters") };
    int sels = wxGetSelectedChoices(selections,
        _("Choose the characters you want to convert:"), _("To Halfwidth by Options..."),
        4, choices, this );

    if(sels > 0)
    {
        bool ascii=false, japanese=false, korean=false, other=false;
        for(int i=0; i<sels; i++)
        {
            switch(selections[i])
            {
            case 0: ascii = true; break;
            case 1: japanese = true; break;
            case 2: korean = true; break;
            case 3: other = true; break;
            }
        }
        g_ActiveMadEdit->ToHalfWidth(ascii, japanese, korean, other);
    }
}

void MadEditFrame::OnEditToFullWidth(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ToFullWidth();
}

void MadEditFrame::OnEditToFullWidthByOptions(wxCommandEvent& event)
{
    if(g_ActiveMadEdit == NULL) return;

    static wxArrayInt selections;
    static bool inited = false;
    if(!inited)
    {
        selections.Add(0);
        selections.Add(1);
        selections.Add(2);
        selections.Add(3);
        inited = true;
    }

    wxString choices[4] = { _("ASCII characters"), _("Japanese characters"),
                            _("Korean characters"), _("other characters") };
    int sels = wxGetSelectedChoices(selections,
        _("Choose the characters you want to convert:"), _("To Fullwidth by Options..."),
        4, choices, this );

    if(sels > 0)
    {
        bool ascii=false, japanese=false, korean=false, other=false;
        for(int i=0; i<sels; i++)
        {
            switch(selections[i])
            {
            case 0: ascii = true; break;
            case 1: japanese = true; break;
            case 2: korean = true; break;
            case 3: other = true; break;
            }
        }
        g_ActiveMadEdit->ToFullWidth(ascii, japanese, korean, other);
    }
}

void MadEditFrame::OnEditTabToSpace(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ConvertTabToSpace();
}
void MadEditFrame::OnEditSpaceToTab(wxCommandEvent& event)
{
    if(g_ActiveMadEdit) g_ActiveMadEdit->ConvertSpaceToTab();
}

void MadEditFrame::OnEditTrimTrailingSpaces(wxCommandEvent& event)
{
    if(g_ActiveMadEdit && g_ActiveMadEdit->GetEditMode()!=emHexMode)
        g_ActiveMadEdit->TrimTrailingSpaces();
}

void MadEditFrame::OnSearchFind(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    if(g_SearchDialog==NULL)
    {
        g_SearchDialog=new MadSearchDialog(this, -1);
    }
    if(g_ReplaceDialog==NULL)
    {
        g_ReplaceDialog=new MadReplaceDialog(this, -1);
    }

    g_ReplaceDialog->Show(false);

    g_SearchDialog->Show();
    g_SearchDialog->SetFocus();
    g_SearchDialog->Raise();

    wxString fname;
    int fsize;

    g_SearchDialog->UpdateCheckBoxByCBHex(g_SearchDialog->WxCheckBoxFindHex->GetValue());

    g_ActiveMadEdit->GetFont(fname, fsize);
    g_SearchDialog->m_FindText->SetFont(fname, 14);

    if(g_ActiveMadEdit->IsSelected())
    {
        if(g_ActiveMadEdit->GetSelectionSize()<=10240)
        {
            if(g_SearchDialog->WxCheckBoxFindHex->GetValue())
            {
                wxString ws;
                g_ActiveMadEdit->GetSelHexString(ws, true);
                g_SearchDialog->m_FindText->SetText(ws);
            }
            else if(g_SearchDialog->WxCheckBoxRegex->GetValue()==false)
            {
                wxString ws;
                g_ActiveMadEdit->GetSelText(ws);
                g_SearchDialog->m_FindText->SetText(ws);
            }
        }
    }
    else
    {
        if(g_SearchDialog->WxCheckBoxRegex->GetValue()==false &&
            !(g_SearchDialog->WxCheckBoxFindHex->GetValue()) )
        {
            wxString ws;
            g_ActiveMadEdit->GetWordFromCaretPos(ws);
            if(!ws.IsEmpty() && ws[0]>wxChar(0x20))
            {
                g_SearchDialog->m_FindText->SetText(ws);
            }
        }
    }

    g_SearchDialog->m_FindText->SelectAll();
    g_SearchDialog->m_FindText->SetFocus();
}

void MadEditFrame::OnSearchFindNext(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    if(g_SearchDialog==NULL)
    {
        g_SearchDialog=new MadSearchDialog(this, -1);
    }
    if(g_ReplaceDialog==NULL)
    {
        g_ReplaceDialog=new MadReplaceDialog(this, -1);
    }

    g_SearchDialog->UpdateCheckBoxByCBHex(g_SearchDialog->WxCheckBoxFindHex->GetValue());

    if(g_ActiveMadEdit->IsSelected() && g_SearchDialog->UseSelectedText())
    {
        if(g_ActiveMadEdit->GetSelectionSize()<=10240)
        {
            if(g_SearchDialog->WxCheckBoxFindHex->GetValue())
            {
                wxString ws;
                g_ActiveMadEdit->GetSelHexString(ws, true);
                g_SearchDialog->m_FindText->SetText(ws);
            }
            else if(g_SearchDialog->WxCheckBoxRegex->GetValue()==false)
            {
                wxString ws;
                g_ActiveMadEdit->GetSelText(ws);
                g_SearchDialog->m_FindText->SetText(ws);
            }
        }
    }

    wxCommandEvent e;
    g_SearchDialog->WxButtonFindNextClick(e);
}

void MadEditFrame::OnSearchFindPrevious(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    if(g_SearchDialog==NULL)
    {
        g_SearchDialog=new MadSearchDialog(this, -1);
    }
    if(g_ReplaceDialog==NULL)
    {
        g_ReplaceDialog=new MadReplaceDialog(this, -1);
    }

    g_SearchDialog->UpdateCheckBoxByCBHex(g_SearchDialog->WxCheckBoxFindHex->GetValue());

    if(g_ActiveMadEdit->IsSelected() && g_SearchDialog->UseSelectedText())
    {
        if(g_ActiveMadEdit->GetSelectionSize()<=10240)
        {
            if(g_SearchDialog->WxCheckBoxFindHex->GetValue())
            {
                wxString ws;
                g_ActiveMadEdit->GetSelHexString(ws, true);
                g_SearchDialog->m_FindText->SetText(ws);
            }
            else if(g_SearchDialog->WxCheckBoxRegex->GetValue()==false)
            {
                wxString ws;
                g_ActiveMadEdit->GetSelText(ws);
                g_SearchDialog->m_FindText->SetText(ws);
            }
        }
    }

    wxCommandEvent e;
    g_SearchDialog->WxButtonFindPrevClick(e);
}

void MadEditFrame::OnSearchReplace(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    if(g_SearchDialog==NULL)
    {
        g_SearchDialog=new MadSearchDialog(this, -1);
    }
    if(g_ReplaceDialog==NULL)
    {
        g_ReplaceDialog=new MadReplaceDialog(this, -1);
    }

    g_SearchDialog->Show(false);

    g_ReplaceDialog->Show();
    g_ReplaceDialog->SetFocus();
    g_ReplaceDialog->Raise();

    wxString fname;
    int fsize;

    g_ReplaceDialog->UpdateCheckBoxByCBHex(g_ReplaceDialog->WxCheckBoxFindHex->GetValue());

    g_ActiveMadEdit->GetFont(fname, fsize);
    g_ReplaceDialog->m_FindText->SetFont(fname, 14);
    g_ReplaceDialog->m_ReplaceText->SetFont(fname, 14);

    if(g_ActiveMadEdit->IsSelected())
    {
        if(g_ActiveMadEdit->GetSelectionSize()<=10240)
        {
            if(g_ReplaceDialog->WxCheckBoxFindHex->GetValue())
            {
                wxString ws;
                g_ActiveMadEdit->GetSelHexString(ws, true);
                g_ReplaceDialog->m_FindText->SetText(ws);
            }
            else if(g_ReplaceDialog->WxCheckBoxRegex->GetValue()==false)
            {
                wxString ws;
                g_ActiveMadEdit->GetSelText(ws);
                g_ReplaceDialog->m_FindText->SetText(ws);
            }
        }
    }
    else
    {
        if(g_ReplaceDialog->WxCheckBoxRegex->GetValue()==false &&
            !(g_ReplaceDialog->WxCheckBoxFindHex->GetValue()) )
        {
            wxString ws;
            g_ActiveMadEdit->GetWordFromCaretPos(ws);
            if(!ws.IsEmpty() && ws[0]>wxChar(0x20))
            {
                g_ReplaceDialog->m_FindText->SetText(ws);
            }
        }
    }

    g_ReplaceDialog->m_FindText->SelectAll();
    g_ReplaceDialog->m_FindText->SetFocus();
}

void MadEditFrame::OnSearchFindInFiles(wxCommandEvent& event)
{
    if(g_SearchDialog==NULL)
    {
        g_SearchDialog=new MadSearchDialog(this, -1);
    }
    if(g_ReplaceDialog==NULL)
    {
        g_ReplaceDialog=new MadReplaceDialog(this, -1);
    }
    if(g_FindInFilesDialog==NULL)
    {
        g_FindInFilesDialog=new MadFindInFilesDialog(this, -1);
    }

    g_FindInFilesDialog->Show();
    g_FindInFilesDialog->SetFocus();
    g_FindInFilesDialog->Raise();

    wxString fname;
    int fsize;
    if(g_ActiveMadEdit) g_ActiveMadEdit->GetFont(fname, fsize);
    else g_FindInFilesDialog->m_FindText->GetFont(fname, fsize);
    g_FindInFilesDialog->m_FindText->SetFont(fname, 14);
    g_FindInFilesDialog->m_ReplaceText->SetFont(fname, 14);

    if(g_ActiveMadEdit && g_ActiveMadEdit->IsSelected())
    {
        if(g_ActiveMadEdit->GetSelectionSize()<=10240)
        {
            if(g_FindInFilesDialog->WxCheckBoxFindHex->GetValue())
            {
                wxString ws;
                g_ActiveMadEdit->GetSelHexString(ws, true);
                g_FindInFilesDialog->m_FindText->SetText(ws);
            }
            else if(g_FindInFilesDialog->WxCheckBoxRegex->GetValue()==false)
            {
                wxString ws;
                g_ActiveMadEdit->GetSelText(ws);
                g_FindInFilesDialog->m_FindText->SetText(ws);
            }
        }
    }
    g_FindInFilesDialog->m_FindText->SelectAll();
    g_FindInFilesDialog->m_FindText->SetFocus();
}

void MadEditFrame::OnSearchShowFindInFilesResults(wxCommandEvent& event)
{
    if (InFocusMode())
    {
        ExecuteCommand("menuFocusMode");
        if (m_AuiManager.GetPane(m_InfoNotebook).IsShown())
        {
            m_InfoNotebook->SetSelection(0);
            return;
        }
    }
    const bool selected = m_InfoNotebook->GetSelection() == 0;
    m_InfoNotebook->SetSelection(0);
    if(selected && m_AuiManager.GetPane(m_InfoNotebook).IsShown())
    {
        m_AuiManager.GetPane(m_InfoNotebook).Hide();
    }
    else
    {
        m_AuiManager.GetPane(m_InfoNotebook).Show();
    }
    m_AuiManager.Update();
}

void MadEditFrame::OnSearchGoToLine(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    static wxString defstr;
    wxString str=wxGetTextFromUser(_("Line Number: (you can input HexNumber: 0xNNN)"), _("Go To Line"), defstr);

    if(!str.IsEmpty())
    {
        defstr=str;
    }

    if (const auto line = MadParseLine(str))
    {
        MadViewState target;
        target.id = g_ActiveMadEdit->Document().Id();
        target.line = std::max(1, *line);
        Navigate(target);
    }
}

void MadEditFrame::OnSearchGoToPosition(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    static wxString defstr;
    wxString str=wxGetTextFromUser(_("Position: (you can input HexNumber: 0xNNN)"), _("Go To Position"), defstr);
    if(!str.IsEmpty())
    {
        defstr=str;

        wxInt64 pos;
        if(StrToInt64(str, pos))
        {
            MadViewState target;
            target.id = g_ActiveMadEdit->Document().Id();
            target.caret.pos = std::max<wxFileOffset>(0, pos);
            Navigate(target);
        }
    }
}

void MadEditFrame::OnSearchGoToLeftBrace(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->GoToLeftBrace();
}
void MadEditFrame::OnSearchGoToRightBrace(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->GoToRightBrace();
}


void MadEditFrame::OnViewEncoding(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    int idx=event.GetId()-menuEncoding1;
    wxString enc=MadEncoding::GetEncodingName(idx);
    g_ActiveMadEdit->SetEncoding(enc);

    wxString str=wxString(wxT('['))+ enc + wxT("] ")+ wxGetTranslation(MadEncoding::GetEncodingDescription(idx).c_str());
    m_RecentEncodings->AddFileToHistory(str);

    int size;
    g_ActiveMadEdit->GetFont(str, size);
    m_RecentFonts->AddFileToHistory(str);
}

void MadEditFrame::OnViewRecentEncoding(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    int idx=event.GetId()-menuRecentEncoding1;
    wxString str=m_RecentEncodings->GetHistoryFile(idx);
    if(!str.IsEmpty())
    {
        // get encname from str
        wxStringTokenizer tkz(str, wxT("[]"), wxTOKEN_STRTOK);
        if( tkz.HasMoreTokens() )
        {
            wxString enc = tkz.GetNextToken();
            g_ActiveMadEdit->SetEncoding(enc);

            m_RecentEncodings->AddFileToHistory(str);

            wxString str;
            int size;
            g_ActiveMadEdit->GetFont(str, size);
            m_RecentFonts->AddFileToHistory(str);
        }

    }
}

void MadEditFrame::OnViewSyntax(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    int idx=event.GetId()-menuSyntax1;
    if (idx < 0 || size_t(idx) >= MadSyntax::GetSyntaxCount()) return;
    wxString title=MadSyntax::GetSyntaxTitle(idx);
    g_ActiveMadEdit->SetSyntax(title);
}

void MadEditFrame::OnViewFontName(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    int idx=event.GetId()-menuFontName1;
    wxString fn;
    int fs;
    g_ActiveMadEdit->GetFont(fn, fs);

    wxString &fontname=g_FontNames[idx];
    g_ActiveMadEdit->SetFont(fontname, fs);

    m_RecentFonts->AddFileToHistory(fontname);
}

void MadEditFrame::OnViewRecentFont(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    int idx=event.GetId()-menuRecentFont1;
    wxString fontname=m_RecentFonts->GetHistoryFile(idx);
    if(!fontname.IsEmpty())
    {
        wxString fn;
        int fs;
        g_ActiveMadEdit->GetFont(fn, fs);
        g_ActiveMadEdit->SetFont(fontname, fs);

        m_RecentFonts->AddFileToHistory(fontname);
    }
}

void MadEditFrame::OnViewFontSize(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    wxString fn;
    int fs;
    g_ActiveMadEdit->GetFont(fn, fs);

    fs=event.GetId()-menuFontSize1 + 1;

    g_ActiveMadEdit->SetFont(fn, fs);
}

void MadEditFrame::OnViewSetFont(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    wxFontData data;
    wxFont font = g_ActiveMadEdit->GetFont();

    MadSyntax* syn = g_ActiveMadEdit->GetSyntax();
    MadAttributes* attr = syn->GetAttributes(aeText);
    data.SetColour(attr->color);

    if((attr->style&fsItalic) != 0) font.SetStyle(wxFONTSTYLE_ITALIC);
    if((attr->style&fsBold) != 0) font.SetWeight(wxFONTWEIGHT_BOLD);
    font.SetUnderlined((attr->style&fsUnderline) != 0);

    if(font.Ok())
    {
        data.SetInitialFont(font);
    }

    wxFontDialog dialog(this, data);
    if (dialog.ShowModal() == wxID_OK)
    {
        font = dialog.GetFontData().GetChosenFont();
        if(font.Ok())
        {
            wxString fn=FixUTF8ToWCS(font.GetFaceName());
            g_ActiveMadEdit->SetFont(fn, font.GetPointSize());
            m_RecentFonts->AddFileToHistory(fn);
        }

        attr->color = dialog.GetFontData().GetColour();

        MadFontStyles style = fsNone;
        if(font.GetWeight()==wxFONTWEIGHT_BOLD) style |= fsBold;
        if(font.GetStyle()==wxFONTSTYLE_ITALIC) style |= fsItalic;
        if(font.GetUnderlined()) style |= fsUnderline;
        attr->style = style;

        syn->SaveAttributes();
        ApplySyntaxFamily(syn, false);
    }
}

void MadEditFrame::OnViewFixedWidthMode(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Fixed, event.IsChecked());
}

void MadEditFrame::OnViewTabColumn(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    int col=event.GetId()-menuTabColumn1 +1;
    auto layers = m_Settings.Get(*this, *g_ActiveMadEdit);
    auto &target = UseDocumentTabWidth(*this, layers) ? layers.document : layers.user;
    target[MadSettings::TabColumns] = col;
    m_Settings.Commit(*this, *g_ActiveMadEdit, layers);
}

void MadEditFrame::OnViewLineSpacing(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    int ls=(event.GetId()-menuLineSpacing100)*5 + 100;
    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Spacing, ls);
}

void MadEditFrame::OnViewNoWrap(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Wrap, wwmNoWrap);
}
void MadEditFrame::OnViewWrapByWindow(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Wrap, wwmWrapByWindow);
}
void MadEditFrame::OnViewWrapByColumn(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Wrap, wwmWrapByColumn);
}

void MadEditFrame::OnViewDisplayLineNumber(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Numbers, event.IsChecked());
}
void MadEditFrame::OnViewShowEndOfLine(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Endings, event.IsChecked());
}
void MadEditFrame::OnViewShowTabChar(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Tabs, event.IsChecked());
}
void MadEditFrame::OnViewShowSpaceChar(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Spaces, event.IsChecked());
}
void MadEditFrame::OnViewMarkActiveLine(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::ActiveLine, event.IsChecked());
}
void MadEditFrame::OnViewMarkBracePair(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    m_Display->ChangeView(*g_ActiveMadEdit, MadDisplay::Braces, event.IsChecked());
}

void MadEditFrame::OnViewTextMode(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->SetEditMode(emTextMode);
}
void MadEditFrame::OnViewColumnMode(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->SetEditMode(emColumnMode);
}
void MadEditFrame::OnViewHexMode(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->SetEditMode(emHexMode);
}


void MadEditFrame::OnToolsOptions(wxCommandEvent& event)
{
    if(g_OptionsDialog==NULL) g_OptionsDialog=new MadOptionsDialog(this, -1);

    g_OptionsDialog->LoadOptions();
    g_OptionsDialog->OpenTopic(event.GetString());
    while (g_OptionsDialog->ShowModal() == wxID_OK)
    {
        // A declined review keeps the draft, but never queues a tool for
        // a later OK. Only Apply reloads the controls from saved settings.
        const auto command = g_OptionsDialog->TakeNextCommand();
        if (!ApplyOptions()) continue;
        if (!command.empty() && !ExecuteCommand(command))
            wxMessageBox(_("This command is currently unavailable."), _("Options"), wxOK | wxICON_INFORMATION, this);
        break;
    }
}

bool MadEditFrame::ApplyOptions()
{
    if (!g_OptionsDialog->ConfirmChanges()) return false;
    if (!g_OptionsDialog->SavePreferences())
    {
        wxMessageBox(_("Settings could not be saved. Refresh the project and try again."),
                     _("Options"), wxOK | wxICON_WARNING, this);
        return false;
    }
    // save options
    wxString oldpath=m_Config->GetPath();
    m_Config->SetPath(wxT("/MadEdit"));

    bool rcm, msc, mscck, mmp;
    wxString mc;

    m_Config->Write(wxT("Language"), g_OptionsDialog->WxComboBoxLanguage->GetValue());
    m_Config->Write(wxT("SingleInstance"), g_OptionsDialog->WxCheckBoxSingleInstance->GetValue());

    rcm=g_OptionsDialog->WxCheckBoxRecordCaretMovements->GetValue();
    m_Config->Write(wxT("RecordCaretMovements"), rcm);

    m_Config->Write(wxT("MaxSizeToLoad"), g_OptionsDialog->WxEditMaxSizeToLoad->GetValue());

    m_Config->Write(wxT("MaxTextFileSize"), g_OptionsDialog->WxEditMaxTextFileSize->GetValue());
    m_Config->Write(wxT("DefaultEncoding"), g_OptionsDialog->WxComboBoxEncoding->GetValue());

#ifdef __WXMSW__
    if (g_OptionsDialog->ExplorerChanged())
    {
        if (g_OptionsDialog->WxCheckBoxRightClickMenu->GetValue())
        {
            wxRegKey *pRegKey = new wxRegKey(wxT("HKEY_CURRENT_USER\\Software\\Classes\\*\\shell\\MadEdit Nova\\command"));
            pRegKey->Create();
            wxString exepath=GetExecutablePath();
            pRegKey->SetValue(wxEmptyString, wxString(wxT('"'))+exepath+wxString(wxT("\" \"%1\"")));
            delete pRegKey;
        }
        else
        {
            wxRegKey *pRegKey = new wxRegKey(wxT("HKEY_CURRENT_USER\\Software\\Classes\\*\\shell\\MadEdit Nova"));
            pRegKey->DeleteSelf();
            delete pRegKey;
        }
    }
#endif

    m_Config->Write(wxT("MaxLineLength"), g_OptionsDialog->WxEditMaxLineLength->GetValue());

    mc=g_OptionsDialog->WxEditMaxColumns->GetValue();
    m_Config->Write(wxT("MaxColumns"), mc);

    m_Config->Write(wxT("DateTimeFormat"), g_OptionsDialog->WxEditDateTime->GetValue());
    m_Config->Write(wxT("DateTimeInEnglish"), g_OptionsDialog->WxCheckBoxDateTimeInEnglish->GetValue());

    msc=g_OptionsDialog->WxCheckBoxMouseSelectToCopy->GetValue();
    m_Config->Write(wxT("MouseSelectToCopy"), msc);

    mscck=g_OptionsDialog->WxRequireCtrl->GetValue();
    m_Config->Write(wxT("MouseSelectToCopyWithCtrlKey"), mscck);

    mmp=g_OptionsDialog->WxCheckBoxMiddleMouseToPaste->GetValue();
    m_Config->Write(wxT("MiddleMouseToPaste"), mmp);

    extern bool g_DoNotSaveSettings;
    g_DoNotSaveSettings=g_OptionsDialog->WxCheckBoxDoNotSaveSettings->GetValue();

    m_Config->Write(wxT("ReloadFiles"), g_OptionsDialog->WxCheckBoxReloadFiles->GetValue());
    m_Config->Write("HotExit", g_OptionsDialog->WxCheckBoxHotExit->GetValue());
    ApplyPerformance(g_OptionsDialog->PerformanceOptions());
    m_Config->Write(wxT("RestoreCaretPos"), g_OptionsDialog->WxCheckBoxRestoreCaretPos->GetValue());


    bool bb;
    long ll;
    wxString ss;
    bb=g_OptionsDialog->WxCheckBoxPrintSyntax->GetValue();
    m_Config->Write(wxT("PrintSyntax"), bb);

    bb=g_OptionsDialog->WxCheckBoxPrintLineNumber->GetValue();
    m_Config->Write(wxT("PrintLineNumber"), bb);

    bb=g_OptionsDialog->WxCheckBoxPrintEndOfLine->GetValue();
    m_Config->Write(wxT("PrintEndOfLine"), bb);

    bb=g_OptionsDialog->WxCheckBoxPrintTabChar->GetValue();
    m_Config->Write(wxT("PrintTabChar"), bb);

    bb=g_OptionsDialog->WxCheckBoxPrintSpaceChar->GetValue();
    m_Config->Write(wxT("PrintSpaceChar"), bb);

    ll=g_OptionsDialog->WxRadioBoxPrintOffset->GetSelection();
    m_Config->Write(wxT("PrintOffsetHeader"), ll);

    bb=g_OptionsDialog->WxCheckBoxPrintPageHeader->GetValue();
    m_Config->Write(wxT("PrintPageHeader"), bb);

    ss=g_OptionsDialog->WxEditHeaderLeft->GetValue();
    m_Config->Write(wxT("PageHeaderLeft"), ss);
    ss=g_OptionsDialog->WxEditHeaderCenter->GetValue();
    m_Config->Write(wxT("PageHeaderCenter"), ss);
    ss=g_OptionsDialog->WxEditHeaderRight->GetValue();
    m_Config->Write(wxT("PageHeaderRight"), ss);

    bb=g_OptionsDialog->WxCheckBoxPrintPageFooter->GetValue();
    m_Config->Write(wxT("PrintPageFooter"), bb);

    ss=g_OptionsDialog->WxEditFooterLeft->GetValue();
    m_Config->Write(wxT("PageFooterLeft"), ss);
    ss=g_OptionsDialog->WxEditFooterCenter->GetValue();
    m_Config->Write(wxT("PageFooterCenter"), ss);
    ss=g_OptionsDialog->WxEditFooterRight->GetValue();
    m_Config->Write(wxT("PageFooterRight"), ss);

    int count=int(m_Notebook->GetPageCount());
    for(int i=0;i<count;i++)
    {
        MadEdit *madedit=m_Notebook->EditorAt(i);

        madedit->SetRecordCaretMovements(rcm);
        madedit->SetMouseSelectToCopy(msc);
        madedit->SetMouseSelectToCopyWithCtrlKey(mscck);
        madedit->SetMiddleMouseToPaste(mmp);
        long lo;
        if(mc.ToLong(&lo)) madedit->SetMaxColumns(lo);
    }


    extern bool g_ResetAllKeys;
    g_ResetAllKeys=g_OptionsDialog->WxCheckBoxResetAllKeys->GetValue();

    // apply the changed keybindings
    if(g_OptionsDialog->ChangedTreeItemDataList.size()!=0)
    {
        // Remove every displaced shortcut before assigning the new owners.
        for(auto *item : g_OptionsDialog->ChangedTreeItemDataList)
        {
            auto *cd = item->cmddata;
            if(cd->menu_id)
                MadEdit::ms_KeyBindings.RemoveByMenuId(cd->menu_id);
            else
                MadEdit::ms_KeyBindings.RemoveByCommand(cd->command);
        }

        for(auto *tid : g_OptionsDialog->ChangedTreeItemDataList)
        {
            CommandData *cd = tid->cmddata;
            if(cd->menu_id > 0)
            {
                size_t idx=0, count=tid->keys.GetCount();
                for(;idx<count;idx++)
                {
                    MadEdit::ms_KeyBindings.Add(StringToShortCut(tid->keys[idx]), idx==0, cd->menu_id, true);
                }
            }
            else if(cd->command > 0)
            {
                size_t idx=0, count=tid->keys.GetCount();
                for(;idx<count;idx++)
                {
                    MadEdit::ms_KeyBindings.Add(StringToShortCut(tid->keys[idx]), cd->command, true);
                }
            }
        }

        ResetAcceleratorTable();
    }

    m_Config->SetPath(oldpath);
    if (m_SublimeNavigation != g_OptionsDialog->NavigationKeys())
        SetSublimeNavigation(g_OptionsDialog->NavigationKeys());
    return true;
}

void MadEditFrame::OnToolsHighlighting(wxCommandEvent& event)
{
    if(g_HighlightingDialog==NULL) g_HighlightingDialog=new MadHighlightingDialog(this, -1);

    if(g_ActiveMadEdit)
    {
        g_HighlightingDialog->m_InitSetting=g_ActiveMadEdit->GetSyntaxTitle();
    }
    else
    {
        g_HighlightingDialog->m_InitSetting=wxT("XXX");
    }
    int id=g_HighlightingDialog->ShowModal();
    g_HighlightingDialog->FreeSyntax(id!=wxID_OK); // press cancel to restore the syntax

    if(g_ActiveMadEdit)
    {
        g_ActiveMadEdit->SetFocus();
    }
}

#ifdef __WXMSW__
void MadEditFrame::OnToolsFileAssociation(wxCommandEvent& event)
{
    MadFileAssociationDialog fadialog(this, -1);
    fadialog.ShowModal();
}
#endif

void MadEditFrame::OnToolsToggleBOM(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->ToggleBOM();
}
void MadEditFrame::OnToolsConvertToDOS(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->ConvertNewLineType(nltDOS);
}
void MadEditFrame::OnToolsConvertToMAC(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->ConvertNewLineType(nltMAC);
}
void MadEditFrame::OnToolsConvertToUNIX(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->ConvertNewLineType(nltUNIX);
}

void MadEditFrame::OnToolsInsertDOS(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->SetInsertNewLineType(nltDOS);
}
void MadEditFrame::OnToolsInsertMAC(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->SetInsertNewLineType(nltMAC);
}
void MadEditFrame::OnToolsInsertUNIX(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    g_ActiveMadEdit->SetInsertNewLineType(nltUNIX);
}


void MadEditFrame::OnToolsConvertEncoding(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    if(g_ConvEncDialog==NULL) g_ConvEncDialog=new MadConvEncDialog(this, -1);

    if(g_ConvEncDialog->ShowModal()==wxID_OK)
    {
        g_ActiveMadEdit->ConvertEncoding(g_ConvEncDialog->WxComboBoxEncoding->GetValue(),
                                         MadConvertEncodingFlag(g_ConvEncDialog->WxRadioBoxOption->GetSelection()));
        wxString oldpath=m_Config->GetPath();
        m_Config->SetPath(wxT("/MadEdit"));
        m_Config->Write(wxT("/MadEdit/ConvertEncoding"), g_ConvEncDialog->WxComboBoxEncoding->GetValue());
        m_Config->SetPath(oldpath);

        wxString str=wxString(wxT('['))+ g_ActiveMadEdit->GetEncodingName() + wxT("] ")+
                     wxGetTranslation(g_ActiveMadEdit->GetEncodingDescription().c_str());
        m_RecentEncodings->AddFileToHistory(str);

        int size;
        g_ActiveMadEdit->GetFont(str, size);
        m_RecentFonts->AddFileToHistory(str);
    }
}

void MadEditFrame::OnToolsSimp2TradChinese(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;
    g_ActiveMadEdit->ConvertChinese(cefSC2TC);
}

void MadEditFrame::OnToolsTrad2SimpChinese(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;
    g_ActiveMadEdit->ConvertChinese(cefTC2SC);
}

void MadEditFrame::OnToolsKanji2TradChinese(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;
    g_ActiveMadEdit->ConvertChinese(cefJK2TC);
}

void MadEditFrame::OnToolsKanji2SimpChinese(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;
    g_ActiveMadEdit->ConvertChinese(cefJK2SC);
}

void MadEditFrame::OnToolsChinese2Kanji(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;
    g_ActiveMadEdit->ConvertChinese(cefC2JK);
}

void MadEditFrame::OnToolsSimp2TradClipboard(wxCommandEvent& event)
{
    ConvertChineseInClipboard(ccfSimp2Trad);
}

void MadEditFrame::OnToolsTrad2SimpClipboard(wxCommandEvent& event)
{
    ConvertChineseInClipboard(ccfTrad2Simp);
}

void MadEditFrame::OnToolsKanji2TradClipboard(wxCommandEvent& event)
{
    ConvertChineseInClipboard(ccfKanji2Trad);
}

void MadEditFrame::OnToolsKanji2SimpClipboard(wxCommandEvent& event)
{
    ConvertChineseInClipboard(ccfKanji2Simp);
}

void MadEditFrame::OnToolsChinese2KanjiClipboard(wxCommandEvent& event)
{
    ConvertChineseInClipboard(ccfChinese2Kanji);
}

void MadEditFrame::OnToolsWordCount(wxCommandEvent& event)
{
    if(g_ActiveMadEdit==NULL) return;

    MadWordCountDialog dialog(this, -1);
    dialog.ShowModal();
}

void MadEditFrame::OnWindowToggleWindow(wxCommandEvent& event)
{
    int count=int(m_Notebook->GetPageCount());
    if(count<=1) return;

    int selid=m_Notebook->GetSelection();

    g_CheckModTimeForReload=false;

    if( g_PrevPageID >= 0 &&
        g_PrevPageID <  count &&
        g_PrevPageID != selid)
    {
        m_Notebook->SetSelection(g_PrevPageID);
        g_PrevPageID=selid;
    }
    else
    {
        g_PrevPageID=selid;
        m_Notebook->AdvanceSelection(true);
    }

    MadEdit *madedit=m_Notebook->EditorAt(m_Notebook->GetSelection());
    if(madedit!=g_ActiveMadEdit)
    {
        wxAuiNotebookEvent event(wxEVT_AUINOTEBOOK_PAGE_CHANGED, m_Notebook->GetId());
        event.SetSelection(m_Notebook->GetSelection());
        event.SetOldSelection(g_PrevPageID);
        event.SetEventObject(this);
        OnNotebookPageChanged(event);
    }

    g_CheckModTimeForReload=true;
    g_ActiveMadEdit->ReloadByModificationTime();
}

void MadEditFrame::OnWindowPreviousWindow(wxCommandEvent& event)
{
    if(m_Notebook->GetPageCount()<=1) return;

    g_PrevPageID=m_Notebook->GetSelection();
    g_CheckModTimeForReload=false;
    m_Notebook->AdvanceSelection(false);

    MadEdit *madedit=m_Notebook->EditorAt(m_Notebook->GetSelection());
    if(madedit!=g_ActiveMadEdit)
    {
        wxAuiNotebookEvent event(wxEVT_AUINOTEBOOK_PAGE_CHANGED, m_Notebook->GetId());
        event.SetSelection(m_Notebook->GetSelection());
        event.SetOldSelection(g_PrevPageID);
        event.SetEventObject(this);
        OnNotebookPageChanged(event);
    }

    g_CheckModTimeForReload=true;
    g_ActiveMadEdit->ReloadByModificationTime();
}
void MadEditFrame::OnWindowNextWindow(wxCommandEvent& event)
{
    if(m_Notebook->GetPageCount()<=1) return;

    g_PrevPageID=m_Notebook->GetSelection();
    g_CheckModTimeForReload=false;
    m_Notebook->AdvanceSelection(true);

    MadEdit *madedit=m_Notebook->EditorAt(m_Notebook->GetSelection());
    if(madedit!=g_ActiveMadEdit)
    {
        wxAuiNotebookEvent event(wxEVT_AUINOTEBOOK_PAGE_CHANGED, m_Notebook->GetId());
        event.SetSelection(m_Notebook->GetSelection());
        event.SetOldSelection(g_PrevPageID);
        event.SetEventObject(this);
        OnNotebookPageChanged(event);
    }

    g_CheckModTimeForReload=true;
    g_ActiveMadEdit->ReloadByModificationTime();
}

wxString FindUserManual(const wxString &language, const wxArrayString &roots)
{
    const bool traditional = language.StartsWith("zh_TW") || language == "zh_HK" ||
                             language.StartsWith("zh_MO") || language.Contains("@Hant");
    for (const auto &root : roots)
    {
        const wxString help = root + "help/";
        if (traditional && wxFileExists(help + "zh-TW/index.html"))
            return help + "zh-TW/index.html";
        if (wxFileExists(help + "en/index.html"))
            return help + "en/index.html";
    }
    return {};
}

void MadEditFrame::OnUserManual(wxCommandEvent&)
{
    // Look only in application resources, never in the current project.
    wxArrayString roots;
    roots.Add(MadPaths::Get().ResourceDir());
#ifdef DATA_DIR
    if (!MadPaths::Get().IsPortable()) roots.Add(wxT(DATA_DIR "/madedit-nova/"));
#endif
    const auto *locale = wxGetLocale();
    const auto path = FindUserManual(locale ? locale->GetCanonicalName() : wxString(), roots);
    if (path.empty())
    {
        wxMessageBox(_("User manual not found. Restore the help folder from the MadEdit Nova package."),
                     _("User Manual"), wxOK | wxICON_WARNING, this);
        return;
    }
    bool launched;
    {
        wxLogNull quiet;
        launched = wxLaunchDefaultApplication(wxFileName(path).GetFullPath());
    }
    if (!launched)
        wxMessageBox(_("Open this file in your browser:") + wxString("\n") + path,
                     _("User Manual"), wxOK | wxICON_WARNING, this);
}

void MadEditFrame::OnHelpAbout(wxCommandEvent& event)
{
    MadAboutDialog dlg(this);
    dlg.WxMemo1->AppendText(g_MadEdit_Version + wxT("\n\nClassic roots. Modern editing.\n\n") +
                            _("Based on the original MadEdit editor."));
    dlg.ShowModal();
}

