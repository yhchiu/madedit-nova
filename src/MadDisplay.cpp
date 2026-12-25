#include "MadDisplay.h"
#include "MadEditFrame.h"
#include "MadSideBar.h"
#include "MadEdit/MadEdit.h"
#include <wx/dcbuffer.h>
#include <algorithm>
#include <tuple>

extern MadEdit *g_ActiveMadEdit;

namespace
{
class DarkTabs final : public wxAuiSimpleTabArt
{
public:
    DarkTabs()
    {
        SetColour(wxColour("#262F3E"));
        SetActiveColour(wxColour("#435570"));
#if wxCHECK_VERSION(3, 4, 0)
        InitBitmaps();
#endif
    }
    wxAuiTabArt *Clone() override { return new DarkTabs(*this); }
#if wxCHECK_VERSION(3, 4, 0)
    wxColour GetButtonColour(wxAuiButtonId, wxAuiPaneButtonState state) const override
    {
        return wxColour(state == wxAUI_BUTTON_STATE_DISABLED ? "#8896AA" : "#E5EBF4");
    }
#endif
};

MadEdit *TextView()
{
    auto *edit = g_ActiveMadEdit;
    return edit && edit->GetEditMode() != emHexMode && edit->IsTextFile() ? edit : nullptr;
}

wxColour Mix(const wxColour &base, const wxColour &ink, int percent)
{
    auto mix = [=](int a, int b) { return (a * (100 - percent) + b * percent) / 100; };
    return wxColour(mix(base.Red(), ink.Red()), mix(base.Green(), ink.Green()),
                    mix(base.Blue(), ink.Blue()));
}
}

class MadMinimap final : public wxWindow
{
    // Keep the viewport at its proportional position in the strip. For long
    // documents the sample moves with it, so a row always has room for ink.
    struct Strip
    {
        int pitch, rows, count, page, first, thumb;
        Strip(MadEdit &edit, int height)
        {
            rows = std::max(1, edit.VisibleRows());
            page = std::clamp(edit.m_VisibleRowCount, 1, rows);
            pitch = std::clamp(height / page, 1, 2);
            count = std::min({rows, std::max(1, height / pitch), 2048});
            page = std::min(page, count);
            int top = std::clamp(edit.m_TopRow, 0, rows - page);
            thumb = rows > page ? int(int64_t(top) * (count - page) / (rows - page)) : 0;
            first = top - thumb;
        }
    };

    int grab = 0;
    MadDocumentId dragging = 0;
    std::tuple<MadDocumentId, uint64_t, int, int, int, int, int, int, wxColour, wxColour> last;

    void Scroll(int y, int wheel = 0)
    {
        auto *edit = TextView();
        if (!edit || edit->m_LoadingFile || edit->InPrinting() ||
            (dragging && dragging != edit->Document().Id())) return;
        Strip strip(*edit, GetClientSize().y);
        int target;
        if (wheel)
            target = edit->m_TopRow - wheel;
        else if (dragging)
        {
            int travel = std::max(1, (strip.count - strip.page) * strip.pitch);
            int position = std::clamp(y - grab, 0, travel);
            if (y <= 0) position = 0;
            if (y >= GetClientSize().y - 1) position = travel;
            target = int(int64_t(position) * (strip.rows - strip.page) / travel);
        }
        else
            target = strip.first + y / strip.pitch - strip.page / 2;

        edit->m_TopRow = std::clamp(target, 0, strip.rows - strip.page);
        edit->UpdateScrollBarPos();
        edit->m_RepaintAll = true;
        edit->Refresh(false);
        Sync(*edit);
    }

