///////////////////////////////////////////////////////////////////////////////
// Name:        MadEdit/MadEditBasic.cpp
// Description: basic functions of MadEdit
// Author:      madedit@gmail.com
// Licence:     GPL
///////////////////////////////////////////////////////////////////////////////

#include "../MadSyntaxFamily.h"
#include "MadEdit.h"
#include "../MadNavigation.h"
#include "../MadSettings.h"
#include "../MadEditFrame.h"
#include "../MadSession.h"
#include <boost/crc.hpp>

#include <wx/clipbrd.h>

#include <wx/filename.h>
#include "MadSyntaxDetection.h"


#ifdef _DEBUG
#include <crtdbg.h>
#define new new(_NORMAL_BLOCK ,__FILE__, __LINE__)
#endif

extern const ucs4_t HexHeader[];

//==============================================================================

const int CR_Points_Count = 5;
const int CR_Points[CR_Points_Count+1][2]=
{
    {   0,   0 },
    { 400,   0 },
    { 400, 999 },
    { 101, 700 },
    { 400, 700 },
    { 600, 999 }     // max value
};

const int LF_Points_Count = 5;
const int LF_Points[LF_Points_Count+1][2]=
{
    { 578,   0 },
    { 178,   0 },
    { 178, 999 },
    { 477, 700 },
    { 178, 700 },
    { 600, 999 } // max value
};

const int CRLF_Points_Count = 8;
const int CRLF_Points[CRLF_Points_Count+1][2]=
{
    {   0,   0 },
    { 560,   0 },
    { 300,   0 },
    { 300, 700 },
    {  76, 700 },
    { 300, 999 },
    { 524, 700 },
    { 300, 700 },
    { 600, 999 } // max value
};

/*
const int CR_Points2_Count = 14;
const int CR_Points2[CR_Points2_Count+1][2]=
{
    {   0,   0 },
    {   0, 601 },
    { 255, 348 },
    { 255, 850 },
    {  79, 644 },
    {  56, 667 },
    { 278, 999 },
    { 502, 664 },
    { 479, 641 },
    { 304, 850 },
    { 304, 270 },
    { 281, 247 },
    {  70, 457 },
    {  70,   0 },
    { 600, 999 }     // max value
};

const int LF_Points2_Count = 14;
const int LF_Points2[LF_Points2_Count+1][2]=
{
    { 255, 273 },
    { 255, 850 },
    {  79, 644 },
    {  56, 667 },
    { 278, 999 },
    { 502, 664 },
    { 479, 641 },
    { 304, 850 },
    { 304, 345 },
    { 558, 559 },
    { 558,   0 },
    { 488,   0 },
    { 488, 454 },
    { 281, 247 },
    { 600, 999 } // max value
};

const int CRLF_Points2_Count = 18;
const int CRLF_Points2[CRLF_Points2_Count+1][2]=
{
    {   0,   0 },
    {   0, 601 },
    { 255, 348 },
    { 255, 850 },
    {  79, 644 },
    {  56, 667 },
    { 278, 999 },
    { 502, 664 },
    { 479, 641 },
    { 304, 850 },
    { 304, 345 },
    { 558, 559 },
    { 558,   0 },
    { 488,   0 },
    { 488, 454 },
    { 281, 247 },
    {  70, 457 },
    {  70,   0 },
    { 600, 999 } // max value
};
*/

void MadEdit::SetSyntax(const wxString &title)
{
    if(m_Syntax->m_Title != title)
    {
        delete m_Syntax;
        m_Syntax = MadSyntax::GetSyntaxByTitle(title);
        m_Syntax->SetEncoding(m_Encoding);
        m_Syntax->InitNextWord1(m_Lines, m_WordBuffer, m_WidthBuffer,
            m_TextFont->GetFaceName(), m_TextFont->GetPointSize(), m_TextFont->GetFamily());

        m_Lines->m_Syntax=m_Syntax;

        if(!m_LoadingFile)
        {
            if(IsTextFile())    // data is text
            {
                ReformatAll();

                DoStatusChanged();
                DoSelectionChanged();

                m_RepaintAll = true;
                Refresh(false);
            }
        }
    }
}

void MadEdit::ApplySyntaxAttributes(MadSyntax *syn, bool matchTitle)
{
    const bool outer = !matchTitle || syn->m_Title == m_Syntax->m_Title;
    if (outer || m_Syntax->UpdateEmbedded(syn))
    {
        if (outer) m_Syntax->AssignAttributes(syn);
        if(m_EditMode==emHexMode && m_HexDigitBitmap)
        {
            delete m_HexDigitBitmap;
            m_HexDigitBitmap=NULL;
        }
        m_RepaintAll = true;
        Refresh(false);
    }
}

void MadEdit::SetEncoding(const wxString &encname)
{
    MadDocument::Transaction transaction(m_Document);
    if(encname.Lower() != m_Encoding->GetName().Lower())
    {
        m_Document.reset = true;
        delete m_Encoding;
        m_Encoding=new MadEncoding(encname);
        m_Lines->SetEncoding(m_Encoding);
        m_Syntax->SetEncoding(m_Encoding);

        wxString fontname;
        m_Config->Read(wxString(wxT("/Fonts/"))+m_Encoding->GetName(), &fontname, m_Encoding->GetFontName());

        bool oldlf=m_LoadingFile;
        m_LoadingFile=true;
        SetTextFont(fontname, m_TextFont->GetPointSize(), false);
        m_LoadingFile=oldlf;

        if(!m_LoadingFile)
        {
            if(IsTextFile())    // data is text
            {
                ReformatAll();
            }
            else // hex data
            {
                AppearCaret();
                UpdateScrollBarPos();

                if(!m_CaretAtHexArea)
                {
                    UpdateTextAreaXPos();
                    m_LastTextAreaXPos = m_TextAreaXPos;
                }
            }

            DoStatusChanged();
            DoSelectionChanged();

            m_RepaintAll = true;
            Refresh(false);
        }
    }
}


void MadEdit::SetRecordCaretMovements(bool value)
{
    if(value!=m_RecordCaretMovements)
    {
        m_RecordCaretMovements=value;

        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/RecordCaretMovements"), value);
            m_Config->SetPath(oldpath);
        }
    }
}


void MadEdit::SetTextFont(const wxString &name, int size, bool forceReset)
{
    if(size < 1) size = 1;

    if(forceReset || size!=m_TextFont->GetPointSize() || name!=m_TextFont->GetFaceName())
    {
        m_TextFont=wxTheFontList->FindOrCreateFont(size, //font.GetFamily(), font.GetStyle(), font.GetWeight(), font.GetUnderlined(), name);
            wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL, false, name);

        memset(m_TextFontWidths, 0, sizeof(m_TextFontWidths));
        m_TextFontWidths[0] = FontWidthManager::GetFontWidths(0, name, size, this);

        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxString(wxT("/Fonts/"))+m_Encoding->GetName(), name);
            m_Config->Write(wxT("/MadEdit/TextFontSize"), size);
            m_Config->SetPath(oldpath);
        }


        if(m_EditMode==emHexMode)
        {
            m_DoRecountLineWidth=true;
        }
        else
        {
            MadEditSuperClass::SetFont(*m_TextFont);
            m_TextFontHeight=GetCharHeight();

            bool ofwm=m_FixedWidthMode;
            m_FixedWidthMode=false; // avoid effecting on GetUCharWidth();

            m_TextFontAveCharWidth=GetUCharWidth(0x20);//GetCharWidth();

            int w;
            m_TextFontMaxDigitWidth=GetUCharWidth('0');
            for(wxChar wc=wxT('1');wc<=wxT('9');wc++)
            {
                w=GetUCharWidth(wc);
                if(w>m_TextFontMaxDigitWidth)
                {
                    m_TextFontMaxDigitWidth=w;
                    m_TextFontAveCharWidth=w;
                }
            }

            if(ofwm)//(m_FixedWidthMode)
            {
                m_TextFontAveCharWidth=m_TextFontMaxDigitWidth;

                if(!HexPrinting())
                {
                    w=GetUCharWidth('W');
                    if(w>m_TextFontMaxDigitWidth)
                    {
                        m_TextFontMaxDigitWidth=w;
                        m_TextFontAveCharWidth=w;
                    }
                }
                else
                {
                    for(wxChar wc=wxT('A');wc<=wxT('F');wc++)
                    {
                        w=GetUCharWidth(wc);
                        if(w>m_TextFontMaxDigitWidth)
                        {
                            m_TextFontMaxDigitWidth=w;
                            m_TextFontAveCharWidth=w;
                        }
                    }
                }
            }

            m_FixedWidthMode=ofwm;


            m_LeftMarginWidth = (m_TextFontAveCharWidth >> 1)-1;
            m_RightMarginWidth = m_TextFontAveCharWidth << 1;

            m_Syntax->InitNextWord1(m_Lines, m_WordBuffer, m_WidthBuffer,
                name, size, m_TextFont->GetFamily());


            // prepare m_Space_Points, m_EOF_Points
            const int cw = GetUCharWidth(0x20);   //FFontAveCharWidth;
            {
                const int t1 = m_TextFontHeight / 5;
                const int y = 1 + m_TextFontHeight - t1;
                const int x = cw / 4;
                m_Space_Points[0].x = x;
                m_Space_Points[0].y = y;
                m_Space_Points[1].x = 3 * x;
                m_Space_Points[1].y = y;
                m_Space_Points[2].x = cw >> 1;
                m_Space_Points[2].y = y - m_TextFontHeight/6;
                m_Space_Points[3].x = x;
                m_Space_Points[3].y = y;
            }
            {
                const int t1 = m_TextFontHeight / 5;
                const int x = cw - 1;
                int y = t1 + 1;
                m_EOF_Points[0].x = x;
                m_EOF_Points[0].y = y;
                m_EOF_Points[1].x = x;
                m_EOF_Points[1].y = y += (m_TextFontHeight - (t1 << 1));
                m_EOF_Points[2].x = x - (cw - 3);
                m_EOF_Points[2].y = y;
                m_EOF_Points[3].x = cw / 2;
                m_EOF_Points[3].y = y - (m_TextFontHeight  / 6 );
                m_EOF_Points[4].x = cw / 2;
                m_EOF_Points[4].y = y;
            }
            //m_CR_Points[], m_LF_Points[], m_CRLF_Points[];
            {
                const int t1 = m_TextFontHeight / 5;
                const int x = cw/5;

                m_CR_Points_Count = CR_Points_Count;
                m_LF_Points_Count = LF_Points_Count;
                m_CRLF_Points_Count = CRLF_Points_Count;
                {
                    const int maxX = CR_Points[CR_Points_Count][0] * 7;
                    const int maxY = CR_Points[CR_Points_Count][1] * 7;
                    for(int i=0; i< CR_Points_Count; ++i)
                    {
                        int tx = CR_Points[i][0]*cw*5 / maxX;
                        int ty = CR_Points[i][1]*m_TextFontHeight*5 / maxY;
                        m_CR_Points[i].x = tx + x;
                        m_CR_Points[i].y = ty + t1;
                    }
                }
                {
                    const int maxX = LF_Points[LF_Points_Count][0] * 7;
                    const int maxY = LF_Points[LF_Points_Count][1] * 7;
                    for(int i=0; i< LF_Points_Count; ++i)
                    {
                        int tx = LF_Points[i][0]*cw*5 / maxX;
                        int ty = LF_Points[i][1]*m_TextFontHeight*5 / maxY;
                        m_LF_Points[i].x = tx + x ;
                        m_LF_Points[i].y = ty + t1;
                    }
                }
                {
                    const int maxX = CRLF_Points[CRLF_Points_Count][0] * 7;
                    const int maxY = CRLF_Points[CRLF_Points_Count][1] * 7;
                    for(int i=0; i< CRLF_Points_Count; ++i)
                    {
                        int tx = CRLF_Points[i][0]*cw*5 / maxX;
                        int ty = CRLF_Points[i][1]*m_TextFontHeight*5 / maxY;
                        m_CRLF_Points[i].x = tx + x ;
                        m_CRLF_Points[i].y = ty + t1;
                    }
                }

                /*
                m_CR_Points_Count = CR_Points2_Count;
                m_LF_Points_Count = LF_Points2_Count;
                m_CRLF_Points_Count = CRLF_Points2_Count;
                {
                    const int maxX = CR_Points2[CR_Points2_Count][0] * 7;
                    const int maxY = CR_Points2[CR_Points2_Count][1] * 7;
                    for(int i=0; i< CR_Points2_Count; ++i)
                    {
                        int tx = CR_Points2[i][0]*cw*5 / maxX;
                        int ty = CR_Points2[i][1]*m_TextFontHeight*5 / maxY;
                        m_CR_Points[i].x = tx + x;
                        m_CR_Points[i].y = ty + t1;
                    }
                }
                {
                    const int maxX = LF_Points2[LF_Points2_Count][0] * 7;
                    const int maxY = LF_Points2[LF_Points2_Count][1] * 7;
                    for(int i=0; i< LF_Points2_Count; ++i)
                    {
                        int tx = LF_Points2[i][0]*cw*5 / maxX;
                        int ty = LF_Points2[i][1]*m_TextFontHeight*5 / maxY;
                        m_LF_Points[i].x = tx + x;
                        m_LF_Points[i].y = ty + t1;
                    }
                }
                {
                    const int maxX = CRLF_Points2[CRLF_Points2_Count][0] * 7;
                    const int maxY = CRLF_Points2[CRLF_Points2_Count][1] * 7;
                    for(int i=0; i< CRLF_Points2_Count; ++i)
                    {
                        int tx = CRLF_Points2[i][0]*cw*5 / maxX;
                        int ty = CRLF_Points2[i][1]*m_TextFontHeight*5 / maxY;
                        m_CRLF_Points[i].x = tx + x;
                        m_CRLF_Points[i].y = ty + t1;
                    }
                }
                */
            }

            UpdateAppearance();
            m_RepaintAll=true;

            SetCaretType(m_CaretType);

            if(!m_LoadingFile)
            {
                RecountLineWidth(true);

                UpdateScrollBarPos();
                Refresh(false);

                DoStatusChanged();
            }
            else
            {
                m_DoRecountLineWidth=true;
            }
        }
    }
}

void MadEdit::SetHexFont(const wxString &name, int size, bool forceReset)
{
    if(size < 1) size = 1;

    if(forceReset || size!=m_HexFont->GetPointSize() || name!=m_HexFont->GetFaceName())
    {
        m_HexFont=wxTheFontList->FindOrCreateFont(size, //font.GetFamily(), font.GetStyle(), font.GetWeight(), font.GetUnderlined(), name);
            wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL, false, name);

        memset(m_HexFontWidths, 0, sizeof(m_HexFontWidths));
        m_HexFontWidths[0]=FontWidthManager::GetFontWidths(0, name, size, this);

        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxString(wxT("/MadEdit/HexFontName")), name);
            m_Config->Write(wxT("/MadEdit/HexFontSize"), size);
            m_Config->SetPath(oldpath);
        }

        if(m_HexDigitBitmap)
        {
            delete m_HexDigitBitmap;
            m_HexDigitBitmap=NULL;
        }

        if(m_EditMode==emHexMode)
        {
            MadEditSuperClass::SetFont(*m_HexFont);
            m_HexFontHeight=GetCharHeight();

            GetHexUCharWidth(0x20);

            int w;
            m_HexFontMaxDigitWidth=GetHexUCharWidth('0');
            for(wxChar wc=wxT('1');wc<=wxT('9');wc++)
            {
                w=GetHexUCharWidth(wc);
                if(w>m_HexFontMaxDigitWidth)
                    m_HexFontMaxDigitWidth=w;
            }
            for(wxChar wc=wxT('A');wc<=wxT('F');wc++)
            {
                w=GetHexUCharWidth(wc);
                if(w>m_HexFontMaxDigitWidth)
                    m_HexFontMaxDigitWidth=w;
            }

            UpdateAppearance();
            m_RepaintAll=true;

            SetCaretType(ctBlock);

            if(!m_LoadingFile)
            {
                UpdateScrollBarPos();

                if(!m_CaretAtHexArea)
                {
                    int crow = m_CaretPos.pos >> 4;
                    if(crow >= m_TopRow && crow < m_TopRow + m_HexRowCount)
                    {
                        UpdateTextAreaXPos();
                        m_LastTextAreaXPos = m_TextAreaXPos;
                    }
                }

                Refresh(false);
                DoStatusChanged();
            }
        }
    }
}

void MadEdit::SetFixedWidthMode(bool mode)
{
    if(mode!=m_FixedWidthMode)
    {
        m_FixedWidthMode=mode;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/FixedWidthMode"), mode);
            m_Config->SetPath(oldpath);
        }

        SetTextFont(m_TextFont->GetFaceName(), m_TextFont->GetPointSize(), true);
    }
}

void MadEdit::SetLineSpacing(int percent)
{
    if(percent<100) percent=100;
    else if(percent>500) percent=500;

    if(percent != m_LineSpacing)
    {
        m_LineSpacing=percent;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/LineSpacing"), percent);
            m_Config->SetPath(oldpath);
        }

        if(m_EditMode!=emHexMode)
        {
            m_RepaintAll=true;
            UpdateAppearance();
            UpdateScrollBarPos();
            Refresh(false);
        }
    }
}

