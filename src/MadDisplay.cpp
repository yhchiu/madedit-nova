#include "MadDisplay.h"
#include "MadEditFrame.h"
#include "MadSideBar.h"
#include "MadEdit/MadEdit.h"
#include <wx/dcbuffer.h>
#include <algorithm>
#include <map>
#include <vector>
#include <tuple>

extern MadEdit *g_ActiveMadEdit;

namespace
{
class DarkTabs final : public wxAuiSimpleTabArt
{
public:
    DarkTabs()
    {
        SetColour(wxColour(MadSyntax::HighContrast() ? "#000000" : "#262F3E"));
        SetActiveColour(wxColour(MadSyntax::HighContrast() ? "#175C98" : "#435570"));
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

    // Absolute, unfolded row IDs let adjacent slices reuse the same ink.
    // Store only visible spans, never a bitmap or a copy of the document.
    struct Span { int x, end; wxColour ink; };
    struct Sample { bool plain = false; std::vector<Span> spans; };
    std::map<int, Sample> samples;
    std::tuple<MadDocumentId, wxString, wxString, int, int, int, int, int, int> key;
    uint64_t revision = 0;
    int resume = 0;

    static bool Allowed(MadEdit &edit)
    {
        if (!g_MainFrame) return false;
        const auto &options = g_MainFrame->Performance();
        return options.Enabled(MadFeature::ColourMinimap) &&
               options.AllowsText(edit.GetFileSize(), edit.IsTextFile(),
                                  edit.GetEditMode() == emHexMode, 2 * 1024 * 1024);
    }

    static void Decode(MadEdit &edit, MadLineIterator line, int subrow, Sample &sample)
    {
        // The editor tokenizer starts with the stored multiline state.
        // Bound the cost of seeking through preceding wraps of a long line.
        if (line->m_Size > 512) { sample.plain = true; return; }
        auto *syntax = edit.GetSyntax();
        syntax->InitNextWord2(line, 0);
        const int tab = std::max(1, int(edit.GetTabColumns()));
        for (int part = 0; part <= subrow; ++part)
        {
            int x = 0;
            do
            {
                int width;
                int length = syntax->NextWord(width);
                if (!length) return;
                if (part != subrow) continue;
                for (int j = 0; j < length && x < 160; ++j)
                {
                    const auto ch = edit.m_WordBuffer[j];
                    if (ch == '\t') { x += tab - x % tab; continue; }
                    if (ch > ' ')
                    {
                        auto &spans = sample.spans;
                        if (!spans.empty() && spans.back().end == x && spans.back().ink == syntax->nw_Color)
                            ++spans.back().end;
                        else spans.push_back({x, x + 1, syntax->nw_Color});
                    }
                    x += ch >= 0x2e80 ? 2 : 1;
                }
            } while (syntax->nw_LineWidth && x < 160);
        }
    }

    void ColourSection(MadEdit &edit, const Strip &strip, bool moved)
    {
        if (!Allowed(edit))
        {
            if (!samples.empty()) Reset();
            return;
        }
        auto current = std::make_tuple(edit.Document().Id(), edit.GetSyntaxTitle(), edit.GetEncodingName(),
            edit.m_ClientWidth, edit.m_TextFontHeight, int(edit.GetWordWrapMode()), int(edit.GetTabColumns()),
            MadSyntax::ThemeId(), int(edit.GetMaxColumns()));
        if (key != current || revision != edit.Document().Version())
        {
            samples.clear();
            key = current;
            revision = edit.Document().Version();
            moved = true;
            Refresh(false);
        }
        if (moved)
        {
            resume = 0;
            for (auto it = samples.begin(); it != samples.end(); )
            {
                const int visible = edit.VisibleRow(it->first);
                if (visible < strip.first || visible >= strip.first + strip.count ||
                    edit.DocumentRow(visible) != it->first) it = samples.erase(it);
                else ++it;
            }
        }
        // Use the existing minimap refresh cadence. One pass colours at
        // most 64 missing rows, and idle frames with a full cache do no work.
        int start = -1, end = 0, budget = 64;
        MadLineIterator line;
        int base = -1;
        for (; resume < strip.count && budget; ++resume)
        {
            const int row = edit.DocumentRow(strip.first + resume);
            if (samples.count(row)) continue;
            if (base < 0 || row - base > 128)
            {
                wxFileOffset offset;
                base = row;
                edit.GetLineByRow(line, offset, base);
            }
            while (row - base >= int(line->RowCount()))
            {
                base += int(line->RowCount());
                ++line;
            }
            Decode(edit, line, row - base, samples[row]);
            if (start == -1) start = resume;
            end = resume + 1;
            --budget;
        }
        if (start >= 0)
            RefreshRect(wxRect(0, start * strip.pitch, GetClientSize().x, (end - start) * strip.pitch), false);
    }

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
        const auto damage = GetUpdateRegion().GetBox();
        const int first = std::clamp(damage.y / strip.pitch, 0, strip.count - 1);
        const int limit = std::min(strip.count, damage.GetBottom() / strip.pitch + 1);
        const bool coloured = !samples.empty() && Allowed(*edit) &&
            std::get<0>(key) == edit->Document().Id() && revision == edit->Document().Version();
        int base = edit->DocumentRow(strip.first + first);
        wxFileOffset offset;
        edit->GetLineByRow(line, offset, base);
        auto *lines = edit->m_Lines;
        const int tab = std::max(1, int(edit->GetTabColumns()));
        for (int i = first; i < limit; ++i)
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
            if (coloured)
            {
                auto found = samples.find(row);
                if (found != samples.end() && !found->second.plain)
                {
                    for (const auto &span : found->second.spans)
                    {
                        if (span.x >= size.x - 8) break;
                        dc.SetPen(wxPen(span.ink));
                        int right = std::min(span.end, size.x - 8);
                        if (right == span.x + 1) dc.DrawPoint(span.x + 4, y);
                        else dc.DrawLine(span.x + 4, y, right + 4, y);
                    }
                    continue;
                }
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
        Bind(wxEVT_SIZE, [this](wxSizeEvent &e) { Reset(); Refresh(false); e.Skip(); });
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

    void Reset()
    {
        if (!samples.empty()) Refresh(false);
        samples.clear();
        key = {};
        last = {};
        resume = 0;
    }

    size_t CachedRows() const { return samples.size(); }

    bool HasColour(int row, const wxColour &colour) const
    {
        auto it = samples.find(row);
        return it != samples.end() && std::any_of(it->second.spans.begin(), it->second.spans.end(),
            [&](const Span &span) { return span.ink == colour; });
    }

    void Edited(const MadDocumentChange &change)
    {
        if (samples.empty() || std::get<0>(key) != change.id) return;
        auto *edit = TextView();
        if (!edit || !IsShownOnScreen() || !Allowed(*edit) || change.reset ||
            change.before != revision || change.edits.empty()) { Reset(); return; }
        // An edit can change the lexer state of all following lines.
        wxFileOffset from = edit->GetFileSize();
        for (const auto &delta : change.edits) from = std::min(from, delta.position);
        MadLineIterator line;
        int row;
        edit->GetLineByPos(line, from, row);
        samples.erase(samples.lower_bound(row), samples.end());
        revision = change.after;
        resume = 0;
    }

    void Sync(MadEdit &edit)
    {
        if (edit.m_LoadingFile || edit.InPrinting()) return;
        auto *attr = edit.GetSyntax()->DisplayAttributes(aeText);
        auto state = std::make_tuple(edit.Document().Id(), edit.Document().Version(),
            edit.m_TopRow, edit.m_VisibleRowCount, edit.VisibleRows(),
            edit.m_CaretPos.rowid, edit.m_ClientWidth, int(edit.GetTabColumns()), attr->color, attr->bgcolor);
        const bool moved = state != last;
        if (moved)
        {
            last = state;
            Refresh(false);
        }
        ColourSection(edit, Strip(edit, GetClientSize().y), moved);
    }
};

const MadDisplay::Field &MadDisplay::Describe(size_t field)
{
    static constexpr Field fields[] = {
        {"DisplayLineNumber", wxTRANSLATE("&Display Line Number"), 0},
        {"ShowEndOfLine", wxTRANSLATE("Show End Of Line"), 0},
        {"ShowTabChar", wxTRANSLATE("Show Tab Char"), 0},
        {"ShowSpaceChar", wxTRANSLATE("Show Space Char"), 0},
        {"MarkActiveLine", wxTRANSLATE("Mark Active Line"), 1},
        {"MarkBracePair", wxTRANSLATE("Mark Brace Pair"), 1},
        {"FixedWidthMode", wxTRANSLATE("&Fixed Width Mode"), 0},
        {"WordWrapMode", wxTRANSLATE("&Word Wrap"), 0},
        {"LineSpacing", wxTRANSLATE("Line spacing"), 100}
    };
    static_assert(std::size(fields) == FieldCount);
    return fields[field];
}

MadDisplay::View MadDisplay::Preferences(MadEdit *editor) const
{
    View result;
    for (size_t i = 0; i < FieldCount; ++i)
    {
        const auto &field = Describe(i);
        const auto value = frame.m_Config->ReadLong(wxString("/MadEdit/") + field.key, field.fallback);
        result.defaults[i] = i == Spacing ? std::clamp(value, 100L, 500L) :
                             i == Wrap ? std::clamp(value, 0L, 2L) : long(value != 0);
    }
    if (editor)
    {
        auto it = overrides.find(editor->Document().Id());
        if (it != overrides.end()) result.local = it->second;
    }
    return result;
}

namespace
{
void ApplyField(MadEdit &editor, size_t field, long value)
{
    // Applying one document's values must not write font or layout defaults.
    editor.SetStorePropertiesToGlobalConfig(false);
    switch (field)
    {
    case MadDisplay::Numbers: editor.SetDisplayLineNumber(value); break;
    case MadDisplay::Endings: editor.SetShowEndOfLine(value); break;
    case MadDisplay::Tabs: editor.SetShowTabChar(value); break;
    case MadDisplay::Spaces: editor.SetShowSpaceChar(value); break;
    case MadDisplay::ActiveLine: editor.SetMarkActiveLine(value); break;
    case MadDisplay::Braces: editor.SetMarkBracePair(value); break;
    case MadDisplay::Fixed: editor.SetFixedWidthMode(value); break;
    case MadDisplay::Wrap: editor.SetWordWrapMode(MadWordWrapMode(value)); break;
    case MadDisplay::Spacing: editor.SetLineSpacing(value); break;
    }
    editor.SetStorePropertiesToGlobalConfig(true);
}
}

void MadDisplay::ChangeView(MadEdit &editor, size_t field, long value)
{
    auto draft = Preferences(&editor);
    if (frame.m_Config->ReadBool("/MadEdit/LocalViewChanges", false))
        draft.local[field] = value;
    else
    {
        draft.defaults[field] = value;
        draft.local[field].reset();
    }
    Commit(&editor, draft);
}

void MadDisplay::Commit(MadEdit *editor, const View &draft)
{
    const auto previous = Preferences(editor);
    if (draft.local == previous.local && draft.defaults == previous.defaults) return;
    if (editor)
    {
        const auto id = editor->Document().Id();
        if (draft.local == Overrides{}) overrides.erase(id);
        else overrides[id] = draft.local;
    }
    for (size_t i = 0; i < FieldCount; ++i)
    {
        const bool changed = draft.defaults[i] != previous.defaults[i];
        if (changed) frame.m_Config->Write(wxString("/MadEdit/") + Describe(i).key, draft.defaults[i]);
        if (!changed && draft.local[i] == previous.local[i]) continue;
        for (int n = 0; n < frame.OpenedFileCount(); ++n)
        {
            auto *other = frame.EditorAt(n);
            if (other == editor) ApplyField(*editor, i, draft.local[i].value_or(draft.defaults[i]));
            else if (changed)
            {
                const auto it = overrides.find(other->Document().Id());
                if (it == overrides.end() || !it->second[i]) ApplyField(*other, i, draft.defaults[i]);
            }
        }
    }
}

void MadDisplay::SetMinimap(bool show)
{
    if (enabled == show) return;
    enabled = show;
    frame.m_Config->Write("/MadEdit/Minimap", enabled);
    SyncMinimap();
}

void MadDisplay::SetTheme(bool dark, bool contrast)
{
    frame.m_Config->Write("/MadEdit/HighContrast", contrast);
    frame.m_Config->Write("/MadEdit/DarkTheme", dark);
    NativeTheme(dark || contrast);
    ApplyTheme(dark, contrast);
}

MadDisplay::MadDisplay(MadEditFrame &owner) : frame(owner), minimap(new MadMinimap(&frame))
{
    enabled = frame.m_Config->ReadBool("/MadEdit/Minimap", false);
    int width = frame.FromDIP(112);
    frame.m_AuiManager.AddPane(minimap, wxAuiPaneInfo().Name("minimap").Right().Hide()
        .CaptionVisible(false).PaneBorder(false).Floatable(false).Movable(false)
        .Resizable(false).BestSize(width, 200).MinSize(width, 1));
    minimap->Hide();
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        SetMinimap(!enabled);
    }, menuMinimap);
    frame.Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &e) {
        e.Check(enabled);
        e.Enable(!focused);
    }, menuMinimap);
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) { SyncMinimap(); });
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        SetTheme(!MadSyntax::DarkTheme() || MadSyntax::HighContrast(), false);
    }, menuDarkTheme);
    frame.Bind(wxEVT_UPDATE_UI, [](wxUpdateUIEvent &e) {
        e.Check(MadSyntax::DarkTheme() && !MadSyntax::HighContrast());
    }, menuDarkTheme);
    frame.Bind(wxEVT_MENU, [this](wxCommandEvent &) {
        SetTheme(frame.m_Config->ReadBool("/MadEdit/DarkTheme", false), !MadSyntax::HighContrast());
    }, menuHighContrast);
    frame.Bind(wxEVT_UPDATE_UI, [](wxUpdateUIEvent &e) { e.Check(MadSyntax::HighContrast()); }, menuHighContrast);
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
    const bool contrast = frame.m_Config->ReadBool("/MadEdit/HighContrast", false);
    const bool dark = frame.m_Config->ReadBool("/MadEdit/DarkTheme", false);
    if (dark || contrast) ApplyTheme(dark, contrast);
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
    if (MadSyntax::HighContrast())
    {
        window.SetBackgroundColour(*wxBLACK);
        window.SetForegroundColour(*wxWHITE);
        return;
    }
    bool dark = MadSyntax::DarkTheme();
    window.SetBackgroundColour(dark ? wxColour("#242E3C") : wxNullColour);
    window.SetForegroundColour(dark ? wxColour("#DCE3EE") : wxNullColour);
}