    void Paint(wxPaintEvent &)
    {
        wxAutoBufferedPaintDC dc(this);
        auto *edit = TextView();
        if (!edit || edit->m_LoadingFile || edit->InPrinting()) { dc.Clear(); return; }
        auto *attr = edit->GetSyntax()->DisplayAttributes(aeText);
        const auto size = GetClientSize();
        Strip strip(*edit, size.y);
        wxColour bg = Mix(attr->bgcolor, attr->color, 4);
        wxColour accent(65, 145, 220);
        dc.SetBackground(wxBrush(bg));
        dc.Clear();
        dc.SetPen(wxPen(Mix(bg, accent, 72)));
        dc.SetBrush(wxBrush(Mix(bg, accent, 24)));
        dc.DrawRectangle(0, (edit->m_TopRow - strip.first) * strip.pitch, size.x,
                         std::min(strip.page, strip.rows - edit->m_TopRow) * strip.pitch);
        const int caret = edit->VisibleRow(edit->m_CaretPos.rowid);
        const wxPen ink(Mix(bg, attr->color, 65)), punctuation(Mix(bg, accent, 90));
        // Seek once near the editor's cached top line. Walk only this slice
        // and stop decoding each wrapped row at the edge of the strip.
        MadLineIterator line;
        int base = edit->DocumentRow(strip.first);
        wxFileOffset offset;
        edit->GetLineByRow(line, offset, base);
        auto *lines = edit->m_Lines;
        const int tab = std::max(1, int(edit->GetTabColumns()));
        for (int i = 0; i < strip.count; ++i)
        {
            const int row = edit->DocumentRow(strip.first + i);
            while (row - base >= int(line->RowCount()))
            {
                base += int(line->RowCount());
                ++line;
            }
            const int y = i * strip.pitch;
            if (strip.first + i == caret)
            {
                dc.SetPen(wxPen(accent, 2));
                dc.DrawLine(0, y, size.x, y);
            }
            auto start = line->m_RowIndices[row - base].m_Start;
            auto end = line->m_RowIndices[row - base + 1].m_Start;
            if (start >= end) continue;
            lines->InitNextUChar(line, start);
            MadUCQueue chars;
            for (int x = 0; x < std::min(160, size.x - 8) && start < end; )
            {
                if (!(lines->*lines->NextUChar)(chars)) break;
                const auto [ch, bytes] = chars.back();
                start += bytes;
                if (ch == '\t') { x += tab - x % tab; continue; }
                if (ch > ' ')
                {
                    dc.SetPen(ch < 128 && !wxIsalnum(ch) ? punctuation : ink);
                    dc.DrawPoint(x + 4, y);
                }
                x += ch >= 0x2e80 ? 2 : 1;
            }
        }
    }

public:
    explicit MadMinimap(wxWindow *parent) : wxWindow(parent, wxID_ANY)
    {
        SetName("Minimap");
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetCursor(wxCursor(wxCURSOR_HAND));
        Bind(wxEVT_PAINT, &MadMinimap::Paint, this);
        Bind(wxEVT_SIZE, [this](wxSizeEvent &e) { Refresh(false); e.Skip(); });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent &e) {
            auto *edit = TextView();
            if (!edit || edit->m_LoadingFile || edit->InPrinting()) return;
            edit->SetFocus();
            Strip strip(*edit, GetClientSize().y);
            grab = e.GetY() - strip.thumb * strip.pitch;
            if (grab < 0 || grab >= strip.page * strip.pitch)
            {
                Scroll(e.GetY());
                strip = Strip(*edit, GetClientSize().y);
                grab = e.GetY() - strip.thumb * strip.pitch;
            }
            dragging = edit->Document().Id();
            CaptureMouse();
        });
        Bind(wxEVT_MOTION, [this](wxMouseEvent &e) {
            if (dragging && e.LeftIsDown()) Scroll(e.GetY());
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent &) { CancelDrag(); });
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent &) { dragging = 0; });
        Bind(wxEVT_MOUSEWHEEL, [this](wxMouseEvent &e) {
            if (!e.GetWheelDelta()) return;
            if (int lines = e.GetWheelRotation() * e.GetLinesPerAction() / e.GetWheelDelta())
                Scroll(0, lines);
        });
    }

    void CancelDrag()
    {
        dragging = 0;
        if (HasCapture()) ReleaseMouse();
    }

    void Sync(MadEdit &edit)
    {
        if (edit.m_LoadingFile || edit.InPrinting()) return;
        auto *attr = edit.GetSyntax()->DisplayAttributes(aeText);
        auto state = std::make_tuple(edit.Document().Id(), edit.Document().Version(),
            edit.m_TopRow, edit.m_VisibleRowCount, edit.VisibleRows(),
            edit.m_CaretPos.rowid, edit.m_ClientWidth, int(edit.GetTabColumns()), attr->color, attr->bgcolor);
        if (state != last)
        {
            last = state;
            Refresh(false);
        }
    }
};