void MadEdit::HexModeToTextMode(MadEditMode mode)
{
    if(m_LoadingFile == false)
    {
        long maxtextfilesize;
        wxString oldpath=m_Config->GetPath();
        m_Config->Read(wxT("/MadEdit/MaxTextFileSize"), &maxtextfilesize, 1024*1024*10);//10MB
        m_Config->SetPath(oldpath);

        if(!IsTextFile())
        {
            if(m_Lines->m_Size>=maxtextfilesize)
            {
                wxString size=FormatThousands(wxLongLong(m_Lines->m_Size).ToString());
                if(wxNO==wxMessageBox(wxString::Format(_("Do you want to continue?\nThe file size is %s bytes.\nIt may take long time and large memories to convert to Text/Column Mode."), size.c_str()), _("Hex Mode to Text/Column Mode"), wxYES_NO))
                {
                    return;
                }
            }

            m_DrawingXPos = 0;
            m_TopRow = m_TextTopRow;
            m_EditMode = mode;
            m_RepaintAll = true;

            SetTextFont(m_TextFont->GetFaceName(), m_TextFont->GetPointSize(), true);
            UpdateAppearance();

            ReformatAll();
        }
        else
        {
            m_DrawingXPos = 0;
            m_TopRow = m_TextTopRow;
            m_EditMode = mode;
            m_RepaintAll = true;

            SetTextFont(m_TextFont->GetFaceName(), m_TextFont->GetPointSize(), true);
            UpdateAppearance();

            RefreshHighlighting();
            if(m_DoRecountLineWidth)
            {
                RecountLineWidth(true);
            }
            UpdateCaretByPos(m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);

            AppearCaret();
            UpdateScrollBarPos();

            m_LastCaretXPos = m_CaretPos.xpos;

            if(m_Selection)
            {
                UpdateSelectionPos();
            }
        }

        m_DoRecountLineWidth = false;

        // reset m_ValidPos
        m_ValidPos_iter = m_CaretPos.iter;
        m_ValidPos_lineid = m_CaretPos.lineid;
        m_ValidPos_rowid = m_CaretPos.rowid - m_CaretPos.subrowid;
        m_ValidPos_pos = m_CaretPos.pos - m_CaretPos.linepos;

        DoStatusChanged();
        DoSelectionChanged();

        SetInsertMode(m_InsertMode);
    }
    else
    {
        m_DrawingXPos = 0;
        m_TopRow = m_TextTopRow;
        m_EditMode = mode;
        m_RepaintAll = true;

        UpdateAppearance();
        SetInsertMode(m_InsertMode);
    }
}

void MadEdit::SetEditMode(MadEditMode mode)
{
    if(m_EditMode != mode && !m_SingleLineMode)
    {
        if (IsSplit()) SingleView();
        Unfold(true);
        m_Fields.clear();
        CollapseSelections();
        bool selchange = false;

        switch(mode)
        {
        case emTextMode:
            if(m_EditMode == emColumnMode)
            {
                if(m_CaretPos.extraspaces)
                {
                    m_CaretPos.xpos -= int(m_CaretPos.extraspaces * GetUCharWidth(0x20));
                    m_CaretPos.extraspaces = 0;

                    m_LastCaretXPos = m_CaretPos.xpos;

                    AppearCaret();
                    UpdateScrollBarPos();
                    selchange = true;
                }

                if(m_Selection)
                {
                    if(m_SelectionPos1.extraspaces)
                    {
                        m_SelectionPos1.xpos -= int(m_SelectionPos1.extraspaces * GetUCharWidth(0x20));
                        m_SelectionPos1.extraspaces = 0;
                    }
                    if(m_SelectionPos2.extraspaces)
                    {
                        m_SelectionPos2.xpos -= int(m_SelectionPos2.extraspaces * GetUCharWidth(0x20));
                        m_SelectionPos2.extraspaces = 0;
                    }

                    m_RepaintSelection = true;
                    selchange = true;
                }

                m_EditMode = emTextMode;

                if(selchange == true)
                    DoSelectionChanged();
                DoStatusChanged();

                SetInsertMode(m_InsertMode);
            }
            else                      //HexMode
            {
                HexModeToTextMode(mode);
            }

            break;

        case emColumnMode:
            if(m_EditMode == emTextMode)
            {
                UpdateScrollBarPos();//update m_MaxColumnModeWidth;

                if(m_Selection)
                {
                    if(m_SelectionPos1.xpos < m_SelectionPos2.xpos)
                    {
                        m_SelLeftXPos = m_SelectionPos1.xpos;
                        m_SelRightXPos = m_SelectionPos2.xpos;
                    }
                    else
                    {
                        m_SelLeftXPos = m_SelectionPos2.xpos;
                        m_SelRightXPos = m_SelectionPos1.xpos;
                    }

                    m_RepaintSelection = true;
                    selchange = true;
                }

                m_EditMode = emColumnMode;

                if(selchange == true)
                    DoSelectionChanged();
                DoStatusChanged();

                SetInsertMode(m_InsertMode);
            }
            else                      //HexMode
            {
                HexModeToTextMode(mode);
            }

            break;

        case emHexMode:
            GetSize(&m_OldWidth, &m_OldHeight);

            m_EditMode = emHexMode;
            m_TextTopRow = m_TopRow;
            m_DrawingXPos = 0;

            m_CaretAtHexArea = true;
            m_CaretAtHalfByte = false;

            SetHexFont(m_HexFont->GetFaceName(), m_HexFont->GetPointSize(), true);
            UpdateAppearance();

            m_RepaintAll = true;
            SetCaretType(ctBlock);

            if(m_LoadingFile == false)
            {
                m_TopRow = (m_CaretPos.pos >> 4);
                if(m_TopRow >= (m_VisibleRowCount >> 1))
                {
                    m_TopRow -= (m_VisibleRowCount >> 1);
                    int rows = (m_Lines->m_Size >> 4);

                    if((((int)m_Lines->m_Size) & 0xF) != 0)
                        ++rows;

                    if(rows - m_TopRow < m_CompleteRowCount)
                    {
                        if(rows > m_CompleteRowCount)
                            m_TopRow = rows - m_CompleteRowCount;
                        else
                            m_TopRow = 0;
                    }
                }
                else
                    m_TopRow = 0;

                m_CaretPos.extraspaces = 0;
                if(m_Selection)
                {
                    m_SelectionPos1.extraspaces = 0;
                    m_SelectionPos2.extraspaces = 0;
                }

                AppearCaret();
                UpdateScrollBarPos();

                DoSelectionChanged();
                DoStatusChanged();
            }

            //if(Focused()) ShowCaret();
            break;

        }

        Refresh(false);
    }
}

void MadEdit::SetSingleLineMode(bool mode)
{
    if(m_SingleLineMode != mode)
    {
        if(mode)
        {
            m_StorePropertiesToGlobalConfig = false;
            SetDisplayLineNumber(false);
            SetWordWrapMode(wwmNoWrap);
            SetEditMode(emTextMode);
            SetMarkActiveLine(false);

            m_VScrollBar->Show(false);
            m_HScrollBar->Show(false);
        }

        m_SingleLineMode = mode;

        wxSizeEvent evt;
        OnSize(evt);
    }
}

void MadEdit::SetTabColumns(long value)
{
    if(m_TabColumns != value && value >= 1 && value <= 80)
    {
        m_TabColumns = value;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/TabColumns"), value);
            m_Config->SetPath(oldpath);
        }

        if(m_HasTab)
        {
            UpdateAppearance();
            RecountLineWidth(true);
            UpdateScrollBarPos();
            m_RepaintAll = true;
            Refresh(false);
        }
    }
}

void MadEdit::SetInsertSpacesInsteadOfTab(bool value)
{
    if(value!=m_InsertSpacesInsteadOfTab)
    {
        m_InsertSpacesInsteadOfTab=value;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/InsertSpacesInsteadOfTab"), value);
            m_Config->SetPath(oldpath);
        }
    }
}

void MadEdit::SetWordWrapMode(MadWordWrapMode mode)
{
    if(m_WordWrapMode != mode && !m_SingleLineMode)
    {
        m_WordWrapMode = mode;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/WordWrapMode"), (long)mode);
            m_Config->SetPath(oldpath);
        }

        if(m_EditMode != emHexMode)
        {
            if(mode==wwmWrapByWindow)
                m_DrawingXPos=0;

            UpdateAppearance();
            RecountLineWidth(true);
            UpdateScrollBarPos();

            m_RepaintAll = true;
            Refresh(false);
        }
        else
        {
            m_DoRecountLineWidth = true;
        }
    }
}

void MadEdit::SetDisplayLineNumber(bool value)
{
    if(value!=m_DisplayLineNumber)
    {
        m_DisplayLineNumber=value;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/DisplayLineNumber"), value);
            m_Config->SetPath(oldpath);
        }

        m_RepaintAll=true;
        Refresh(false);
    }
}
void MadEdit::SetShowEndOfLine(bool value)
{
    if(value!=m_ShowEndOfLine)
    {
        m_ShowEndOfLine=value;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/ShowEndOfLine"), value);
            m_Config->SetPath(oldpath);
        }

        m_RepaintAll=true;
        Refresh(false);
    }
}
void MadEdit::SetShowTabChar(bool value)
{
    if(value!=m_ShowTabChar)
    {
        m_ShowTabChar=value;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/ShowTabChar"), value);
            m_Config->SetPath(oldpath);
        }

        if(m_HasTab)
        {
            m_RepaintAll=true;
            Refresh(false);
        }
    }
}
void MadEdit::SetShowSpaceChar(bool value)
{
    if(value!=m_ShowSpaceChar)
    {
        m_ShowSpaceChar=value;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/ShowSpaceChar"), value);
            m_Config->SetPath(oldpath);
        }

        m_RepaintAll=true;
        Refresh(false);
    }
}
void MadEdit::SetMarkActiveLine(bool value)
{
    if(value!=m_MarkActiveLine)
    {
        m_MarkActiveLine=value;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/MarkActiveLine"), value);
            m_Config->SetPath(oldpath);
        }

        m_RepaintAll=true;
        Refresh(false);
    }
}

void MadEdit::SetMarkBracePair(bool value)
{
    if(value!=m_MarkBracePair)
    {
        m_MarkBracePair=value;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/MarkBracePair"), value);
            m_Config->SetPath(oldpath);
        }

        m_RepaintAll=true;
        Refresh(false);
    }
}

void MadEdit::SetMaxColumns(long cols)
{
    if(m_MaxColumns!=cols)
    {
        m_MaxColumns = cols;
        if(m_StorePropertiesToGlobalConfig)
        {
            wxString oldpath=m_Config->GetPath();
            m_Config->Write(wxT("/MadEdit/MaxColumns"), cols);
            m_Config->SetPath(oldpath);
        }

        if(m_WordWrapMode==wwmWrapByColumn)
        {
            if(m_EditMode != emHexMode)
            {
                //UpdateAppearance();
                RecountLineWidth(true);
                UpdateScrollBarPos();
                m_RepaintAll = true;
                Refresh(false);
            }
            else
            {
                m_DoRecountLineWidth = true;
            }
        }

    }
}

void MadEdit::SetInsertMode(bool mode)
{
    m_InsertMode=mode;
    if(mode==true)
    {
        SetCaretType(ctVerticalLine);
    }
    else
    {
        SetCaretType(ctBlock);
    }
    DoStatusChanged();
}


void MadEdit::GetCaretPosition(int &line, int &subrow, wxFileOffset &column)
{
    line = m_CaretPos.lineid;
    subrow=m_CaretPos.subrowid;

    if(m_EditMode==emHexMode)
    {
        column=m_CaretPos.linepos;
    }
    else if(m_FixedWidthMode || GetUCharWidth('W')==GetUCharWidth('i'))//m_TextFontAveCharWidth)
    {
        column=((m_CaretPos.xpos+m_TextFontAveCharWidth-1)/m_TextFontAveCharWidth);
    }
    else
    {
        column=m_CaretRowUCharPos+m_CaretPos.extraspaces;
    }
}

wxFileOffset MadEdit::GetSelectionSize()
{
    if(!m_Selection) return 0;

    if(m_EditMode==emColumnMode)
    {
        return GetColumnSelection(NULL);
    }

    return m_SelectionEnd->pos - m_SelectionBegin->pos;
}

void MadEdit::GetSelectionLineId(int &beginline, int &endline)
{
    if(!m_Selection)
    {
        beginline = endline = -1;
    }
    else
    {
        beginline = m_SelectionBegin->lineid;
        endline = m_SelectionEnd->lineid;
    }
}


void MadEdit::GetSelText(wxString &ws)
{
    if(!m_Selection)
        return;

    if(m_EditMode == emColumnMode)
    {
        GetColumnSelection(&ws);
    }
    else
    {
        wxFileOffset pos = m_SelectionBegin->pos;
        MadUCQueue ucqueue;

        MadLineIterator lit = m_SelectionBegin->iter;
        m_Lines->InitNextUChar(lit, m_SelectionBegin->linepos);
        MadLines::NextUCharFuncPtr NextUChar=m_Lines->NextUChar;
        do
        {
            if(!(m_Lines->*NextUChar)(ucqueue))
            {
                ++lit;
                m_Lines->InitNextUChar(lit, 0);
                (m_Lines->*NextUChar)(ucqueue);
            }

#ifdef __WXMSW__
            ucs4_t uc=ucqueue.back().first;
            if(uc>=0x10000)
            {
                wchar_t wbuf[2];
                m_Encoding->UCS4toUTF16LE_U10000(uc, (wxByte*)wbuf);
                ws<<wbuf[0];
                ws<<wbuf[1];
            }
            else
            {
                ws<<wxChar(uc);
            }
#else
            ws<<wxChar(ucqueue.back().first);
#endif

            pos += ucqueue.back().second;
        }
        while(pos < m_SelectionEnd->pos);
    }
}

void MadEdit::GetText(wxString &ws, bool ignoreBOM)
{
    wxFileOffset pos = 0;
    MadUCQueue ucqueue;

    MadLineIterator lit = m_Lines->m_LineList.begin();

    if(ignoreBOM)                 // if first line has BOM, we will ignore it
    {
        pos = lit->m_RowIndices.front().m_Start;
    }

    if(pos >= m_Lines->m_Size)
        return;

    MadLines::NextUCharFuncPtr NextUChar=m_Lines->NextUChar;
    m_Lines->InitNextUChar(lit, pos);
    do
    {
        if(!(m_Lines->*NextUChar)(ucqueue))
        {
            ++lit;
            m_Lines->InitNextUChar(lit, 0);
            (m_Lines->*NextUChar)(ucqueue);
        }

#ifdef __WXMSW__
        ucs4_t uc=ucqueue.back().first;
        if(uc>=0x10000)
        {
            wchar_t wbuf[2];
            m_Encoding->UCS4toUTF16LE_U10000(uc, (wxByte*)wbuf);
            ws<<wbuf[0];
            ws<<wbuf[1];
        }
        else
        {
            ws<<wxChar(uc);
        }
#else
        ws<<wxChar(ucqueue.back().first);
#endif

        pos += ucqueue.back().second;
    }
    while(pos < m_Lines->m_Size);
}

// Generated views have no editable history, including the initial insertion.
void MadEdit::SetReadOnlyText(const wxString &text)
{
    SetReadOnly(true);
    SetText(text);
    m_UndoBuffer->Clear();
    m_SavePoint = nullptr;
    m_Modified = false;
}

void MadEdit::SetText(const wxString &ws)
{
    MadDocument::Transaction transaction(m_Document);
    MadLineIterator lit;
    size_t size = ws.Len();

    if(m_SingleLineMode)
    {
        const wxChar *wcs = ws.c_str();
        size_t sss = 0;

        while(sss < size && *wcs != 0x0D && *wcs != 0x0A)
        {
            ++sss;
            ++wcs;
        }

        long maxlen = m_MaxLineLength - 100;
        if(m_Lines->m_Size + sss > maxlen)
            sss = maxlen - long (m_Lines->m_Size);

        size = sss;
    }

    MadUndo *undo=NULL;

    if(m_Lines->m_Size)
    {
        if(size == 0)               // delete
        {
            MadDeleteUndoData *dudata = new MadDeleteUndoData;

            dudata->m_Pos = 0;
            dudata->m_Size = m_Lines->m_Size;

            lit = DeleteInsertData(0, dudata->m_Size, &dudata->m_Data, 0, NULL);

            undo = m_UndoBuffer->Add();
            undo->m_Undos.push_back(dudata);
        }
        else                        // overwrite
        {
            MadOverwriteUndoData *oudata = new MadOverwriteUndoData();

            oudata->m_Pos = 0;
            oudata->m_DelSize = m_Lines->m_Size;

            MadBlock blk(m_Lines->m_MemData, -1, 0);

            vector<ucs4_t> ucs;
            TranslateText(ws.c_str(), size, &ucs, true);
            UCStoBlock(&ucs[0], ucs.size(), blk);

            oudata->m_InsSize = blk.m_Size;
            oudata->m_InsData.push_back(blk);

            lit = DeleteInsertData(0, oudata->m_DelSize, &oudata->m_DelData,
                                      oudata->m_InsSize, &oudata->m_InsData);

            undo = m_UndoBuffer->Add();
            undo->m_Undos.push_back(oudata);
        }
    }
    else                          //insert
    {
        if(size == 0)
            return;

        MadBlock blk(m_Lines->m_MemData, -1, 0);

        vector<ucs4_t> ucs;
        TranslateText(ws.c_str(), size, &ucs, true);
        UCStoBlock(&ucs[0], ucs.size(), blk);

        MadInsertUndoData *insud = new MadInsertUndoData;
        insud->m_Pos = 0;
        insud->m_Size = blk.m_Size;
        insud->m_Data.push_back(blk);

        lit = DeleteInsertData(0, 0, NULL, insud->m_Size, &insud->m_Data);

        undo = m_UndoBuffer->Add();
        undo->m_Undos.push_back(insud);
    }

    undo->m_CaretPosBefore=m_CaretPos.pos;

    m_Modified = true;
    m_Selection = false;
    m_RepaintAll = true;
    Refresh(false);

    if(IsTextFile())
    {
        m_Lines->Reformat(lit, lit);

        m_CaretPos.Reset(m_Lines->m_LineList.begin());
        undo->m_CaretPosAfter=m_CaretPos.pos;
        UpdateCaret(m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);

        AppearCaret();
        UpdateScrollBarPos();

        if(m_EditMode == emHexMode)
        {
            if(!m_CaretAtHexArea)
            {
                UpdateTextAreaXPos();
                m_LastTextAreaXPos = m_TextAreaXPos;
            }
        }
    }
    else
    {
        m_CaretPos.pos = 0;
        m_CaretPos.linepos = 0;
        undo->m_CaretPosAfter=0;

        AppearCaret();
        UpdateScrollBarPos();

        if(!m_CaretAtHexArea)
        {
            UpdateTextAreaXPos();
            m_LastTextAreaXPos = m_TextAreaXPos;
        }
    }

    DoStatusChanged();
    DoSelectionChanged();
}