void MadDisplay::ApplyTheme(bool dark, bool contrast)
{
    MadSyntax::SetTheme(dark, contrast);
    dark = MadSyntax::DarkTheme();
    auto *book = wxDynamicCast(frame.FindWindow(MadEditFrame::ID_NOTEBOOK), wxAuiNotebook);
    auto *dock = new wxAuiDefaultDockArt;
    if (dark)
    {
        book->SetArtProvider(new DarkTabs);
        frame.m_InfoNotebook->SetArtProvider(new DarkTabs);
        for (int region : {wxAUI_DOCKART_BACKGROUND_COLOUR, wxAUI_DOCKART_BORDER_COLOUR,
                           wxAUI_DOCKART_SASH_COLOUR, wxAUI_DOCKART_INACTIVE_CAPTION_COLOUR,
                           wxAUI_DOCKART_INACTIVE_CAPTION_GRADIENT_COLOUR})
            dock->SetColour(region, wxColour(contrast ? "#000000" : "#262F3E"));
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
    for (const auto *name : {"BuildOutput", "ExternalOutput"})
        if (auto *output = frame.m_InfoNotebook->FindWindow(name))
        {
            PanelColours(*output);
            output->Refresh();
        }
    for (int i = 0; i < frame.OpenedFileCount(); ++i)
    {
        auto *edit = frame.EditorAt(i);
        if (focused) edit->GetParent()->Layout();
        edit->Refresh(false);
    }
    frame.m_AuiManager.Update();
    RefreshMinimap();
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
    if (edit && minimap->IsShownOnScreen() && !frame.IsIconized()) minimap->Sync(*edit);
    else minimap->Reset();
}

void MadDisplay::RefreshMinimap()
{
    minimap->Reset();
    if (enabled) SyncMinimap();
}

void MadDisplay::Edited(const MadDocumentChange &change)
{
    if (enabled) minimap->Edited(change);
}

size_t MadDisplay::CachedRows() const { return minimap->CachedRows(); }

bool MadDisplay::HasColour(int row, const wxColour &colour) const
{
    return minimap->HasColour(row, colour);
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