MadDisplay::MadDisplay(MadEditFrame &owner) : frame(owner), minimap(new MadMinimap(&frame))
{
    enabled = frame.m_Config->ReadBool("/MadEdit/Minimap", false);
    int width = frame.FromDIP(112);
    frame.m_AuiManager.AddPane(minimap, wxAuiPaneInfo().Name("minimap").Right().Hide()
        .CaptionVisible(false).PaneBorder(false).Floatable(false).Movable(false)
        .Resizable(false).BestSize(width, 200).MinSize(width, 1));
    minimap->Hide();
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        enabled = !enabled;
        frame.m_Config->Write("/MadEdit/Minimap", enabled);
        SyncMinimap();
    }, menuMinimap);
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &e) {
        e.Check(enabled);
        e.Enable(!focused);
    }, menuMinimap);
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) { SyncMinimap(); });
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        bool dark = !MadSyntax::DarkTheme();
        frame.m_Config->Write("/MadEdit/DarkTheme", dark);
        NativeTheme(dark);
        ApplyTheme(dark);
    }, menuDarkTheme);
    frame.Bind(wxEVT_UPDATE_UI, [](wxUpdateUIEvent &e) { e.Check(MadSyntax::DarkTheme()); }, menuDarkTheme);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        if (focused) FocusMode(false);
        else FullScreen(!frame.IsFullScreen());
    }, menuFullScreen);
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &e) {
        e.Check(frame.IsFullScreen());
    }, menuFullScreen);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        FocusMode(!focused);
    }, menuFocusMode);
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &e) {
        e.Check(focused);
        e.Enable(focused || g_ActiveMadEdit);
    }, menuFocusMode);
    if (frame.m_Config->ReadBool("/MadEdit/DarkTheme", false)) ApplyTheme(true);
    SyncMinimap();
}

void MadDisplay::NativeTheme(bool dark)
{
#if wxCHECK_VERSION(3, 4, 0)
    wxTheApp->SetAppearance(dark ? wxApp::Appearance::Dark : wxApp::Appearance::System);
#else
    wxUnusedVar(dark);
#endif
}

void MadDisplay::PanelColours(wxWindow &window)
{
    bool dark = MadSyntax::DarkTheme();
    window.SetBackgroundColour(dark ? wxColour("#242E3C") : wxNullColour);
    window.SetForegroundColour(dark ? wxColour("#DCE3EE") : wxNullColour);
}

void MadDisplay::ApplyTheme(bool dark)
{
    MadSyntax::SetDarkTheme(dark);
    auto *book = wxDynamicCast(frame.FindWindow(MadEditFrame::ID_NOTEBOOK), wxAuiNotebook);
    auto *dock = new wxAuiDefaultDockArt;
    if (dark)
    {
        book->SetArtProvider(new DarkTabs);
        frame.m_InfoNotebook->SetArtProvider(new DarkTabs);
        for (int region : {wxAUI_DOCKART_BACKGROUND_COLOUR, wxAUI_DOCKART_BORDER_COLOUR,
                           wxAUI_DOCKART_SASH_COLOUR, wxAUI_DOCKART_INACTIVE_CAPTION_COLOUR,
                           wxAUI_DOCKART_INACTIVE_CAPTION_GRADIENT_COLOUR})
            dock->SetColour(region, wxColour("#262F3E"));
        dock->SetColour(wxAUI_DOCKART_ACTIVE_CAPTION_COLOUR, wxColour("#435570"));
        dock->SetColour(wxAUI_DOCKART_ACTIVE_CAPTION_GRADIENT_COLOUR, wxColour("#33435B"));
        dock->SetColour(wxAUI_DOCKART_ACTIVE_CAPTION_TEXT_COLOUR, wxColour("#F4F7FA"));
        dock->SetColour(wxAUI_DOCKART_INACTIVE_CAPTION_TEXT_COLOUR, wxColour("#C5D3E5"));
    }
    else
    {
        book->SetArtProvider(new wxAuiSimpleTabArt);
        frame.m_InfoNotebook->SetArtProvider(new wxAuiDefaultTabArt);
    }
    frame.m_AuiManager.SetArtProvider(dock);
    for (auto *window : std::initializer_list<wxWindow *>{
            &frame, frame.GetToolBar(), frame.GetStatusBar(), frame.SideBar(),
            frame.SideBar()->FindWindow("WorkspaceTree"), frame.SideBar()->FindWindow("WorkspacePreview"),
            frame.m_FindInFilesResults})
    {
        PanelColours(*window);
        window->Refresh();
    }
    frame.SideBar()->RefreshColours();
    for (int i = 0; i < frame.OpenedFileCount(); ++i)
    {
        auto *edit = frame.EditorAt(i);
        if (focused) edit->GetParent()->Layout();
        edit->Refresh(false);
    }
    frame.m_AuiManager.Update();
    minimap->Refresh(false);
}