bool MadEdit::GetLine(wxString &ws, int line, size_t maxlen, bool ignoreBOM)
{
    wxFileOffset pos = 0;
    MadUCQueue ucqueue;

    MadLineIterator lit = m_Lines->m_LineList.begin();

    if(line==0) // if first line has BOM, we will ignore it
    {
        if(ignoreBOM) pos = lit->m_RowIndices.front().m_Start;
    }
    else
    {
        if(line >= int(m_Lines->m_LineCount)) return true;

        wxFileOffset base;
        GetLineByLine(lit, base, line);
    }

    if(pos >= m_Lines->m_Size)
        return true;

    if(maxlen==0) maxlen=size_t(-1);

    MadLines::NextUCharFuncPtr NextUChar=m_Lines->NextUChar;
    m_Lines->InitNextUChar(lit, pos);
    do
    {
        if(!(m_Lines->*NextUChar)(ucqueue))
        {
            return true;
        }

        ucs4_t uc=ucqueue.back().first;
        if(uc==0x0D || uc==0x0A)
            return true;

#ifdef __WXMSW__
        if(uc>=0x10000)
        {
            wchar_t wbuf[2];
            m_Encoding->UCS4toUTF16LE_U10000(uc, (wxByte*)wbuf);
            ws<<wbuf[0];
            ws<<wbuf[1];
        }
        else
        {
            ws<<wxChar(uc);
        }
#else
        ws<<wxChar(uc);
#endif
    }
    while(ws.Len() < maxlen);

    if((m_Lines->*NextUChar)(ucqueue)) return false;
    return true;
}

int MadEdit::GetLineByPos(const wxFileOffset &pos)
{
    wxFileOffset p=pos;
    if(p<0) p=0;
    else if(p > m_Lines->m_Size) p=m_Lines->m_Size;

    MadLineIterator lit;
    int rid;
    m_UpdateValidPos=-1;
    int line=GetLineByPos(lit, p, rid);
    m_UpdateValidPos=0;
    return line;
}


void MadEdit::SelectAll()
{
    DropSelections();
    if(m_Lines->m_Size)
    {
        m_SelectionPos1.Reset(m_Lines->m_LineList.begin());
        m_SelectionBegin = &m_SelectionPos1;

        m_SelectionPos2.iter = m_Lines->m_LineList.end();
        --m_SelectionPos2.iter;
        m_SelectionPos2.pos = m_Lines->m_Size;
        m_SelectionPos2.linepos = m_SelectionPos2.iter->m_Size;
        m_SelectionPos2.lineid = int(m_Lines->m_LineCount - 1);
        m_SelectionPos2.rowid = int(m_Lines->m_RowCount - 1);
        m_SelectionPos2.subrowid = int(m_SelectionPos2.iter->RowCount()-1);
        m_SelectionPos2.xpos=0;

        if(m_SelectionPos2.linepos > 0)//update xpos
        {
            MadUCQueue ucharQueue;
            vector<int> widthArray;
            int ucharPos;
            UpdateCaret(m_SelectionPos2, ucharQueue, widthArray ,ucharPos);
        }

        m_SelectionEnd = &m_SelectionPos2;

        if(m_SelectionPos1.pos != m_SelectionPos2.pos)
        {
            m_SelFirstRow = 0;
            m_SelLastRow = int(m_Lines->m_RowCount - 1);

            if(m_EditMode == emColumnMode)
            {
                if(m_SelectionPos1.xpos < m_SelectionPos2.xpos)
                {
                    m_SelLeftXPos = m_SelectionPos1.xpos;
                    m_SelRightXPos = m_SelectionPos2.xpos;
                }
                else
                {
                    m_SelLeftXPos = m_SelectionPos2.xpos;
                    m_SelRightXPos = m_SelectionPos1.xpos;
                }
            }

            m_RepaintSelection = true;
            m_Selection = true;
            Refresh(false);
        }

        DoSelectionChanged();
    }
}

void MadEdit::CutToClipboard()
{
    if (m_Selections) return;
    if(m_Selection)
    {
        CopyToClipboard();
        DeleteSelection(true, NULL, true);
    }
}

void MadEdit::CopyToClipboard()
{
    if(!m_Selection) return;

    if(m_EditMode==emColumnMode)
    {
        wxString ws;
        GetColumnSelection(&ws);
        if(ws.size())
        {
            PutColumnDataToClipboard(ws, m_SelectionEnd->rowid - m_SelectionBegin->rowid + 1);
        }
    }
    else if(m_EditMode==emTextMode || !m_CaretAtHexArea)
    {
        wxString ws;
        MadUCQueue ucqueue;
        MadLines::NextUCharFuncPtr NextUChar=m_Lines->NextUChar;

        wxFileOffset pos = m_SelectionBegin->pos;
        MadLineIterator lit = m_SelectionBegin->iter;
        m_Lines->InitNextUChar(lit, m_SelectionBegin->linepos);
        do
        {
            if(ucqueue.size() || (m_Lines->*NextUChar)(ucqueue))
            {
                ucs4_t &uc=ucqueue.front().first;
                if(uc==0x0D || uc==0x0A)
                {
#ifdef __WXMSW__
                    ws<<wxChar(0x0D);
#endif
                    ws<<wxChar(0x0A);

                    pos += ucqueue.front().second;

                    if(uc==0x0D && (m_Lines->*NextUChar)(ucqueue) &&
                        ucqueue.back().first==0x0A)
                    {
                        pos += ucqueue.back().second;
                    }

                    ucqueue.clear();

                }
#ifdef __WXMSW__
                else if(uc>=0x10000)
                {
                    wchar_t wcbuf[2];
                    m_Encoding->UCS4toUTF16LE_U10000(uc, (wxByte*)wcbuf);
                    ws<<wxChar(wcbuf[0]);
                    ws<<wxChar(wcbuf[1]);
                    pos += ucqueue.front().second;
                    ucqueue.clear();
                }
#endif
                else
                {
                    ws<<wxChar(uc);
                    pos += ucqueue.front().second;
                    ucqueue.clear();
                }

            }
            else
            {
                m_Lines->InitNextUChar(++lit, 0);
            }
        }
        while(pos < m_SelectionEnd->pos);

        PutTextToClipboard(ws);
    }
    else //m_EditMode==emHexMode && m_CaretAtHexArea
    {
        wxFileOffset pos = m_SelectionBegin->pos;
        MadLineIterator lit = m_SelectionBegin->iter;
        wxFileOffset lpos = m_SelectionBegin->linepos;

        std::string data;
        do
        {
            if(lpos < lit->m_Size)
            {
                data += lit->Get(lpos++);
                ++pos;
            }
            else
            {
                ++lit;
                lpos = 0;
            }
        }
        while(pos < m_SelectionEnd->pos);

        PutHexDataToClipboard(data.c_str(), data.size());
    }
}

void MadEdit::PasteFromClipboard()
{
    if(IsReadOnly())
        return;

    if (m_Selections)
    {
        // Clipboard access can pump events. Never apply the result to a
        // changed document, or to selections made while waiting for it.
        const auto version = Document().Version();
        const auto selections = m_Selections;
        vector<ucs4_t> text;
        GetTextFromClipboard(&text);
        if (version == Document().Version() && selections == m_Selections && !text.empty())
            EditSelections(text);
        return;
    }

    if(m_EditMode == emColumnMode)
    {
        vector < ucs4_t > ucs;
        int lines=GetColumnDataFromClipboard(&ucs);

        if(ucs.size())
            InsertColumnString(&ucs[0], ucs.size(), lines, false, false);
    }
    else if(m_EditMode == emHexMode && m_CaretAtHexArea)
    {
        vector < char >cs;
        GetHexDataFromClipboard(&cs);

        if(cs.size())
        {
            InsertHexData((wxByte*)&cs[0], cs.size());
        }
    }
    else //if(m_EditMode == emTextMode || !m_CaretAtHexArea)
    {
        vector < ucs4_t > ucs;
        GetTextFromClipboard(&ucs);

        size_t size = ucs.size();
        if(size)
        {
            bool oldim = m_InsertMode;
            m_InsertMode = true;

            InsertString(&ucs[0], size, false, true, false);

            m_InsertMode = oldim;
        }
    }
}


// Removing the first text of a line can join an earlier CR to an LF.
// Reformat from that CR so layout sees the pair, and keep the position
// cache on the surviving line when the next line is absorbed.
size_t MadEdit::ReformatBatch(MadLineIterator &first, MadLineIterator last)
{
    if (first != m_Lines->m_LineList.begin() && first->FirstUCharIs0x0A(m_Encoding) &&
        std::prev(first)->LastUCharIsNewLine(m_Encoding) == '\r')
    {
        if (m_ValidPos_iter == first)
        {
            --m_ValidPos_iter;
            --m_ValidPos_lineid;
            m_ValidPos_rowid -= m_ValidPos_iter->RowCount();
            m_ValidPos_pos -= m_ValidPos_iter->m_Size;
        }
        --first;
    }
    return m_Lines->Reformat(first, last);
}

// Reformat counts physical lines, including the last line whose incoming
// state changed. Only walk a bounded number of rows before falling back.
void MadEdit::RepaintEditedRows(MadLineIterator first, size_t count, size_t oldRows, size_t oldLines)
{
    if (m_RepaintAll) return;
    if (oldRows != m_Lines->m_RowCount || oldLines != m_Lines->m_LineCount ||
        m_EditMode != emTextMode || m_Selection || first != m_CaretPos.iter ||
        !count || m_VisibleRowCount <= 0 || count >= size_t(m_VisibleRowCount) ||
        HasFolds() || IsSplit())
    {
        m_RepaintAll = true;
        return;
    }

    const int start = m_CaretPos.rowid - m_CaretPos.subrowid;
    int end = start;
    for (; count && first != m_Lines->m_LineList.end(); --count, ++first)
        end += first->RowCount();

    // Several edits can be queued before the next paint event.
    m_SelFirstRow = m_RepaintSelection ? std::min(m_SelFirstRow, start) : start;
    m_SelLastRow = m_RepaintSelection ? std::max(m_SelLastRow, end - 1) : end - 1;
    m_RepaintSelection = true;
}

void MadEdit::Undo()
{
    m_Fields.clear();
    MadDocument::Transaction transaction(m_Document);
    MadUndo *undo = m_UndoBuffer->Undo(!m_RecordCaretMovements);
    if(undo==NULL)
        return;

    if(undo->m_Undos.size()==0) // caret movement undo
    {
        bool oldrcm=m_RecordCaretMovements;
        m_RecordCaretMovements=false;
        SetCaretPosition(undo->m_CaretPosBefore);
        m_RecordCaretMovements=oldrcm;
        return;
    }

    size_t oldrows = m_Lines->m_RowCount;
    size_t oldlines = m_Lines->m_LineCount;

    MadUndoDataRvsIterator it = undo->m_Undos.rbegin();
    MadUndoDataRvsIterator itend = undo->m_Undos.rend();

    MadLineIterator lit, litfirst, litlast;
    int lineid, fid = INT_MAX, lid = -1;

    do
    {
        wxFileOffset &pos = (*it)->m_Pos;
        switch ((*it)->m_Type)
        {
        case udtInsert:
            {
                MadInsertUndoData *iudata = (MadInsertUndoData *) (*it);
                lit = DeleteInsertData(pos, iudata->m_Size, NULL, 0, NULL, &lineid);
            }
            break;
        case udtDelete:
            {
                MadDeleteUndoData *dudata = (MadDeleteUndoData *) (*it);
                lit = DeleteInsertData(pos, 0, NULL, dudata->m_Size, &dudata->m_Data, &lineid);
            }
            break;
        case udtOverwrite:
            {
                MadOverwriteUndoData *oudata = (MadOverwriteUndoData *) (*it);
                lit = DeleteInsertData(pos, oudata->m_InsSize, NULL,
                                            oudata->m_DelSize, &oudata->m_DelData,
                                            &lineid);
                if (!oudata->changes.empty())
                {
                    m_Document.edits.pop_back();
                    for (auto i = oudata->changes.rbegin(); i != oudata->changes.rend(); ++i)
                        m_Document.edits.push_back({i->position, i->inserted, i->removed});
                }
            }
            break;
        }

        if(lineid < fid)
        {
            fid = lineid;
            litfirst = lit;
        }

        if(lineid > lid)
        {
            lid = lineid;
            litlast = lit;
        }
    }
    while(++it != itend);

    if(IsTextFile())
    {
        size_t count = undo->before ? ReformatBatch(litfirst, litlast) :
                                       m_Lines->Reformat(litfirst, litlast);

        m_CaretPos.pos = undo->m_CaretPosBefore;
        UpdateCaretByPos(m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);

        if (undo->before || undo->m_Undos.size() != 1 || undo->m_Undos.front()->m_Type == udtOverwrite)
            m_RepaintAll = true;
        else
            RepaintEditedRows(litfirst, count, oldrows, oldlines);

        AppearCaret();
        UpdateScrollBarPos();

        if(m_EditMode == emHexMode)
        {
            if(!m_CaretAtHexArea)
            {
                UpdateTextAreaXPos();
                m_LastTextAreaXPos = m_TextAreaXPos;
            }
        }

        m_LastCaretXPos = m_CaretPos.xpos;

    }
    else
    {
        m_CaretPos.pos = undo->m_CaretPosBefore;
        m_CaretPos.linepos = m_CaretPos.pos;

        m_RepaintAll = true;
        AppearCaret();
        UpdateScrollBarPos();

        if(!m_CaretAtHexArea)
        {
            UpdateTextAreaXPos();
            m_LastTextAreaXPos = m_TextAreaXPos;
        }
    }

    m_Selection = false;

    bool oldmod=m_Modified;

    if(!m_UnsavedBase && m_UndoBuffer->GetPrevUndo() == m_SavePoint)
        m_Modified = false;
    else
        m_Modified = true;

    if (!undo->before || !SetSelections(*undo->before))
        DoSelectionChanged();
    if(oldmod!=m_Modified) DoStatusChanged();

    Refresh(false);
    Update();   // repaint immediately
}

void MadEdit::Redo()
{
    m_Fields.clear();
    MadDocument::Transaction transaction(m_Document);
    MadUndo *redo = m_UndoBuffer->Redo(!m_RecordCaretMovements);
    if(redo==NULL)
        return;

    if(redo->m_Undos.size()==0) // caret movement redo
    {
        bool oldrcm=m_RecordCaretMovements;
        m_RecordCaretMovements=false;
        SetCaretPosition(redo->m_CaretPosAfter);
        m_RecordCaretMovements=oldrcm;
        return;
    }

    size_t oldrows = m_Lines->m_RowCount;
    size_t oldlines = m_Lines->m_LineCount;

    MadUndoDataIterator it = redo->m_Undos.begin();
    MadUndoDataIterator itend = redo->m_Undos.end();

    MadLineIterator lit, litfirst, litlast;
    int lineid, fid = INT_MAX, lid = -1;

    do
    {
        wxFileOffset & pos = (*it)->m_Pos;
        switch ((*it)->m_Type)
        {
        case udtInsert:
            {
                MadInsertUndoData *iudata = (MadInsertUndoData *) (*it);
                lit = DeleteInsertData(pos, 0, NULL, iudata->m_Size, &iudata->m_Data, &lineid);
            }
            break;
        case udtDelete:
            {
                MadDeleteUndoData *dudata = (MadDeleteUndoData *) (*it);
                lit = DeleteInsertData(pos, dudata->m_Size, NULL, 0, NULL, &lineid);
            }
            break;
        case udtOverwrite:
            {
                MadOverwriteUndoData *oudata = (MadOverwriteUndoData *) (*it);
                lit = DeleteInsertData(pos, oudata->m_DelSize, NULL,
                                            oudata->m_InsSize, &oudata->m_InsData,
                                            &lineid);
                if (!oudata->changes.empty())
                {
                    m_Document.edits.pop_back();
                    m_Document.edits.insert(m_Document.edits.end(), oudata->changes.begin(), oudata->changes.end());
                }
            }
            break;
        }

        if(lineid < fid)
        {
            fid = lineid;
            litfirst = lit;
        }

        if(lineid > lid)
        {
            lid = lineid;
            litlast = lit;
        }
    }
    while(++it != itend);

    if(IsTextFile())
    {
        if (redo->after && redo->m_Undos.size() > 1)
        {
            // Sparse edits run from the end first and may merge that line.
            auto lastPos = redo->after->items.back().Finish();
            int row;
            GetLineByPos(litlast, lastPos, row);
        }
        size_t count = redo->before ? ReformatBatch(litfirst, litlast) :
                                       m_Lines->Reformat(litfirst, litlast);

        m_CaretPos.pos = redo->m_CaretPosAfter;
        UpdateCaretByPos(m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);

        if (redo->before || redo->m_Undos.size() != 1 || redo->m_Undos.front()->m_Type == udtOverwrite)
            m_RepaintAll = true;
        else
            RepaintEditedRows(litfirst, count, oldrows, oldlines);

        AppearCaret();
        UpdateScrollBarPos();

        if(m_EditMode == emHexMode)
        {
            if(!m_CaretAtHexArea)
            {
                UpdateTextAreaXPos();
                m_LastTextAreaXPos = m_TextAreaXPos;
            }
        }

        m_LastCaretXPos = m_CaretPos.xpos;

    }
    else
    {
        m_CaretPos.pos = redo->m_CaretPosAfter;
        m_CaretPos.linepos = m_CaretPos.pos;

        m_RepaintAll = true;
        AppearCaret();
        UpdateScrollBarPos();

        if(!m_CaretAtHexArea)
        {
            UpdateTextAreaXPos();
            m_LastTextAreaXPos = m_TextAreaXPos;
        }
    }

    m_Selection = false;

    bool oldmod=m_Modified;

    if(!m_UnsavedBase && m_UndoBuffer->GetPrevUndo() == m_SavePoint)
        m_Modified = false;
    else
        m_Modified = true;

    if (!redo->after || !SetSelections(*redo->after))
        DoSelectionChanged();
    if(oldmod!=m_Modified) DoStatusChanged();

    Refresh(false);
    Update();   // repaint immediately
}

// Decode each touched line at most once, even for thousands of adjacent hits.
// The BOM and the middle of CRLF are not editable character boundaries.
bool MadEdit::PrepareSelections(MadSelectionSet &selections, MadEditCommand command, bool alignCarets)
{
    auto line = m_Lines->m_LineList.begin();
    wxFileOffset base = 0, cursor = -1, previous = 0;
    MadUCQueue chars;
    for (auto &item : selections.items)
    {
        for (const auto pos : {item.range.begin, item.range.end})
        {
            if (pos > m_Lines->m_Size) return false;
            while ((line->m_NewLineSize || base + line->m_Size < m_Lines->m_Size) &&
                   pos >= base + line->m_Size)
            {
                base += line->m_Size;
                previous = line->m_NewLineSize;
                ++line;
                cursor = -1;
            }
            const auto lineEnd = base + line->m_Size - line->m_NewLineSize;
            if (!alignCarets && pos > lineEnd) return false;
            if (cursor < 0)
            {
                cursor = line->m_RowIndices.front().m_Start;
                m_Lines->InitNextUChar(line, cursor);
            }
            while (base + cursor < std::min(pos, lineEnd))
            {
                chars.clear();
                if (!(m_Lines->*m_Lines->NextUChar)(chars)) return false;
                previous = chars.back().second;
                cursor += previous;
            }
            if (base + cursor != pos)
            {
                if (!alignCarets) return false;
                // Only computed post-edit carets may move to a boundary.
                // This includes a new CRLF, a joined character or an exposed BOM.
                auto aligned = base + cursor;
                if (aligned > pos && cursor > line->m_RowIndices.front().m_Start)
                    aligned -= previous;
                item.range = {aligned, aligned};
                break;
            }
        }
        if (item.range.begin == item.range.end)
        {
            if (command == ecBackSpace)
                item.range.begin -= previous;
            else if (command == ecDelete)
            {
                if (cursor == line->m_Size - line->m_NewLineSize)
                    item.range.end += line->m_NewLineSize;
                else
                {
                    chars.clear();
                    if (!(m_Lines->*m_Lines->NextUChar)(chars)) return false;
                    item.range.end += chars.back().second;
                    m_Lines->InitNextUChar(line, cursor);
                }
            }
        }
    }
    return true;
}

// A native commit is consumed even on failure. Falling through would
// re-deliver the individual characters and could write a partial result.
bool MadEdit::CommitText(const wxString &text)
{
    if (!m_Selections) return false;
    vector<ucs4_t> chars;
    TranslateText(text.c_str(), text.size(), &chars, false);
    if (!chars.empty()) EditSelections(chars);
    return true;
}

bool MadEdit::EncodeText(const vector<ucs4_t> &text, vector<wxByte> &bytes)
{
    // Encode exactly once. UCStoBlock replaces unrepresentable characters
    // with U+XXXX, which would change the user's text without warning.
    for (const auto c : text)
    {
        if (c < 0 || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff)) return false;
        wxByte buffer[4] = {};
        const auto n = (m_Encoding->*m_Encoding->UCS4toMultiByte)(c, buffer);
        if (!n || (GetEncodingType() == etDoubleByte && m_Encoding->DBtoUCS4(buffer) != c) ||
            (GetEncodingType() == etSingleByte && m_Encoding->SBtoUCS4(buffer[0]) != c))
        {
            wxBell();
            return false;
        }
        bytes.insert(bytes.end(), buffer, buffer + n);
    }
    return true;
}

bool MadEdit::EditSelections(const vector<ucs4_t> &text, MadEditCommand command)
{
    if (!m_Selections || IsReadOnly() || m_EditMode != emTextMode) return false;
    const auto before = m_Selections;
    const auto version = Document().Version();
    auto ranges = *before;
    if (!PrepareSelections(ranges, command)) return false;
    if (text.empty() && !ranges.Normalize()) return false;

    vector<wxByte> bytes;
    if (!EncodeText(text, bytes)) return false;

    // Bound expansion of large clipboard contents replicated across hits.
    long limit;
    m_Config->Read("/MadEdit/MaxSizeToLoad", &limit, 20 * 1000 * 1000);
    if (limit > 0 && bytes.size() > size_t(limit) / ranges.items.size())
    {
        wxBell();
        return false;
    }

    vector<wxFileOffset> begins, ends;
    wxFileOffset shift = 0;
    for (auto &item : ranges.items)
    {
        const auto range = item.range;
        if (range.begin != range.end || !bytes.empty())
        {
            begins.push_back(range.begin);
            ends.push_back(range.end);
        }
        shift += wxFileOffset(bytes.size()) - (range.end - range.begin);
        const auto pos = range.end + shift;
        item = {{pos, pos}, false};
    }
    if (begins.empty() || before != m_Selections ||
        version != Document().Version() || IsReadOnly()) return false;
    vector<wxByte *> data(begins.size(), bytes.data());
    vector<wxFileOffset> lengths(begins.size(), bytes.size());

    MadDocument::Transaction transaction(m_Document);
    // As in Replace All, coalesce nearby writes, retaining logical changes
    // for bookmarks, and avoid copying large gaps between distant edits.
    const auto span = ends.back() - begins.front();
    auto *undo = span <= 2 * 1024 * 1024 || (begins.size() >= 40 && span <= 10 * 1024 * 1024)
        ? OverwriteDataSingle(begins, ends, nullptr, &data, lengths)
        : OverwriteDataMultiple(begins, ends, nullptr, &data, lengths);
    undo->before = before;
    // All positions were computed from the validated edits in document
    // order. Align them against the reformatted bytes before saving redo.
    if (!PrepareSelections(ranges, ecNone, true) || !ranges.Normalize())
    {
        Undo();
        return false;
    }
    undo->after = std::make_shared<const MadSelectionSet>(std::move(ranges));
    undo->m_CaretPosAfter = undo->after->items[undo->after->primary].Finish();
    ApplySelections(undo->after);
    return true;
}

bool MadEdit::SetSelections(MadSelectionSet selections)
{
    if (m_EditMode != emTextMode || m_SingleLineMode || !IsTextFile() ||
        !selections.Normalize() || !PrepareSelections(selections)) return false;
    if (selections.items.size() > 1) Unfold(true);
    ApplySelections(std::make_shared<const MadSelectionSet>(std::move(selections)));
    return true;
}

void MadEdit::ApplySelections(MadSelections selections)
{
    const auto active = selections->items[selections->primary];
    const bool record = m_RecordCaretMovements;
    m_RecordCaretMovements = false;
    m_AutoCompleteRightChar = 0;
    m_Selection = false;
    SetCaretPosition(active.Finish(), active.Start(), active.Finish());
    m_RecordCaretMovements = record;
    if (selections->items.size() > 1) m_Selections = std::move(selections);
}

void MadEdit::DropSelections()
{
    if (!m_Selections) return;
    m_Selections.reset();
    m_Selection = false;
    m_SelFirstRow = INT_MAX;
    m_SelLastRow = -1;
    m_RepaintAll = true;
    Refresh(false);
}

void MadEdit::CollapseSelections()
{
    if (!m_Selections) return;
    DropSelections();
    DoSelectionChanged();
}

// Physical row numbers stay in the document. Only the viewport and its
// scrollbar use compact row numbers, so printing and saving see all lines.
void MadEdit::IndexFolds()
{
    int hidden = 0;
    for (auto &fold : m_Folds)
    {
        hidden += fold.end - fold.start;
        fold.hidden = hidden;
    }
}

int MadEdit::VisibleRow(int row) const
{
    auto it = std::upper_bound(m_Folds.begin(), m_Folds.end(), row,
        [](int pos, const Fold &fold) { return pos < fold.end; });
    if (it != m_Folds.end() && row >= it->start) row = it->start - 1;
    return row - (it == m_Folds.begin() ? 0 : std::prev(it)->hidden);
}

int MadEdit::DocumentRow(int visible) const
{
    auto it = std::upper_bound(m_Folds.begin(), m_Folds.end(), visible,
        [](int pos, const Fold &fold) { return pos < fold.end - fold.hidden; });
    return visible + (it == m_Folds.begin() ? 0 : std::prev(it)->hidden);
}

bool MadEdit::FoldBlock()
{
    if (m_EditMode != emTextMode || m_Selections || m_SingleLineMode || !IsTextFile()) return false;
    int header = m_CaretPos.lineid, last = header;
    if (m_Selection)
    {
        GetSelectionLineId(header, last);
        if (last > header && !m_SelectionEnd->linepos) --last;
    }
    if (!m_Selection && g_MainFrame)
        last = std::max(header, g_MainFrame->Folding().EndLine(*this, header));
    if (last == header)
    {
        auto indent = [&](int i) {
            wxString line;
            GetLine(line, i, 4096);
            int n = 0;
            for (auto ch : line)
            {
                if (ch == ' ') ++n;
                else if (ch == '\t') n += GetTabColumns() - n % GetTabColumns();
                else return n;
            }
            return -1;
        };
        const int depth = indent(header);
        if (depth < 0) return false;
        for (int i = header + 1; i < GetLineCount() && i - header <= 10000; ++i)
        {
            const int next = indent(i);
            if (next < 0) continue;
            if (next <= depth) break;
            last = i;
        }
    }
    if (last <= header) return false;
    Fold fold{};
    MadLineIterator it;
    fold.start = GetLineByLine(it, fold.bytes.begin, header + 1);
    fold.eof = last + 1 == GetLineCount();
    if (fold.eof)
    {
        fold.end = int(m_Lines->m_RowCount);
        fold.bytes.end = GetFileSize();
    }
    else fold.end = GetLineByLine(it, fold.bytes.end, last + 1);
    auto pos = LineStart(header);
    SetSelections({{{{pos, pos}, false}}});
    const int top = DocumentRow(m_TopRow);
    // An outer selection supersedes any nested or intersecting folds.
    auto first = std::lower_bound(m_Folds.begin(), m_Folds.end(), fold.start,
        [](const Fold &old, int pos) { return old.end < pos; });
    auto end = std::upper_bound(first, m_Folds.end(), fold.end,
        [](int pos, const Fold &old) { return pos < old.start; });
    auto inserted = m_Folds.insert(m_Folds.erase(first, end), fold);
    if (std::next(inserted) == m_Folds.end())
        inserted->hidden = (inserted == m_Folds.begin() ? 0 : std::prev(inserted)->hidden) + fold.end - fold.start;
    else IndexFolds();
    m_TopRow = VisibleRow(top);
    UpdateScrollBarPos();
    m_RepaintAll = true;
    Refresh(false);
    return true;
}

void MadEdit::Unfold(bool all)
{
    if (m_Folds.empty()) return;
    int top = DocumentRow(m_TopRow);
    if (all) m_Folds.clear();
    else
    {
        auto it = std::upper_bound(m_Folds.begin(), m_Folds.end(), m_CaretPos.rowid,
            [](int pos, const Fold &fold) { return pos < fold.start; });
        m_Folds.erase(it == m_Folds.end() ? std::prev(it) : it);
        IndexFolds();
    }
    m_TopRow = VisibleRow(top);
    UpdateScrollBarPos();
    m_RepaintAll = true;
    Refresh(false);
}

void MadEdit::UpdateFolds(const MadDocumentChange &event)
{
    if (m_Folds.empty()) return;
    if (event.reset) { Unfold(true); return; }
    for (auto &fold : m_Folds)
    {
        for (const auto &edit : event.edits)
        {
            if (edit.position < fold.bytes.end && edit.position + edit.removed >= fold.bytes.begin)
            {
                Unfold(true);
                return;
            }
            if (edit.position < fold.bytes.begin) fold.bytes.Apply(edit);
        }
        auto rowAt = [&](wxFileOffset pos) {
            MadLineIterator it;
            int row;
            GetLineByPos(it, pos, row);
            return row;
        };
        fold.start = rowAt(fold.bytes.begin);
        fold.end = fold.eof ? int(m_Lines->m_RowCount) : rowAt(fold.bytes.end);
        if (fold.start <= 0 || fold.end <= fold.start) { Unfold(true); return; }
    }
    IndexFolds();
    UpdateScrollBarPos();
    m_RepaintAll = true;
    Refresh(false);
}

bool MadEdit::SkipFold(int direction)
{
    if (!HasFolds()) return false;
    int target = DocumentRow(VisibleRow(m_CaretPos.rowid) + direction);
    if (target == m_CaretPos.rowid + direction) return false;
    if (target < 0 || target >= int(m_Lines->m_RowCount)) return true;
    m_CaretPos.rowid = target;
    m_CaretPos.lineid = GetLineByRow(m_CaretPos.iter, m_CaretPos.pos, target);
    m_CaretPos.subrowid = m_CaretPos.rowid - target;
    m_CaretPos.linepos = m_CaretPos.iter->m_RowIndices[m_CaretPos.subrowid].m_Start;
    m_CaretPos.pos += m_CaretPos.linepos;
    UpdateCaretByXPos(m_LastCaretXPos, m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);
    AppearCaret();
    UpdateScrollBarPos();
    return true;
}

void MadEdit::PaintFolded(wxDC &dc, int rows, const wxColor &bg, const MadViewState *other)
{
    const int top = other ? other->top : m_TopRow;
    for (int offset = 0; offset < rows;)
    {
        const int start = DocumentRow(top + offset);
        int count = 1;
        while (offset + count < rows && DocumentRow(top + offset + count) == start + count)
            ++count;
        wxRect rect(0, offset * m_RowHeight, m_ClientWidth, count * m_RowHeight);
        PaintTextLines(&dc, rect, start, count, bg, other);
        offset += count;
        if (DocumentRow(top + offset) > start + count)
        {
            const int y = offset * m_RowHeight - 2;
            dc.SetPen(wxPen(wxColour(82, 142, 204), 2));
            dc.DrawLine(1, y, m_ClientWidth, y);
        }
    }
}

wxString MadEdit::CompletionPrefix(wxFileOffset &from)
{
    from = GetCaretPosition();
    auto wordChar = [](wxUniChar ch) { return ch == '_' || wxIsalnum(ch) || ch.GetValue() >= 128; };
    wxString prefix;
    for (int i = m_CaretRowUCharPos; i > 0 && prefix.size() < 128; --i)
    {
        const auto &unit = m_ActiveRowUChars[i - 1];
        if (!wordChar(wxUniChar(unit.first))) break;
        prefix.Prepend(wxString(wxUniChar(unit.first)));
        from -= unit.second;
    }
    return prefix;
}

std::map<wxString, wxString> MadEdit::Completions(bool snippets, wxFileOffset &from)
{
    from = GetCaretPosition();
    std::map<wxString, wxString> choices;
    if (m_EditMode != emTextMode || m_Selections || m_Selection || IsReadOnly()) return choices;
    const auto prefix = CompletionPrefix(from);
    if (snippets)
    {
        choices = {{"if", "if (${1:condition}) {\n\t${2:body}\n}$0"},
                   {"for", "for (${1:init}; ${2:condition}; ${3:step}) {\n\t${4:body}\n}$0"},
                   {"def", "def ${1:name}(${2:args}):\n\t${3:pass}$0"},
                   {"fn", "function ${1:name}(${2:args}) {\n\t${3:body}\n}$0"}};
        const auto path = m_Config->GetPath();
        auto read = [&](const wxString &group) {
            if (!m_Config->HasGroup(group)) return;
            m_Config->SetPath(group);
            wxString key;
            long index;
            for (bool ok = m_Config->GetFirstEntry(key, index); ok; ok = m_Config->GetNextEntry(key, index))
            {
                wxString value;
                if (m_Config->Read(key, &value) && !value.empty() && value.size() <= 65536)
                    choices[key] = value;
            }
        };
        read("/Snippets");
        const auto previous = MadPreviousSyntax(GetSyntaxTitle());
        if (!previous.empty()) read("/Snippets/" + MadSettings::SyntaxKey(previous));
        read("/Snippets/" + MadSettings::SyntaxKey(GetSyntaxTitle()));
        m_Config->SetPath(path);
        if (!prefix.empty())
        {
            std::map<wxString, wxString> filtered;
            for (const auto &entry : choices)
                if (entry.first.StartsWith(prefix)) filtered.insert(entry);
            if (!filtered.empty()) return filtered;
            from = GetCaretPosition();
        }
        return choices;
    }
    CollectWords(prefix, 256 * 1024, 2000, choices);
    return choices;
}

void MadEdit::CollectWords(const wxString &prefix, size_t budget, int radius,
                           std::map<wxString, wxString> &choices)
{
    auto wordChar = [](wxUniChar ch) { return ch == '_' || wxIsalnum(ch) || ch.GetValue() >= 128; };
    // Inspect a bounded window around the caret, including unsaved edits.
    auto scan = [&](int line) {
        if (line < 0 || line >= GetLineCount() || !budget) return;
        wxString content;
        const bool complete = GetLine(content, line, std::min<size_t>(budget, 16384));
        budget -= std::min(budget, content.size() + 1);
        wxString word;
        auto accept = [&] {
            if (word.size() > prefix.size() && word.size() <= 128 && word.StartsWith(prefix) &&
                choices.size() < 1000)
                choices.emplace(word, word);
            word.clear();
        };
        for (auto ch : content)
            if (wordChar(ch)) word += ch;
            else accept();
        if (complete) accept();
    };
    scan(m_CaretPos.lineid);
    for (int i = 1; i <= radius && budget && choices.size() < 1000; ++i)
    {
        scan(m_CaretPos.lineid - i);
        scan(m_CaretPos.lineid + i);
        if (i > m_CaretPos.lineid && i + m_CaretPos.lineid >= GetLineCount()) break;
    }
}