void MadDisplay::SyncMinimap()
{
    const bool visible = enabled && !focused;
    if (visible && !timer.IsRunning()) timer.Start(80);
    if (!visible) timer.Stop();
    auto *edit = visible ? TextView() : nullptr;
    auto &pane = frame.m_AuiManager.GetPane(minimap);
    if (pane.IsShown() != bool(edit))
    {
        minimap->CancelDrag();
        pane.Show(edit != nullptr);
        frame.m_AuiManager.Update();
    }
    if (edit) minimap->Sync(*edit);
}

bool MadDisplay::FullScreen(bool show)
{
    if (frame.IsFullScreen() == show) return true;
    if (show)
    {
        windowed = frame.GetRect();
        maximized = frame.IsMaximized();
    }
    return frame.ShowFullScreen(show, wxFULLSCREEN_NOBORDER | wxFULLSCREEN_NOCAPTION);
}

void MadDisplay::FocusMode(bool show)
{
    if (show == focused) return;
    auto &manager = frame.m_AuiManager;
    auto *book = wxDynamicCast(frame.FindWindow(MadEditFrame::ID_NOTEBOOK), wxAuiNotebook);
    if (show)
    {
        if (!g_ActiveMadEdit) return;
        previous = {frame.IsFullScreen(), frame.GetMenuBar()->IsShown(),
                    frame.GetToolBar()->IsShown(), frame.GetStatusBar()->IsShown(),
                    manager.GetPane(frame.SideBar()).IsShown(),
                    manager.GetPane(frame.m_InfoNotebook).IsShown()};
        if (!FullScreen(true)) return;
    }
    focused = show;
    // Keep the menu attached to wxFrame so keyboard accelerators and palette
    // command availability still work while its native bar is hidden.
#ifdef __WXMSW__
    ::SetMenu((HWND)frame.GetHandle(), show ? nullptr : (HMENU)frame.GetMenuBar()->GetHMenu());
#elif !defined(__WXOSX__)
    frame.GetMenuBar()->Show(!show && previous.menu);
#endif
    frame.GetToolBar()->Show(!show && previous.toolbar);
    frame.GetStatusBar()->Show(!show && previous.status);
    book->SetTabCtrlHeight(show ? 0 : -1);
    manager.GetPane(frame.SideBar()).Show(!show && previous.sidebar);
    manager.GetPane(frame.m_InfoNotebook).Show(!show && previous.results);
    SyncMinimap();
    if (!show && !previous.fullscreen) FullScreen(false);
    frame.SendSizeEvent();
    manager.Update();
    for (size_t i = 0; i < book->GetPageCount(); ++i) book->GetPage(i)->Layout();
    if (g_ActiveMadEdit) g_ActiveMadEdit->SetFocus();
    else book->SetFocus();
}

void MadDisplay::Stop()
{
    timer.Stop();
    minimap->CancelDrag();
    // The window manager may restore the old rectangle asynchronously.
    // Save the original geometry even if the frame closes in full screen.
    if (!frame.IsFullScreen() || windowed.IsEmpty())
    {
        windowed = frame.GetRect();
        maximized = frame.IsMaximized();
    }
    auto *config = frame.m_Config;
#ifdef __WXMSW__
    config->Write("/MadEdit/WindowMaximize", maximized);
#endif
    config->Write("/MadEdit/WindowLeft", windowed.x);
    config->Write("/MadEdit/WindowTop", windowed.y);
    config->Write("/MadEdit/WindowWidth", windowed.width);
    config->Write("/MadEdit/WindowHeight", windowed.height);
}