bool MadEdit::ExpandTemplate(wxFileOffset from, const wxString &pattern, bool snippet)
{
    const auto end = GetCaretPosition();
    MadSelectionSet span{{{{from, end}, false}}};
    if (m_EditMode != emTextMode || IsReadOnly() || m_Selection || m_Selections || m_SingleLineMode ||
        pattern.empty() || pattern.size() > 65536 || !span.Normalize() || !PrepareSelections(span)) return false;
    vector<wxByte> data;
    auto position = [&] { return from + wxFileOffset(data.size()); };
    auto emit = [&](const wxString &value) {
        vector<ucs4_t> chars;
        TranslateText(value.c_str(), value.size(), &chars, false);
        return EncodeText(chars, data);
    };
    std::map<long, MadSelectionSet> fields;
    size_t fieldCount = 0;
    wxFileOffset finish = -1;
    size_t cursor = 0;
    while (cursor < pattern.size())
    {
        const auto dollar = snippet ? pattern.find('$', cursor) : wxString::npos;
        if (dollar == wxString::npos)
        {
            if (!emit(pattern.Mid(cursor))) return false;
            break;
        }
        if (!emit(pattern.Mid(cursor, dollar - cursor))) return false;
        cursor = dollar + 1;
        if (cursor < pattern.size() && pattern[cursor] == '0')
        {
            finish = position();
            ++cursor;
        }
        else if (cursor < pattern.size() && pattern[cursor] == '{')
        {
            const auto close = pattern.find('}', ++cursor);
            if (close == wxString::npos) return false;
            const auto field = pattern.Mid(cursor, close - cursor);
            wxString value;
            if (field == "TM_FILENAME") value = wxFileName(GetFileName()).GetFullName();
            else if (field == "TM_FILENAME_BASE") value = wxFileName(GetFileName()).GetName();
            else if (field == "TM_DIRECTORY") value = wxFileName(GetFileName()).GetPath();
            else if (field == "TM_LINE_NUMBER") value = wxString::Format("%d", m_CaretPos.lineid + 1);
            else if (field == "TM_LANGUAGE") value = GetSyntaxTitle();
            else if (field == "CURRENT_YEAR") value = wxDateTime::Now().Format("%Y");
            else
            {
                long order;
                if (!field.BeforeFirst(':').ToLong(&order) || order <= 0 || ++fieldCount > 256) return false;
                auto &group = fields[order];
                const auto start = position();
                if (group.items.empty())
                {
                    if (!emit(field.AfterFirst(':'))) return false;
                }
                else
                {
                    // A reference repeats the first value in the file encoding.
                    // Only the first occurrence can define a default.
                    if (field.Contains(":")) return false;
                    const auto first = group.items.front().range;
                    const auto length = size_t(first.end - first.begin);
                    if (data.size() + length > 1024 * 1024 || group.items.back().range.end == start) return false;
                    const auto offset = size_t(first.begin - from);
                    const auto old = data.size();
                    data.resize(old + length);
                    std::copy_n(data.begin() + offset, length, data.begin() + old);
                }
                group.items.push_back({{start, position()}, false});
            }
            if (!value.empty() && !emit(value)) return false;
            if (data.size() > 1024 * 1024) return false;
            cursor = close + 1;
        }
        else if (!emit("$")) return false;
    }
    if (data.empty() || data.size() > 1024 * 1024) return false;
    m_Fields.clear();
    vector<wxFileOffset> starts{from}, ends{end}, lengths{wxFileOffset(data.size())};
    vector<wxByte *> parts{data.data()};
    const auto before = CurrentSelections();
    auto *undo = OverwriteDataSingle(starts, ends, nullptr, &parts, lengths);
    for (auto &field : fields) m_Fields.push_back(std::move(field.second));
    if (finish < 0) finish = position();
    m_Fields.push_back({{{{finish, finish}, false}}});
    m_Field = 0;
    undo->before = std::make_shared<const MadSelectionSet>(before);
    undo->after = std::make_shared<const MadSelectionSet>(m_Fields.front());
    if (m_Fields.size() == 1) m_Fields.clear();
    undo->m_CaretPosAfter = undo->after->items.front().Finish();
    if (undo->after->items.size() > 1) Unfold(true);
    ApplySelections(undo->after);
    return true;
}

void MadEdit::UpdateFields(const MadDocumentChange &event)
{
    if (event.reset) m_Fields.clear();
    if (m_Fields.empty()) return;
    for (const auto &change : event.edits)
    {
        auto &active = m_Fields[m_Field].items;
        auto field = std::find_if(active.begin(), active.end(), [&](const auto &item) {
            return change.position >= item.range.begin && change.position + change.removed <= item.range.end;
        });
        if (field == active.end())
        {
            m_Fields.clear();
            return;
        }
        const auto delta = change.inserted - change.removed;
        for (auto &group : m_Fields)
            for (auto &next : group.items)
                if (&next != &*field && next.range.begin >= field->range.end)
                {
                    next.range.begin += delta;
                    next.range.end += delta;
                }
        field->range.end += delta;
    }
}

bool MadEdit::StepField(bool previous)
{
    if (m_Fields.empty()) return false;
    const auto &current = m_Fields[m_Field].items;
    if ((m_Selections ? m_Selections->items.size() : 1) != current.size() ||
        GetCaretPosition() < current.front().range.begin || GetCaretPosition() > current.front().range.end)
    {
        m_Fields.clear();
        return false;
    }
    if (!previous) ++m_Field;
    else if (m_Field) --m_Field;
    auto next = m_Fields[m_Field];
    if (m_Field + 1 == m_Fields.size()) m_Fields.clear();
    return SetSelections(std::move(next));
}

MadSelectionSet MadEdit::CurrentSelections()
{
    if (m_Selections) return *m_Selections;
    auto selection = CaptureView().selection;
    const auto caret = GetCaretPosition();
    return {{selection.value_or(MadDirectedRegion{{caret, caret}, false})}};
}

void MadEdit::RemovePrimary()
{
    if (!m_Selections) return;
    auto set = *m_Selections;
    set.items.erase(set.items.begin() + set.primary);
    set.primary = set.primary ? set.primary - 1 : set.items.size() - 1;
    SetSelections(std::move(set));
}

void MadEdit::SelectOccurrence(bool skip)
{
    if (m_EditMode != emTextMode || !IsTextFile() || m_SingleLineMode) return;
    if (!m_Selection)
    {
        if (!m_Selections) SelectWordFromCaretPos(nullptr, true);
        return;
    }
    if (GetSelectionSize() > 1024 * 1024) return;
    wxString word;
    GetSelText(word);
    if (word.empty()) return;
    auto set = CurrentSelections();
    // Search only the unoccupied gaps, wrapping once at EOF.
    const auto first = LineStart(0);
    for (size_t i = 0; i <= set.items.size(); ++i)
    {
        size_t gap = (set.primary + 1 + i) % (set.items.size() + 1);
        MadCaretPos from{}, to{};
        from.pos = gap ? set.items[gap - 1].range.end : first;
        to.pos = gap == set.items.size() ? GetFileSize() : set.items[gap].range.begin;
        if (to.pos - from.pos < GetSelectionSize()) continue;
        auto locate = [this](MadCaretPos &pos) {
            auto base = pos.pos;
            int row;
            GetLineByPos(pos.iter, base, row);
            pos.linepos = pos.pos - base;
        };
        locate(from);
        locate(to);
        if (Search(from, to, word, false, true, false) != SR_YES) continue;
        if (skip) set.items.erase(set.items.begin() + set.primary);
        set.primary = set.items.size();
        set.items.push_back({{from.pos, to.pos}, false});
        SetSelections(std::move(set));
        return;
    }
}

void MadEdit::SplitLines()
{
    if (m_EditMode != emTextMode || !IsTextFile()) return;
    const auto old = CurrentSelections();
    MadSelectionSet result;
    for (size_t i = 0; i < old.items.size(); ++i)
    {
        const auto item = old.items[i];
        auto start = item.range.begin;
        auto base = start;
        int row;
        MadLineIterator line;
        GetLineByPos(line, base, row);
        if (i == old.primary) result.primary = result.items.size();
        do
        {
            auto end = base + line->m_Size - line->m_NewLineSize;
            result.items.push_back({{start, std::min(end, item.range.end)}, item.reversed});
            if (!line->m_NewLineSize) break;
            start = base += line->m_Size;
            ++line;
        } while (start < item.range.end);
        if (i == old.primary && !item.reversed) result.primary = result.items.size() - 1;
    }
    SetSelections(std::move(result));
}

void MadEdit::EditLines(Lines action)
{
    if (m_EditMode != emTextMode || !IsTextFile() || IsReadOnly() || m_Selections || m_SingleLineMode)
        return;
    int first = m_CaretPos.lineid, last = first;
    if (m_Selection)
    {
        GetSelectionLineId(first, last);
        if (first < last && !m_SelectionEnd->linepos) --last;
    }
    if (action == Lines::Comment)
    {
        if (!HasLineComment()) return;
        bool add = false;
        for (int i = first; i <= last; ++i)
        {
            wxString line;
            GetLine(line, i);
            line.Trim(false);
            if (!line.empty() && !line.StartsWith(m_Syntax->m_LineComment.front())) { add = true; break; }
        }
        CommentUncomment(add);
        return;
    }

    if (action == Lines::Up) --first;
    if (action == Lines::Down || (action == Lines::Join && first == last)) ++last;
    if (first < 0 || last >= GetLineCount()) return;
    const auto start = LineStart(first);
    const auto limit = last + 1 == GetLineCount() ? GetFileSize() : LineStart(last + 1);
    if (limit - start > 16 * 1024 * 1024 || last - first > 100000) { wxBell(); return; }

    // Move raw text between slots. Keep each slot's original delimiter,
    // even if the final line has no terminator or the file uses mixed EOLs.
    using Bytes = vector<wxByte>;
    vector<Bytes> lines, endings;
    MadLineIterator line;
    wxFileOffset base;
    GetLineByLine(line, base, first);
    for (int i = first; i <= last; ++i, ++line)
    {
        const auto begin = line->m_RowIndices.front().m_Start;
        const auto end = line->m_Size - line->m_NewLineSize;
        lines.emplace_back(end - begin);
        if (end > begin) line->Get(begin, lines.back().data(), lines.back().size());
        endings.emplace_back(line->m_NewLineSize);
        if (line->m_NewLineSize) line->Get(end, endings.back().data(), endings.back().size());
    }
    const auto original = CurrentSelections();
    auto target = original;
    auto &selection = target.items.front();
    const int delta = action == Lines::Up ? -1 : action == Lines::Down ? 1 : 0;
    auto destination = [&](wxFileOffset pos) {
        const int i = GetLineByPos(pos);
        auto column = pos - LineStart(i);
        wxFileOffset offset = start;
        for (int k = 0; k < i - first + delta; ++k)
            offset += lines[k].size() + endings[k].size();
        return offset + column;
    };
    if (delta)
    {
        if (delta < 0) std::rotate(lines.begin(), lines.begin() + 1, lines.end());
        else std::rotate(lines.begin(), lines.end() - 1, lines.end());
        selection.range = {destination(selection.range.begin), destination(selection.range.end)};
    }
    Bytes data;
    auto append = [&](const Bytes &part) { data.insert(data.end(), part.begin(), part.end()); };
    Bytes space, tab;
    if (action == Lines::Join && (!EncodeText({' '}, space) || !EncodeText({'\t'}, tab))) return;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        auto &part = lines[i];
        if (action == Lines::Join && i)
        {
            auto offset = part.begin();
            while (offset != part.end())
            {
                if (size_t(part.end() - offset) >= space.size() &&
                         std::equal(space.begin(), space.end(), offset)) offset += space.size();
                else if (size_t(part.end() - offset) >= tab.size() &&
                         std::equal(tab.begin(), tab.end(), offset)) offset += tab.size();
                else break;
            }
            if (offset != part.end() && !data.empty() &&
                (data.size() < space.size() || !std::equal(space.rbegin(), space.rend(), data.rbegin())))
                append(space);
            data.insert(data.end(), offset, part.end());
        }
        else append(part);
        if (action != Lines::Join || i + 1 == lines.size()) append(endings[i]);
    }
    if (action == Lines::Duplicate)
    {
        Bytes duplicate;
        duplicate.swap(data);
        if (endings.back().empty())
        {
            vector<ucs4_t> newline;
            TranslateText(wxT("\n"), 1, &newline, false);
            if (!EncodeText(newline, data)) return;
        }
        const auto shift = limit - start + wxFileOffset(data.size());
        selection.range.begin += shift;
        selection.range.end += shift;
        append(duplicate);
    }
    if (action == Lines::Join)
    {
        auto pos = start + wxFileOffset(lines.front().size());
        selection = {{pos, pos}, false};
    }
    MadDocument::Transaction transaction(m_Document);
    vector<wxFileOffset> starts{action == Lines::Duplicate ? limit : start}, ends{limit}, lengths{wxFileOffset(data.size())};
    vector<wxByte *> parts{data.data()};
    auto *undo = OverwriteDataSingle(starts, ends, nullptr, &parts, lengths);
    if (!PrepareSelections(target))
    {
        auto pos = LineStart(action == Lines::Down ? first + 1 : first);
        target = {{{{pos, pos}, false}}};
    }
    undo->before = std::make_shared<const MadSelectionSet>(original);
    undo->after = std::make_shared<const MadSelectionSet>(std::move(target));
    undo->m_CaretPosAfter = undo->after->items.front().Finish();
    ApplySelections(undo->after);
}

bool MadEdit::ReplaceSelectedText(const wxString &text)
{
    if (!IsSelected() || m_Selections || IsReadOnly() || m_EditMode != emTextMode) return false;
    const auto version = Document().Version();
    const MadRegion range{GetSelectionBeginPos(), GetSelectionEndPos()};
    // Protect malformed input and legacy encodings with ambiguous mappings.
    // Only touch the selected bytes, even if they span several lines.
    wxString original;
    GetSelText(original);
    vector<ucs4_t> chars;
    vector<wxByte> bytes;
    TranslateText(original.c_str(), original.size(), &chars, true);
    if (!EncodeText(chars, bytes) || wxFileOffset(bytes.size()) != range.end - range.begin) return false;
    auto line = m_SelectionBegin->iter;
    auto offset = m_SelectionBegin->linepos;
    vector<wxByte> raw(bytes.size());
    for (size_t pos = 0; pos < raw.size(); ++line)
    {
        if (line == m_Lines->m_LineList.end() || offset > line->m_Size) return false;
        const auto count = std::min(raw.size() - pos, size_t(line->m_Size - offset));
        if (count) line->Get(offset, raw.data() + pos, count);
        pos += count;
        offset = 0;
    }
    if (raw != bytes) return false;
    chars.clear();
    bytes.clear();
    TranslateText(text.c_str(), text.size(), &chars, true);
    if (!EncodeText(chars, bytes) || bytes.empty()) return false;
    return RestoreChange(version, range, {reinterpret_cast<const char *>(bytes.data()), bytes.size()});
}

bool MadEdit::RestoreChange(uint64_t version, MadRegion range, std::string_view original)
{
    if (IsReadOnly() || m_EditMode != emTextMode || !IsTextFile() || version != Document().Version() ||
        range.begin < LineStart(0) || range.end < range.begin || range.end > GetFileSize() ||
        (range.begin == range.end && original.empty())) return false;
    const auto before = CurrentSelections();
    // Restore the original bytes, including mixed line endings. Keep the
    // BOM outside the edited span and create a single undo transaction.
    vector<wxByte> bytes(original.begin(), original.end());
    vector<wxByte *> data{bytes.data()};
    vector<wxFileOffset> starts{range.begin}, ends{range.end}, lengths{wxFileOffset(bytes.size())};
    MadDocument::Transaction transaction(m_Document);
    m_Fields.clear();
    auto *undo = OverwriteDataSingle(starts, ends, nullptr, &data, lengths);
    undo->before = std::make_shared<const MadSelectionSet>(before);
    undo->after = std::make_shared<const MadSelectionSet>(MadSelectionSet{{{{range.begin, range.begin}, false}}});
    undo->m_CaretPosAfter = range.begin;
    ApplySelections(undo->after);
    return true;
}

MadViewState MadEdit::CaptureView()
{
    MadViewState state;
    state.id = Document().Id();
    state.path = GetFileName();
    state.caret.pos = m_CaretPos.pos;
    state.selections = m_Selections;
    if (m_Selection)
        state.selection = MadDirectedRegion{{m_SelectionBegin->pos, m_SelectionEnd->pos},
                                           m_SelectionBegin == &m_SelectionPos2};
    state.top = m_TopRow;
    state.horizontal = m_DrawingXPos;
    return state;
}

void MadEdit::Visit(const MadViewState &target)
{
    if (!target.line && target.caret.pos < 0) return;
    // Never write preview or navigation moves to the undo buffer.
    const bool record = m_RecordCaretMovements;
    m_RecordCaretMovements = false;
    m_Selection = false;
    m_SelFirstRow = INT_MAX;
    m_SelLastRow = -1;
    if (target.line)
    {
        GoToLine(target.line);
        if (target.column > 0 && IsTextFile() && GetEditMode() != emHexMode)
        {
            // Diagnostic columns count decoded characters. Keep byte offsets
            // at character boundaries even in legacy and multibyte files.
            auto line = m_CaretPos.iter;
            auto offset = line->m_RowIndices.front().m_Start;
            m_Lines->InitNextUChar(line, offset);
            MadUCQueue chars;
            for (int i = 1; i < target.column; ++i)
            {
                if (!(m_Lines->*m_Lines->NextUChar)(chars)) break;
                auto ch = chars.back();
                if (ch.first == '\r' || ch.first == '\n') break;
                offset += ch.second;
                chars.clear();
            }
            SetCaretPosition(m_CaretPos.pos - m_CaretPos.linepos + offset);
        }
    }
    else if (!target.selections || !SetSelections(*target.selections))
        SetCaretPosition(target.caret.pos, target.selection ? target.selection->Start() : -1,
                         target.selection ? target.selection->Finish() : -1);
    m_RecordCaretMovements = record;
    if (target.top >= 0)
    {
        m_TopRow = target.top;
        m_DrawingXPos = target.horizontal;
        UpdateScrollBarPos();
        m_RepaintAll = true;
        Refresh(false);
    }
}

void MadEdit::GoToLine(int line)
{
    DropSelections();
    wxFileOffset oldCaretPos=m_CaretPos.pos;

    --line;
    if(line<0) line=0;
    else if(line>= int(m_Lines->m_LineCount)) line=int(m_Lines->m_LineCount-1);

    m_UpdateValidPos = -1;

    m_CaretPos.rowid=GetLineByLine(m_CaretPos.iter, m_CaretPos.pos, line);
    m_CaretPos.lineid=line;
    m_CaretPos.subrowid=0;
    m_CaretPos.linepos=0;
    m_CaretPos.xpos=0;
    m_CaretPos.extraspaces=0;
    m_LastCaretXPos=0;

    m_UpdateValidPos=0;

    UpdateCaret(m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);

    if(m_EditMode==emHexMode)
    {
        AppearHexRow(m_CaretPos.pos);

        m_CaretAtHalfByte=false;

        if(!m_CaretAtHexArea)
        {
            UpdateTextAreaXPos();
        }
    }

    AppearCaret(true);
    UpdateScrollBarPos();

    m_LastTextAreaXPos=m_TextAreaXPos;

    m_RepaintAll=true;
    Refresh(false);

    if(m_RecordCaretMovements && oldCaretPos != m_CaretPos.pos)
    {
        m_UndoBuffer->Add(oldCaretPos, m_CaretPos.pos);
    }

    DoSelectionChanged();

}

void MadEdit::SetCaretPosition(wxFileOffset pos, wxFileOffset selbeg, wxFileOffset selend)
{
    DropSelections();
    wxFileOffset oldCaretPos=m_CaretPos.pos;

    if(pos<0) pos=0;
    else if(pos>m_Lines->m_Size) pos=m_Lines->m_Size;

    m_CaretPos.pos=pos;

    m_UpdateValidPos=-1;
    UpdateCaretByPos(m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);
    m_UpdateValidPos=0;

    AppearCaret(true);
    UpdateScrollBarPos();

    m_LastCaretXPos=m_CaretPos.xpos;

    if(m_EditMode == emHexMode)
    {
        if(!m_CaretAtHexArea)
        {
            UpdateTextAreaXPos();
            m_LastTextAreaXPos = m_TextAreaXPos;
        }
    }

    // update selection pos
    if(selbeg > m_Lines->m_Size) selbeg=m_Lines->m_Size;
    if(selend > m_Lines->m_Size) selend=m_Lines->m_Size;
    if(selbeg>=0 && selend>=0 && selbeg!=selend)
    {
        m_SelectionPos1.pos = selbeg;
        m_SelectionPos2.pos = selend;
        m_Selection=true;
        UpdateSelectionPos();
    }

    m_RepaintAll=true;
    Refresh(false);

    if(m_RecordCaretMovements && oldCaretPos != m_CaretPos.pos)
    {
        m_UndoBuffer->Add(oldCaretPos, m_CaretPos.pos);
    }

    DoSelectionChanged();
}


bool MadEdit::LoadFromFile(const wxString &filename, const wxString &encoding)
{
    MadDocument::Transaction transaction(m_Document);
    wxFileName fn(filename);
    if(MadDirExists(fn.GetPath(wxPATH_GET_VOLUME))==0)
    {
        wxLogError(wxString(_("The Parent Directory of this file does not exist:"))+ wxT("\n\n") + filename);
        return false;
    }

    const auto previous = m_DocumentHighlighting;
    if (filename != m_Lines->m_Name) m_DocumentHighlighting.reset();
    if (!m_Lines->LoadFromFile(filename, encoding))
    {
        m_DocumentHighlighting = previous;
        return false;
    }

    m_Document.reset = true;
    m_UndoBuffer->Clear();
    m_SavePoint = NULL;
    m_Modified = false;
    m_ModificationTime = wxFileModificationTime(filename);
    RememberDisk();
    m_ReadOnly = false; // use IsReadOnly() to check ReadOnly or not

    m_InsertNewLineType=m_NewLineType;

    m_Selection = false;
    m_SelFirstRow=INT_MAX;
    m_SelLastRow=-1;

    m_TopRow = 0;
    m_TextTopRow = 0;
    m_HexTopRow = 0;
    m_DrawingXPos = 0;

    m_ValidPos_iter=m_Lines->m_LineList.begin();
    m_ValidPos_lineid=0;
    m_ValidPos_rowid=0;
    m_ValidPos_pos=0;

    m_CaretPos.Reset(m_ValidPos_iter);

    m_LastCaretXPos = 0;
    m_DoRecountLineWidth = false;

    if(m_EditMode == emHexMode)
    {

    }
    else
    {
        UpdateCaret(m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);
    }

    m_Selection = false;
    m_SelFirstRow=INT_MAX;
    m_SelLastRow=-1;

    m_SelectionPos1 = m_CaretPos;
    m_SelectionPos2 = m_CaretPos;
    m_SelectionBegin = &m_SelectionPos1;
    m_SelectionEnd = &m_SelectionPos2;

    AppearCaret();
    UpdateScrollBarPos();

    m_RepaintAll = true;
    Refresh(false);

    DoSelectionChanged();
    DoStatusChanged();

    return true;
}

// The modification time used for reload prompts changes even when the user
// declines to reload. Keep the original disk contents' checksum separately.
void MadEdit::RememberDisk()
{
    m_Disk = {};
    m_UnsavedBase = false;
    if (m_Lines->m_FileData || GetFileSize() > wxFileOffset(MadSession::MaxBytes) ||
        !wxFileExists(GetFileName())) return;
    boost::crc_32_type crc;
    wxByte buffer[16384];
    for (auto &line : m_Lines->m_LineList)
        for (auto &block : line.m_Blocks)
            for (wxFileOffset pos = 0; pos < block.m_Size; )
            {
                size_t length = std::min<wxFileOffset>(sizeof(buffer), block.m_Size - pos);
                block.Get(pos, buffer, length);
                crc.process_bytes(buffer, length);
                pos += length;
            }
    m_Disk = {std::uint64_t(GetFileSize()), std::uint64_t(m_ModificationTime), crc.checksum(), true};
}

bool MadDiskBaseline::Matches(const wxString &path) const
{
    const auto &disk = *this;
    wxLogNull quiet;
    if (!disk.valid || disk.size > MadSession::MaxBytes || !wxFileExists(path) ||
        std::uint64_t(wxFileModificationTime(path)) != disk.modified) return false;
    wxFile file(path);
    if (!file.IsOpened() || file.Length() != wxFileOffset(disk.size)) return false;
    boost::crc_32_type crc;
    wxByte buffer[16384];
    for (size_t remaining = disk.size; remaining; )
    {
        size_t length = std::min(sizeof(buffer), remaining);
        if (file.Read(buffer, length) != wxFileOffset(length)) return false;
        crc.process_bytes(buffer, length);
        remaining -= length;
    }
    return crc.checksum() == disk.checksum;
}

bool MadEdit::CaptureSessionTab(MadSessionTab &tab, size_t budget)
{
    tab.modified = IsModified();
    tab.mode = GetEditMode();
    tab.newline = m_NewLineType;
    tab.insertNewline = m_InsertNewLineType;
    tab.bom = HasBOM();
    tab.caret = GetCaretPosition();
    tab.disk = m_Disk;
    if (tab.modified || GetFileName().empty())
    {
        // File-backed blocks can change externally during a read.
        if (m_Lines->m_FileData) return false;
        return ReadSnapshot(budget, tab.document) == MadReadResult::Success;
    }
    tab.document = {Document().Id(), Document().Version(), GetFileName(), GetEncodingName(), {}};
    return true;
}

// Called on a fresh empty tab. Install the original bytes directly so mixed
// newlines, binary data and invalid byte sequences never pass through text.
void MadEdit::RestoreDraft(MadSessionTab &tab, bool allowOriginal)
{
    MadDocument::Transaction transaction(m_Document);
    auto &doc = tab.document;
    m_LoadingFile = true;
    SetEncoding(doc.encoding);
    if (!doc.path.empty())
    {
        wxFileName name(doc.path);
        std::unique_ptr<MadSyntax> syntax(MadDetectSyntax(name, doc.bytes.data(),
            int(std::min<size_t>(doc.bytes.size(), 4096)), doc.bytes.size() > 4096));
        if (syntax) SetSyntax(syntax->m_Title);
        if (allowOriginal && tab.disk.Matches(doc.path))
        {
            m_Lines->m_Name = doc.path;
            m_Lines->m_ReadOnly = !wxFile::Access(doc.path, wxFile::write);
            m_Disk = tab.disk;
            m_ModificationTime = time_t(m_Disk.modified);
        }
    }
    if (tab.mode != emHexMode || doc.bytes.empty()) m_Syntax->ActivateScanner(Highlighting());
    m_Document.reset = true;
    auto first = m_Lines->m_LineList.begin();
    if (!doc.bytes.empty())
    {
        auto size = doc.bytes.size();
        first->m_Size = m_Lines->m_Size = size;
        first->m_Blocks[0] = MadBlock(m_Lines->m_MemData, m_Lines->m_MemData->Put(doc.bytes.data(), size), size);
        first->m_RowIndices[1].m_Start = size;
        if (tab.mode == emHexMode)
            m_Lines->m_MaxLineWidth = -1;
        else
            m_Lines->Reformat(first, first);
    }
    m_LoadingFile = false;
    m_Modified = m_UnsavedBase = tab.modified;
    m_NewLineType = MadNewLineType(tab.newline);
    m_InsertNewLineType = MadNewLineType(tab.insertNewline);
    SetEditMode(MadEditMode(tab.mode));
    MadViewState view;
    view.caret.pos = tab.caret;
    Visit(view);
    DoStatusChanged();
}

MadReadResult MadEdit::ReadSnapshot(size_t budget, MadDocumentSnapshot &out)
{
    if (m_Document.depth) return MadReadResult::Editing;
    if (static_cast<std::uint64_t>(GetFileSize()) > budget) return MadReadResult::TooLarge;
    MadDocumentSnapshot copy{m_Document.Id(), m_Document.Version(), GetFileName(), GetEncodingName(), {}};
    copy.bytes.resize(static_cast<size_t>(GetFileSize()));
    size_t offset = 0;
    for (auto &line : m_Lines->m_LineList)
    {
        if (line.m_Size)
            line.Get(0, copy.bytes.data() + offset, static_cast<size_t>(line.m_Size));
        offset += line.m_Size;
    }
    out = std::move(copy);
    return MadReadResult::Success;
}

bool MadEdit::SaveToFile(const wxString &filename)
{
    wxFileName fn(filename);
    if(MadDirExists(fn.GetPath(wxPATH_GET_VOLUME))==0)
    {
        wxLogError(wxString(_("The Parent Directory of this file does not exist:"))+ wxT("\n\n") + filename);
        return false;
    }

    if (m_TrimOnSave != TrimMode::Off)
        TrimLines(m_TrimOnSave == TrimMode::ModifiedLines);

    wxFileOffset tempsize=m_Lines->GetMaxTempSize(filename);
    wxMemorySize memsize=wxGetFreeMemory();

    wxString tempdir;

    if(memsize>=0 && memsize < (tempsize+ 20*1024*1024)) // use disk as tempdata
    {
        wxFileName fn(filename);
        tempdir=fn.GetPath(wxPATH_GET_VOLUME|wxPATH_GET_SEPARATOR);

        // ToDo: test the disk size

    }

    if(m_Lines->SaveToFile(filename, tempdir)==false)
    {
        wxMessageDialog dlg(this, wxString(_("Cannot save this file:")) +wxT("\n\n") + filename,
                            wxT("MadEdit Nova"), wxOK|wxICON_ERROR );
        dlg.ShowModal();

        return false;
    }

    m_EditedRanges = {};
    m_SavePoint = m_UndoBuffer->GetPrevUndo();
    m_Modified=false;
    wxLogNull nolog;
    m_ModificationTime = wxFileModificationTime(filename);
    RememberDisk();
    if (m_OnSaved) m_OnSaved(this);
    m_ReadOnly=false;
    DoStatusChanged();

    return true;
}

int MadEdit::Save(bool ask, const wxString &title, bool saveas) // return YES, NO, CANCEL
{
    int ret=wxID_YES;
    wxString filename=m_Lines->m_Name;
    if(filename.IsEmpty())
    {
        filename=title;
    }

    if(m_Modified && ask) //ask the user to save this file
    {
        wxMessageDialog dlg(this, wxString(_("Do you want to save this file?")) +wxT("\n\n") + filename,
            wxT("MadEdit Nova"), wxYES_NO|wxCANCEL|wxICON_QUESTION );

        ret=dlg.ShowModal();
    }

    if(saveas || (ret==wxID_YES && m_Modified))
    {
        wxString dlgtitle;
        if(saveas)
        {
            dlgtitle=_("Save File As");
        }
        else
        {
            dlgtitle=_("Save File");
        }

        if(saveas || m_Lines->m_Name.IsEmpty())  // choose a file to save
        {
            wxFileDialog dlg(this, dlgtitle, wxEmptyString, filename, wxFileSelectorDefaultWildcardStr,
#if wxCHECK_VERSION(2,8,0)
            wxFD_SAVE|wxFD_OVERWRITE_PROMPT );
#else
            wxSAVE|wxOVERWRITE_PROMPT );
#endif

            dlg.SetReturnCode(wxID_OK);

            ret=dlg.ShowModal();

            if(ret==wxID_OK)
            {
                g_MB2WC_check_dir_filename=true;
                filename=dlg.GetPath();
                g_MB2WC_check_dir_filename=false;
                ret=wxID_YES;
            }
        }

        if(ret==wxID_YES)
        {
            if (!SaveToFile(filename)) return wxID_CANCEL;
        }
    }

    return ret;
}

bool MadEdit::Reload()
{
    if(m_Lines->m_Name.IsEmpty()) return false;

    if(m_Modified)
    {
        wxMessageDialog dlg(this, _("Do you want to discard changes?"), wxT("MadEdit Nova"), wxYES_NO|wxICON_QUESTION );
        if(dlg.ShowModal()!=wxID_YES)
        {
            return false;
        }
    }

    int toprow=m_TopRow;
    wxFileOffset oldCaretPos=m_CaretPos.pos;
    MadEditMode editmode=m_EditMode;

    LoadFromFile(m_Lines->m_Name, m_Lines->m_Encoding->GetName());
    SetEditMode(editmode);
    RestorePosition(oldCaretPos, toprow);
    return true;
}

bool MadEdit::ReloadByModificationTime()
{
    if(m_Lines->m_Name.IsEmpty()) return false;

    wxLogNull nolog;
    time_t modtime=wxFileModificationTime(m_Lines->m_Name);

    if(modtime==0) // the file has been deleted
    {
        m_ModificationTime=0;
        return false;
    }

    if(modtime == m_ModificationTime) return false; // the file doesn't change.

    m_ModificationTime = modtime;

    wxMessageDialog dlg(this,
        wxString(_("This file has been changed by another application."))+ wxT("\n")+
        wxString(_("Do you want to reload it?"))+ wxT("\n\n")+ m_Lines->m_Name,
        wxT("MadEdit Nova"), wxYES_NO|wxICON_QUESTION );
    if(dlg.ShowModal()!=wxID_YES)
    {
        return false;
    }

    // YES, reload it.
    return Reload();
}

void MadEdit::RestorePosition(wxFileOffset pos, int toprow)
{
    if(pos > m_Lines->m_Size) pos=m_Lines->m_Size;

    m_CaretPos.pos=pos;

    m_UpdateValidPos=-1;
    UpdateCaretByPos(m_CaretPos, m_ActiveRowUChars, m_ActiveRowWidths, m_CaretRowUCharPos);
    m_UpdateValidPos=0;

    m_TopRow=toprow;

    AppearCaret();
    UpdateScrollBarPos();

    m_LastCaretXPos=m_CaretPos.xpos;

    if(m_EditMode == emHexMode)
    {
        if(!m_CaretAtHexArea)
        {
            UpdateTextAreaXPos();
            m_LastTextAreaXPos = m_TextAreaXPos;
        }
    }

    m_RepaintAll=true;
    Refresh(false);

    if(m_RecordCaretMovements && 0 != m_CaretPos.pos)
    {
        m_UndoBuffer->Add(0, m_CaretPos.pos);
    }

    DoSelectionChanged();
}


/************** Find/Replace functions ****************/

MadSearchResult MadEdit::FindTextNext(const wxString &text,
                bool bRegex, bool bCaseSensitive, bool bWholeWord,
                wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    MadCaretPos bpos, epos;
    MadUCQueue ucharQueue;
    vector<int> widthArray;
    int tmp;

    if(rangeFrom < 0)
    {
        bpos=m_CaretPos;
    }
    else
    {
        if(rangeFrom > GetFileSize()) rangeFrom = GetFileSize();
        bpos.pos = rangeFrom;
        UpdateCaretByPos(bpos, ucharQueue, widthArray, tmp);
    }

    if(rangeTo < 0)
    {
        epos.iter=m_Lines->m_LineList.end();
        --epos.iter;
        epos.linepos=epos.iter->m_Size;
        epos.pos=m_Lines->m_Size;
    }
    else
    {
        if(rangeTo > GetFileSize()) rangeTo = GetFileSize();
        epos.pos = rangeTo;
        UpdateCaretByPos(epos, ucharQueue, widthArray, tmp);
    }

    MadSearchResult state=Search(bpos, epos, text, bRegex, bCaseSensitive, bWholeWord);
    if(state==SR_YES)
    {
        SetSelection(bpos.pos, epos.pos);
    }

    return state;
}

MadSearchResult MadEdit::FindTextPrevious(const wxString &text,
                bool bRegex, bool bCaseSensitive, bool bWholeWord,
                wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    MadCaretPos bpos, epos;

    if(rangeFrom < 0)
    {
        epos=m_CaretPos;
    }
    else
    {
        MadUCQueue ucharQueue;
        vector<int> widthArray;
        int tmp;
        if(rangeFrom > GetFileSize()) rangeFrom = GetFileSize();
        epos.pos = rangeFrom;
        UpdateCaretByPos(epos, ucharQueue, widthArray, tmp);
    }

    if(rangeTo < 0) rangeTo = 0;
    else if(rangeTo > GetFileSize()) rangeTo = GetFileSize();

    if(epos.pos <= rangeTo) return SR_NO;

    size_t searchsize= 50 * 1024;
    if(searchsize< text.Len()*8) searchsize=text.Len()*8;

    wxFileOffset startpos=epos.pos;

    for(;;)
    {
        startpos -= searchsize;
        if(startpos<rangeTo)
        {
            startpos=rangeTo;
        }
        else
        {
            size_t s=size_t(startpos);
            s=s%4;
            startpos-=s;
        }

        wxFileOffset len=epos.pos-startpos;
        if(epos.linepos >= len)
        {
            bpos.pos=epos.pos-len;
            bpos.iter=epos.iter;
            bpos.linepos=epos.linepos-len;
        }
        else
        {
            bpos.pos=startpos;
            GetLineByPos(bpos.iter, bpos.pos, bpos.rowid);
            bpos.linepos=0;
            startpos=bpos.pos;
        }

        MadCaretPos bpos1=bpos, epos1=epos;
        int state=Search(bpos1, epos1, text, bRegex, bCaseSensitive, bWholeWord);
        if(state==SR_EXPR_ERROR)
        {
            return SR_EXPR_ERROR;
        }

        if(state==SR_YES) // found
        {
            MadLines::NextUCharFuncPtr NextUChar=m_Lines->NextUChar;
            MadUCQueue ucq;

            MadCaretPos bp, ep;
            do
            {
                bp=bpos1;
                ep=epos1;
                if (bpos1.pos >= epos.pos) break; // zero-width match at the end

                // advance one uchar
                m_Lines->InitNextUChar(bpos1.iter, bpos1.linepos);
                if(!(m_Lines->*NextUChar)(ucq))
                {
                    ++bpos1.iter;
                    bpos1.linepos=0;
                    m_Lines->InitNextUChar(bpos1.iter, 0);
                    (m_Lines->*NextUChar)(ucq);
                }
                bpos1.pos+=ucq.back().second;
                bpos1.linepos+=ucq.back().second;

                epos1=epos;
            }
            while(Search(bpos1, epos1, text, bRegex, bCaseSensitive, bWholeWord) == SR_YES);

            SetSelection(bp.pos, ep.pos, true);
            return SR_YES;
        }

        // not found
        if(startpos<=rangeTo) break;

        epos=bpos;
        size_t s=text.Len()*4;

        if(epos.pos+ s > epos1.pos)
        {
            s=text.Len();
            if(epos.pos+ s > epos1.pos)
            {
                s=0;
            }
        }

        if(s!=0)
        {
            epos.pos+=s;
            do
            {
                len=epos.iter->m_Size-epos.linepos;
                if(len>s) len=s;

                if((epos.linepos+=len)==epos.iter->m_Size)
                {
                    epos.linepos=0;
                    epos.iter++;
                }
            }
            while((s-=len) > 0);
        }
    }

    return SR_NO;
}


bool MadEdit::StringToHex(wxString ws, vector<wxByte> &hex)
{
    ws.Trim(false);

    size_t len=ws.Len();
    if(len==0)
        return true;    // it's OK!!!

    wxString errmsg(_("The input string is not a valid Hex-String:"));

    const wxChar *pc=ws.c_str();

    do
    {
        if(len<2)
        {
            wxMessageDialog dlg(NULL, errmsg+wxT("\n\n")+ws,
                            wxT("MadEdit Nova"), wxOK|wxICON_ERROR );
            dlg.ShowModal();
            return false;
        }

        int b0=FromHex(*pc++);
        int b1=FromHex(*pc++);
        len-=2;

        if(b0<0 || b1<0)
        {
            wxMessageDialog dlg(NULL, errmsg+wxT("\n\n")+ws,
                            wxT("MadEdit Nova"), wxOK|wxICON_ERROR );
            dlg.ShowModal();
            return false;
        }

        hex.push_back( (b0<<4) | b1 );

        while(len>0 && ((*pc)==0x20 || (*pc==0x09))) // ignore spaces
        {
            --len;
            ++pc;
        }
    }
    while(len>0);

    return true;
}

MadSearchResult MadEdit::FindHexNext(const wxString &hexstr,
                                     wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    vector<wxByte> hex;
    if(!StringToHex(hexstr, hex))
        return SR_EXPR_ERROR;

    MadCaretPos bpos, epos;

    if(rangeFrom < 0)
    {
        bpos=m_CaretPos;
    }
    else
    {
        if(rangeFrom > GetFileSize()) rangeFrom = GetFileSize();
        bpos.pos = rangeFrom;
        bpos.linepos = rangeFrom;
        GetLineByPos(bpos.iter, bpos.linepos, bpos.rowid);
        bpos.linepos = rangeFrom - bpos.linepos;
    }

    if(rangeTo < 0)
    {
        epos.iter=m_Lines->m_LineList.end();
        --epos.iter;
        epos.linepos=epos.iter->m_Size;
        epos.pos=m_Lines->m_Size;
    }
    else
    {
        if(rangeTo > GetFileSize()) rangeTo = GetFileSize();
        epos.pos = rangeTo;
        epos.linepos = rangeTo;
        GetLineByPos(epos.iter, epos.linepos, epos.rowid);
        epos.linepos = rangeTo - epos.linepos;
    }

    if(SR_YES==SearchHex(bpos, epos, &hex[0], hex.size()))
    {
        SetSelection(bpos.pos, epos.pos);
        return SR_YES;
    }

    return SR_NO;
}

MadSearchResult MadEdit::FindHexPrevious(const wxString &hexstr,
                                         wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    vector<wxByte> hex;
    if(!StringToHex(hexstr, hex))
        return SR_EXPR_ERROR;

    MadCaretPos bpos, epos;

    if(rangeFrom < 0)
    {
        epos=m_CaretPos;
    }
    else
    {
        if(rangeFrom > GetFileSize()) rangeFrom = GetFileSize();
        epos.pos = rangeFrom;
        epos.linepos = rangeFrom;
        GetLineByPos(epos.iter, epos.linepos, epos.rowid);
        epos.linepos = rangeFrom - epos.linepos;
    }

    if(rangeTo < 0) rangeTo = 0;
    else if(rangeTo > GetFileSize()) rangeTo = GetFileSize();

    if(epos.pos <= rangeTo) return SR_NO;

    size_t searchsize= 50 * 1024;
    if(searchsize< hexstr.Len()*8) searchsize=hexstr.Len()*8;

    wxFileOffset startpos=epos.pos;

    for(;;)
    {
        startpos -= searchsize;
        if(startpos<rangeTo)
        {
            startpos=rangeTo;
        }
        else
        {
            size_t s=size_t(startpos);
            s=s%4;
            startpos-=s;
        }

        wxFileOffset len=epos.pos-startpos;
        if(epos.linepos >= len)
        {
            bpos.pos=epos.pos-len;
            bpos.iter=epos.iter;
            bpos.linepos=epos.linepos-len;
        }
        else
        {
            bpos.pos=startpos;
            GetLineByPos(bpos.iter, bpos.pos, bpos.rowid);
            bpos.linepos=0;
            startpos=bpos.pos;
        }

        MadCaretPos bpos1=bpos, epos1=epos;
        if(SR_YES==SearchHex(bpos1, epos1, &hex[0], hex.size())) // found
        {
            MadCaretPos bp, ep;
            do
            {
                bp=bpos1;
                ep=epos1;

                // advance one byte
                if(bpos1.linepos==bpos1.iter->m_Size)
                {
                    ++bpos1.iter;
                    bpos1.linepos=0;
                }
                bpos1.pos++;
                bpos1.linepos++;

                epos1=epos;
            }
            while(SearchHex(bpos1, epos1, &hex[0], hex.size()));

            SetSelection(bp.pos, ep.pos, true);
            return SR_YES;
        }

        // not found
        if(startpos<=rangeTo) break;

        epos=bpos;
        size_t s=hexstr.Len()*4;

        if(epos.pos+ s > epos1.pos)
        {
            s=hexstr.Len();
            if(epos.pos+ s > epos1.pos)
            {
                s=0;
            }
        }

        if(s!=0)
        {
            epos.pos+=s;
            do
            {
                len=epos.iter->m_Size-epos.linepos;
                if(len>s) len=s;

                if((epos.linepos+=len)==epos.iter->m_Size)
                {
                    epos.linepos=0;
                    epos.iter++;
                }
            }
            while((s-=len) > 0);
        }

    }

    return SR_NO;
}

MadReplaceResult MadEdit::ReplaceText(const wxString &expr, const wxString &fmt,
                                      bool bRegex, bool bCaseSensitive, bool bWholeWord,
                                      wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    if (m_Selections) return RR_NREP_NNEXT;
    if(expr.Len()==0)
        return RR_NREP_NNEXT;

    bool selok=false;

    MadCaretPos bpos=*m_SelectionBegin;
    MadCaretPos epos=*m_SelectionEnd;

    if(m_Selection) // test the selection is wanted text
    {
        int state=Search(bpos, epos, expr, bRegex, bCaseSensitive, bWholeWord);

        if(state==SR_EXPR_ERROR)
        {
            return RR_EXPR_ERROR;
        }

        if(state==SR_YES)
        {
            if(bpos.pos==m_SelectionBegin->pos && epos.pos==m_SelectionEnd->pos)
            {
                selok=true;
            }
        }
    }

    if(!selok)  // just find next
    {
        switch(FindTextNext(expr, bRegex, bCaseSensitive, bWholeWord, rangeFrom, rangeTo))
        {
        case SR_EXPR_ERROR: return RR_EXPR_ERROR;
        case SR_YES:        return RR_NREP_NEXT;
        case SR_NO:         return RR_NREP_NNEXT;
        }
    }

    ucs4string out;

    // replace the selected text
    int state=Replace(out, bpos, epos, expr, fmt, bRegex, bCaseSensitive, bWholeWord);

    if(state==SR_EXPR_ERROR)
    {
        return RR_EXPR_ERROR;
    }

    if(out.length()==0)
    {
        DeleteSelection(true, NULL, false);
    }
    else
    {
        InsertString(out.c_str(), out.length(), false, true, false);
    }

    if(SR_NO==FindTextNext(expr, bRegex, bCaseSensitive, bWholeWord, -1, rangeTo))
        return RR_REP_NNEXT;

    return RR_REP_NEXT;
}

MadReplaceResult MadEdit::ReplaceHex(const wxString &expr, const wxString &fmt,
                                     wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    if (m_Selections) return RR_NREP_NNEXT;
    if(expr.Len()==0)
        return RR_NREP_NNEXT;

    bool selok=false;

    vector<wxByte> hex;
    if(!StringToHex(expr, hex)) return RR_EXPR_ERROR;

    vector<wxByte> fmthex;
    if(!StringToHex(fmt, fmthex)) return RR_EXPR_ERROR;


    MadCaretPos bpos=*m_SelectionBegin;
    MadCaretPos epos=*m_SelectionEnd;

    if(m_Selection) // test the selection is wanted text
    {
        int state=SearchHex(bpos, epos, &hex[0], hex.size());

        if(state==SR_EXPR_ERROR)
        {
            return RR_EXPR_ERROR;
        }

        if(state==SR_YES)
        {
            if(bpos.pos==m_SelectionBegin->pos && epos.pos==m_SelectionEnd->pos)
            {
                selok=true;
            }
        }
    }

    if(!selok)  // just find next
    {
        switch(FindHexNext(expr, rangeFrom, rangeTo))
        {
        case SR_EXPR_ERROR: return RR_EXPR_ERROR;
        case SR_YES:        return RR_NREP_NEXT;
        case SR_NO:         return RR_NREP_NNEXT;
        }
    }

    if(fmthex.size()==0)
    {
        DeleteSelection(true, NULL, false);
    }
    else
    {
        InsertHexData(&fmthex[0], fmthex.size());
    }

    if(SR_NO==FindHexNext(expr, -1, rangeTo))
        return RR_REP_NNEXT;

    return RR_REP_NEXT;
}


int MadEdit::ReplaceTextAll(const wxString &expr, const wxString &fmt,
    bool bRegex, bool bCaseSensitive, bool bWholeWord,
    vector<wxFileOffset> *pbegpos, vector<wxFileOffset> *pendpos,
    wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    if (m_Selections) return 0;
    if(expr.Len()==0)
        return 0;

    vector<wxFileOffset> del_bpos;
    vector<wxFileOffset> del_epos;
    vector<const ucs4_t*> ins_ucs;
    vector<wxFileOffset> ins_len;

    list<ucs4string> outs;

    MadCaretPos bpos, epos, endpos;

    if(rangeFrom <= 0)
    {
        bpos.iter=m_Lines->m_LineList.begin();
        bpos.pos=bpos.iter->m_RowIndices[0].m_Start;
        if(m_CaretPos.pos < bpos.pos || m_EditMode==emHexMode)
        {
            bpos.pos=0;
        }
        bpos.linepos=bpos.pos;
    }
    else
    {
        MadUCQueue ucharQueue;
        vector<int> widthArray;
        int tmp;
        if(rangeFrom > GetFileSize()) rangeFrom = GetFileSize();
        bpos.pos = rangeFrom;
        UpdateCaretByPos(bpos, ucharQueue, widthArray, tmp);
    }

    if(rangeTo < 0)
    {
        epos.pos=m_Lines->m_Size;
        epos.iter=m_Lines->m_LineList.end();
        --epos.iter;
        epos.linepos=epos.iter->m_Size;
    }
    else
    {
        MadUCQueue ucharQueue;
        vector<int> widthArray;
        int tmp;
        if(rangeTo > GetFileSize()) rangeTo = GetFileSize();
        epos.pos = rangeTo;
        UpdateCaretByPos(epos, ucharQueue, widthArray, tmp);
    }

    if(bpos.pos >= epos.pos) return 0;

    endpos=epos;
    int multi=0;
    int state;

    while((state=Search(bpos, epos, expr, bRegex, bCaseSensitive, bWholeWord))==SR_YES)
    {
        ucs4string out;
        int state=Replace(out, bpos, epos, expr, fmt, bRegex, bCaseSensitive, bWholeWord);

        if(state==SR_EXPR_ERROR)
        {
            return SR_EXPR_ERROR;
        }

        del_bpos.push_back(bpos.pos);
        del_epos.push_back(epos.pos);

        outs.push_back(out);
        ucs4string &str=outs.back();
        ins_ucs.push_back( str.c_str() );
        ins_len.push_back( str.length() );

        if(bpos.iter!=epos.iter)
            ++multi;

        if (bpos.pos == epos.pos)
        {
            if (bpos.pos >= endpos.pos) break;
            // An empty regex match must consume one decoded character
            // before the next search, without replacing that character.
            if (bpos.linepos == bpos.iter->m_Size)
            {
                ++bpos.iter;
                bpos.linepos = 0;
            }
            MadUCQueue next;
            m_Lines->InitNextUChar(bpos.iter, bpos.linepos);
            if (!(m_Lines->*m_Lines->NextUChar)(next)) break;
            bpos.pos += next.back().second;
            bpos.linepos += next.back().second;
        }
        else bpos=epos;
        epos=endpos;
    }

    if(state==SR_EXPR_ERROR) return SR_EXPR_ERROR;

    int count=int(del_bpos.size());

    if(count>0)
    {
        wxFileOffset size=del_epos.back() - del_bpos.front();
        if((size <= 2*1024*1024) || (multi>=40 && size<= 10*1024*1024))
        {
            OverwriteDataSingle(del_bpos, del_epos, &ins_ucs, NULL, ins_len);
        }
        else
        {
            OverwriteDataMultiple(del_bpos, del_epos, &ins_ucs, NULL, ins_len);
        }

        if(pbegpos!=0 && pendpos!=0)
        {
            pbegpos->resize(count);
            pendpos->resize(count);

            wxFileOffset diff=0, b, e, l;
            for(int i=0; i<count; i++)
            {
                b = del_bpos[i];
                e = del_epos[i];
                l = ins_len[i];
                size = b + diff;
                (*pbegpos)[i] = size;
                (*pendpos)[i] = size + l;
                diff += (l - (e - b));
            }
        }
    }

    return count;
}

int MadEdit::ReplaceHexAll(const wxString &expr, const wxString &fmt,
    vector<wxFileOffset> *pbegpos, vector<wxFileOffset> *pendpos,
    wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    if (m_Selections) return 0;
    if(expr.Len()==0)
        return 0;

    vector<wxByte> hex;
    if(!StringToHex(expr, hex)) return SR_EXPR_ERROR;

    vector<wxByte> fmthex;
    if(!StringToHex(fmt, fmthex)) return SR_EXPR_ERROR;

    vector<wxFileOffset> del_bpos;
    vector<wxFileOffset> del_epos;
    vector<wxByte*> ins_data;
    vector<wxFileOffset> ins_len;

    MadCaretPos bpos, epos, endpos;

    if(rangeFrom <= 0)
    {
        bpos.pos=0;
        bpos.iter=m_Lines->m_LineList.begin();
        bpos.linepos=0;
    }
    else
    {
        if(rangeFrom > GetFileSize()) rangeFrom = GetFileSize();
        bpos.pos = rangeFrom;
        bpos.linepos = rangeFrom;
        GetLineByPos(bpos.iter, bpos.linepos, bpos.rowid);
        bpos.linepos = rangeFrom - bpos.linepos;
    }

    if(rangeTo < 0)
    {
        epos.pos=m_Lines->m_Size;
        epos.iter=m_Lines->m_LineList.end();
        --epos.iter;
        epos.linepos=epos.iter->m_Size;
    }
    else
    {
        if(rangeTo > GetFileSize()) rangeTo = GetFileSize();
        epos.pos = rangeTo;
        epos.linepos = rangeTo;
        GetLineByPos(epos.iter, epos.linepos, epos.rowid);
        epos.linepos = rangeTo - epos.linepos;
    }

    if(bpos.pos >= epos.pos) return 0;

    endpos=epos;
    int multi=0;

    while(SearchHex(bpos, epos, &hex[0], hex.size())==SR_YES)
    {
        del_bpos.push_back(bpos.pos);
        del_epos.push_back(epos.pos);
        ins_data.push_back(&fmthex[0]);
        ins_len.push_back(fmthex.size());

        if(bpos.iter!=epos.iter)
            ++multi;

        bpos=epos;
        epos=endpos;
    }

    int count=int(del_bpos.size());

    if(count>0)
    {
        wxFileOffset size=del_epos.back() - del_bpos.front();
        if(IsTextFile() && ((size <= 2*1024*1024) || (multi>=40 && size<= 10*1024*1024)))
        {
            OverwriteDataSingle(del_bpos, del_epos, NULL, &ins_data, ins_len);
        }
        else
        {
            OverwriteDataMultiple(del_bpos, del_epos, NULL, &ins_data, ins_len);
        }

        if(pbegpos!=0 && pendpos!=0)
        {
            pbegpos->resize(count);
            pendpos->resize(count);

            wxFileOffset diff=0, b, e, l;
            for(int i=0; i<count; i++)
            {
                b = del_bpos[i];
                e = del_epos[i];
                l = ins_len[i];
                size = b + diff;
                (*pbegpos)[i] = size;
                (*pendpos)[i] = size + l;
                diff += (l - (e - b));
            }
        }
    }

    return count;
}

int MadEdit::FindTextAll(const wxString &expr,
                         bool bRegex, bool bCaseSensitive, bool bWholeWord, bool bFirstOnly,
                         vector<wxFileOffset> *pbegpos, vector<wxFileOffset> *pendpos,
                         wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    MadMatchScan scan({expr, bRegex, bCaseSensitive, bWholeWord, rangeFrom, rangeTo});
    int count = 0;
    do
    {
        FindTextAll(scan);
        if (scan.state == MadScanState::Invalid)
        {
            wxMessageBox(_("Invalid regular expression."), _("Search"), wxOK | wxICON_ERROR, this);
            return SR_EXPR_ERROR;
        }
        for (auto range : scan.marks.ranges)
        {
            if (pbegpos) pbegpos->push_back(range.begin);
            if (pendpos) pendpos->push_back(range.end);
            if (++count == INT_MAX || bFirstOnly) return count;
        }
        scan.marks.ranges.clear();
    }
    while (scan.state == MadScanState::Pending);
    return count;
}

int MadEdit::FindHexAll(const wxString &expr, bool bFirstOnly,
                        vector<wxFileOffset> *pbegpos, vector<wxFileOffset> *pendpos,
                        wxFileOffset rangeFrom, wxFileOffset rangeTo)
{
    if(expr.Len()==0)
        return 0;

    vector<wxByte> hex;
    if(!StringToHex(expr, hex)) return SR_EXPR_ERROR;

    MadCaretPos bpos, epos, endpos;

    if(rangeFrom <= 0)
    {
        bpos.pos=0;
        bpos.iter=m_Lines->m_LineList.begin();
        bpos.linepos=0;
    }
    else
    {
        if(rangeFrom > GetFileSize()) rangeFrom = GetFileSize();
        bpos.pos = rangeFrom;
        bpos.linepos = rangeFrom;
        GetLineByPos(bpos.iter, bpos.linepos, bpos.rowid);
        bpos.linepos = rangeFrom - bpos.linepos;
    }

    if(rangeTo < 0)
    {
        epos.pos=m_Lines->m_Size;
        epos.iter=m_Lines->m_LineList.end();
        --epos.iter;
        epos.linepos=epos.iter->m_Size;
    }
    else
    {
        if(rangeTo > GetFileSize()) rangeTo = GetFileSize();
        epos.pos = rangeTo;
        epos.linepos = rangeTo;
        GetLineByPos(epos.iter, epos.linepos, epos.rowid);
        epos.linepos = rangeTo - epos.linepos;
    }

    if(bpos.pos >= epos.pos) return 0;

    endpos=epos;
    int count=0;

    while(SearchHex(bpos, epos, &hex[0], hex.size())==SR_YES)
    {
        if(pbegpos) pbegpos->push_back(bpos.pos);
        if(pendpos) pendpos->push_back(epos.pos);
        ++count;
        if(bFirstOnly) break;

        bpos=epos;
        epos=endpos;
    }

    return count;
}








/******** Printing Functions ********/
void MadEdit::BeginPrint(const wxRect &printRect)
{
    if(InPrinting()) return;

    //SetReadOnly(true);
    // store settings
    m_old_ClientWidth       = m_ClientWidth;
    m_old_ClientHeight      = m_ClientHeight;
    m_old_WordWrapMode      = m_WordWrapMode;
    m_old_Selection         = m_Selection;
    m_old_DisplayLineNumber = m_DisplayLineNumber;
    m_old_ShowEndOfLine     = m_ShowEndOfLine;
    m_old_ShowSpaceChar     = m_ShowSpaceChar;
    m_old_ShowTabChar       = m_ShowTabChar;
    m_old_LeftMarginWidth   = m_LeftMarginWidth;
    m_old_DrawingXPos       = m_DrawingXPos;

    // apply printing settings
    m_PrintRect=printRect;

    // calc page count
    if(m_EditMode!=emHexMode) // Print Text
    {
        m_Printing=-1;
        m_ClientWidth=m_PrintRect.width + m_RightMarginWidth;
        m_ClientHeight=m_PrintRect.height;
        m_WordWrapMode=wwmWrapByWindow;
        m_DrawingXPos=0;

        m_PrintSyntax=false;

        wxString oldpath=m_Config->GetPath();
        m_Config->SetPath(wxT("/MadEdit"));
        m_Config->Read(wxT("PrintSyntax"), &m_PrintSyntax);
        m_Config->Read(wxT("PrintLineNumber"), &m_DisplayLineNumber);
        m_Config->Read(wxT("PrintEndOfLine"), &m_ShowEndOfLine);
        m_Config->Read(wxT("PrintTabChar"), &m_ShowSpaceChar);
        m_Config->Read(wxT("PrintSpaceChar"), &m_ShowTabChar);
        m_Config->SetPath(oldpath);

        m_Syntax->BeginPrint(m_PrintSyntax);
        if(!m_DisplayLineNumber) m_LeftMarginWidth=0;

        ReformatAll();

        m_Selection=false;

        m_RowCountPerPage = m_ClientHeight / m_RowHeight;
        m_PrintPageCount = int(m_Lines->m_RowCount) / m_RowCountPerPage;
        if(m_RowCountPerPage==0)
            ++m_RowCountPerPage;

        if(int(m_Lines->m_RowCount) > (m_PrintPageCount * m_RowCountPerPage))
            ++m_PrintPageCount;
    }
    else // Print Hex
    {
        m_Printing=1;
        m_old_CaretAtHexArea=m_CaretAtHexArea;
        m_CaretAtHexArea=true;

        wxString oldpath=m_Config->GetPath();
        m_Config->SetPath(wxT("/MadEdit"));
        m_Config->Read(wxT("PrintOffsetHeader"), &m_PrintOffsetHeader);
        m_Config->SetPath(oldpath);

        // use a temporary MadEdit to print Hex-Data
        m_PrintHexEdit=new MadEdit(this, -1, wxPoint(-999,-999));
        m_PrintHexEdit->m_StorePropertiesToGlobalConfig = false;

        // set properties of m_PrintHexEdit
        m_PrintHexEdit->m_Printing=1;
        m_PrintHexEdit->SetEncoding(wxT("UTF-32LE"));
        m_PrintHexEdit->SetLineSpacing(100);
        m_PrintHexEdit->SetDisplayLineNumber(false);
        m_PrintHexEdit->SetShowEndOfLine(false);
        m_PrintHexEdit->SetShowSpaceChar(false);
        m_PrintHexEdit->SetShowTabChar(false);

        m_PrintHexEdit->SetFixedWidthMode(true);
        m_PrintHexEdit->SetTextFont(m_HexFont->GetFaceName(), m_HexFont->GetPointSize(), true);
        m_PrintHexEdit->SetWordWrapMode(wwmWrapByColumn);

        m_PrintHexEdit->m_Syntax->BeginPrint(false);

        m_PrintHexEdit->m_LineNumberAreaWidth = 0;
        m_PrintHexEdit->m_LeftMarginWidth = 0;
        m_PrintHexEdit->m_RightMarginWidth = 0;

        // In Hex-Printing mode, every char is only one maxdigit width.
        // calc max columns of one line
        int maxcols=printRect.width / m_PrintHexEdit->m_TextFontMaxDigitWidth;
        if(maxcols==0) maxcols=1;

        const int MaxColumns=76;
        if(MaxColumns <= maxcols)
        {
            m_RowCountPerHexLine=1;
        }
        else
        {
            m_RowCountPerHexLine = MaxColumns / maxcols;
            if(m_RowCountPerHexLine*maxcols < MaxColumns)
                ++m_RowCountPerHexLine;
        }

        m_PrintHexEdit->SetMaxColumns(maxcols);

        // calc m_PrintPageCount
        m_RowCountPerPage = printRect.height / m_RowHeight;
        if(m_RowCountPerPage==0)
            ++m_RowCountPerPage;

        m_HexLineCountPerPage=m_RowCountPerPage/m_RowCountPerHexLine;
        if(m_HexLineCountPerPage==0)
            ++m_HexLineCountPerPage;

        if(m_Lines->m_Size==0) // no data
        {
            m_PrintTotalHexLineCount=0;
            m_PrintPageCount=1;
        }
        else
        {
            m_PrintTotalHexLineCount=m_Lines->m_Size >> 4; // /16
            if((size_t(m_Lines->m_Size) & 0x0F)!=0)
                ++m_PrintTotalHexLineCount;

            switch(m_PrintOffsetHeader)
            {
            case 0: // do not print OffsetHeader
                m_PrintPageCount= m_PrintTotalHexLineCount/m_HexLineCountPerPage;
                if(m_PrintPageCount*m_HexLineCountPerPage < m_PrintTotalHexLineCount)
                    ++m_PrintPageCount;
                break;
            case 1: // print OffsetHeader on first page only
                m_PrintPageCount= (m_PrintTotalHexLineCount+1)/m_HexLineCountPerPage;
                if(m_PrintPageCount*m_HexLineCountPerPage < (m_PrintTotalHexLineCount+1))
                    ++m_PrintPageCount;
                break;
            case 2: // print OffsetHeader on every page
                if(m_RowCountPerPage==1)
                {
                    m_PrintPageCount=m_PrintTotalHexLineCount;
                }
                else
                {
                    m_PrintPageCount= m_PrintTotalHexLineCount/(m_HexLineCountPerPage-1);
                    if(m_PrintPageCount*(m_HexLineCountPerPage-1) < m_PrintTotalHexLineCount)
                        ++m_PrintPageCount;
                }
                break;
            }
        }
    }
}

void MadEdit::EndPrint()
{
    if(!InPrinting()) return;

    // restore settings
    m_ClientWidth= m_old_ClientWidth;
    m_ClientHeight=m_old_ClientHeight;
    m_WordWrapMode=m_old_WordWrapMode;
    m_Selection=m_old_Selection;

    if(TextPrinting())
    {
        m_DisplayLineNumber = m_old_DisplayLineNumber;
        m_ShowEndOfLine     = m_old_ShowEndOfLine;
        m_ShowSpaceChar     = m_old_ShowSpaceChar;
        m_ShowTabChar       = m_old_ShowTabChar;
        m_LeftMarginWidth   = m_old_LeftMarginWidth;
        m_DrawingXPos       = m_old_DrawingXPos;

        m_Syntax->EndPrint();

        ReformatAll();
    }
    else //HexPrinting()
    {
        m_CaretAtHexArea=m_old_CaretAtHexArea;
        delete m_PrintHexEdit;
        m_PrintHexEdit=NULL;
    }

    m_Printing=0;
    m_PrintPageCount=0;

    m_RepaintAll=true;
    Refresh(false);

    //SetReadOnly(false);
}

bool MadEdit::PrintPage(wxDC *dc, int pageNum)
{
    if(!InPrinting() || !(pageNum>=1 && pageNum<=m_PrintPageCount))
        return false;

    if(TextPrinting())
    {
        int rowcount=m_RowCountPerPage;
        if(pageNum*rowcount > int(m_Lines->m_RowCount))
        {
            rowcount -= (pageNum*rowcount - int(m_Lines->m_RowCount));
        }

        int toprow=(pageNum-1)*m_RowCountPerPage;

        MadLineIterator lit;
        wxFileOffset tmppos;
        int rowid=toprow;
        int lineid=GetLineByRow(lit, tmppos, rowid);

        // update m_LineNumberAreaWidth
        if(m_DisplayLineNumber)
        {
            m_LineNumberAreaWidth=CalcLineNumberAreaWidth(lit, lineid, rowid, toprow, rowcount);
        }
        else
        {
            m_LineNumberAreaWidth = 0;
        }

        PaintTextLines(dc, m_PrintRect, toprow, rowcount, *wxWHITE);

        if(m_DisplayLineNumber && !m_PrintSyntax)
        {
            // draw a line between LineNumberArea and Text
            dc->SetPen(*wxThePenList->FindOrCreatePen(*wxBLACK, 1, wxSOLID));
            int x1=m_PrintRect.x+m_LineNumberAreaWidth;
            dc->DrawLine(x1, m_PrintRect.y, x1, m_PrintRect.y+(rowcount*m_RowHeight));
        }
    }
    else //HexPrinting()
    {
        int toprow, rowcount;

        switch(m_PrintOffsetHeader)
        {
        case 0: // do not print OffsetHeader
            toprow = (pageNum-1) * m_HexLineCountPerPage;
            rowcount=m_HexLineCountPerPage;
            if(pageNum==m_PrintPageCount && m_HexLineCountPerPage>1)// last page
            {
                rowcount=m_PrintTotalHexLineCount-toprow;
            }
            break;
        case 1: // print OffsetHeader on first page only
            if(m_HexLineCountPerPage==1)
            {
                toprow=(pageNum-1);
                rowcount=1;
            }
            else
            {
                if(pageNum==1)
                {
                    toprow=0;
                    rowcount=m_HexLineCountPerPage-1;
                }
                else
                {
                    toprow = (pageNum-1) * m_HexLineCountPerPage -1;
                    rowcount=m_HexLineCountPerPage;
                }
                if(pageNum==m_PrintPageCount)
                {
                    rowcount=m_PrintTotalHexLineCount-toprow;
                }
            }
            break;
        case 2: // print OffsetHeader on every page
            if(m_HexLineCountPerPage==1)
            {
                toprow=(pageNum-1);
                rowcount=1;
            }
            else
            {
                rowcount = m_HexLineCountPerPage-1;
                toprow = (pageNum-1) * rowcount;
                if(pageNum==m_PrintPageCount)// last page
                {
                    rowcount=m_PrintTotalHexLineCount-toprow;
                }
            }
            break;
        }

        PrepareHexRowIndex(toprow, rowcount);

        wxString lines;
        if(m_PrintOffsetHeader==2 || (m_PrintOffsetHeader==1&&pageNum==1))
        {
            for(int i=0;i<76;i++)
                lines << wxChar(HexHeader[i]);

            lines << wxT('\n');
        }

        MadLineIterator lit, lineend = m_Lines->m_LineList.end();
        int rn;
        wxFileOffset pos;
        MadUCQueue ucqueue;
        MadLines::NextUCharFuncPtr NextUChar= m_Lines->NextUChar;

        wxFileOffset hexrowpos = size_t(toprow)<<4;
        wxString offset(wxT("12345678"));
        for(int rowidx=0;rowidx<rowcount;rowidx++, hexrowpos+=16)// for every hex-line
        {
            // paint offset
            size_t hex = size_t(hexrowpos);
            for(int i = 7; i >= 0; --i)
            {
                offset[i]=wxChar(ToHex(int(hex & 0x0F)));
                hex >>= 4;
            }
            lines << offset;
            lines << wxT(": ");

            // paint Binary Data
            pos=hexrowpos;
            GetLineByPos(lit, pos, rn);
            pos=hexrowpos-pos;
            int idx = 0;
            for(int i = 0; i < 16; i++)
            {
                if(pos == lit->m_Size)       // to next line
                {
                    if((++lit) == lineend || lit->m_Size == 0)
                    {
                        break;
                    }
                    pos = 0;
                }

                hex = lit->Get(pos++);

                lines << wxChar(ToHex(int(hex >> 4)));
                lines << wxChar(ToHex(int(hex & 0x0F)));
                lines << wxChar(0x20);
                idx+=3;
            }

            if(idx < 16 * 3)
                do
                {
                    lines << wxChar(0x20);
                }
                while(++idx < 16 * 3);

            lines << wxT("| ");

            // paint Text Data
            ucqueue.clear();
            wxFileOffset rowpos = m_HexRowIndex[rowidx];
            if(rowpos>hexrowpos)
            {
                idx=rowpos-hexrowpos;
                if(idx>0)
                {
                    do
                    {
                        lines << wxChar(0x20);  // append space
                    }while(--idx>0);
                }
            }
            pos = rowpos;
            GetLineByPos(lit, pos, rn);
            pos = rowpos - pos;
            const wxFileOffset hexrowpos16=hexrowpos+16;
            m_Lines->InitNextUChar(lit, pos);
            do
            {
                if(!(m_Lines->*NextUChar)(ucqueue))
                {
                    if(++lit == lineend || lit->m_Size == 0)
                    {
                        break;
                    }
                    m_Lines->InitNextUChar(lit, 0);
                    (m_Lines->*NextUChar)(ucqueue);
                }

                MadUCPair &ucp=ucqueue.back();
                rowpos+=ucp.second;
                if(ucp.first<=0x20)
                {
                    lines << wxT('.');
                }
                else
                {
#ifdef __WXMSW__
                    if(ucp.first<0x10000)
                    {
                        lines << wxChar(ucp.first);
                    }
                    else
                    {
                        wchar_t wbuf[2];
                        m_Encoding->UCS4toUTF16LE_U10000(ucp.first, (wxByte*)wbuf);
                        lines << wbuf[0];
                        lines << wbuf[1];
                    }
#else
                    lines << wxChar(ucp.first);
#endif
                }

                idx=ucp.second-1;
                if(idx>0 && rowpos<hexrowpos16)
                {
                    do
                    {
                        lines << wxChar(0x20);  // append space
                    }while(--idx>0);
                }
            }
            while(rowpos<hexrowpos16);

            lines << wxT('\n');
        }

        m_PrintHexEdit->SetText(lines);

        m_PrintHexEdit->m_DrawingXPos=0;

        m_PrintHexEdit->PaintTextLines(dc, m_PrintRect,
            0, int(m_PrintHexEdit->m_Lines->m_RowCount), *wxWHITE);
    }

    return true;
}

wxString FormatThousands(const wxString& s) 
{ 
    /* 
    // example: 
    int mynumber = 12345678; 
    wxString s = wxString::Format("%d", mynumber); // format the integer to string 
    s = FormatThousands(s); // add separators 
    // s now contains "12,345,678" or "12.345.678" according to locale. 
    */

    static wxString thousandssep = wxT(","); 
    static struct lconv *loc = 0; 
    if (!loc) { 
        loc = localeconv(); 
        if (loc && loc->thousands_sep && loc->thousands_sep[0]) 
        {
#if wxUSE_UNICODE
            thousandssep = wxString(loc->thousands_sep, wxConvLibc);
#else
            thousandssep = loc->thousands_sep;
#endif
        }
    } 

    wxString in = s, out; 
    while (in.Length() > 3) { 
            out.Prepend(thousandssep + in.Right(3)); 
            in.RemoveLast(3); 
    } 
    if (!in.IsEmpty()) 
            out.Prepend(in); 
    return out; 
}

bool StrToInt64(wxString str, wxInt64 &i64)
{
    str.Trim(false);
    str.Trim(true);

    int base=10;
    str.MakeLower();
    if(str.Left(2)==wxT("0x")) 
    {
        base=16;
        str=str.Right(str.Len()-2);
    }

    bool ok=false;
    size_t i=0,len=str.Len();
    i64=0;
    while(i<len)
    {
        wxChar c=str[i];
        if(c<='9' && c>='0')
        {
            i64= (i64*base) + (c-'0');
        }
        else if(base==16 && c>='a' && c<='f')
        {
            i64= (i64*16) + (c-'a'+10);
        }
        else
        {
            return false;
        }

        ok=true;
        ++i;
    }

    return ok;
}
