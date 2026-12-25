#include "MadQuickPanel.h"
#include "MadDisplay.h"
#include "MadFuzzyMatch.h"

#include <wx/dc.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/vlbox.h>
#include <wx/weakref.h>

namespace
{
std::u32string Scalars(const wxString &text)
{
    std::u32string result;
    result.reserve(text.size());
    for (const auto ch : text)
    {
        const auto value = ch.GetValue();
        // wxMSW indexes UTF-16 code units, including surrogate pairs.
        if (value >= 0xdc00 && value <= 0xdfff && !result.empty() &&
            result.back() >= 0xd800 && result.back() <= 0xdbff)
            result.back() = 0x10000 + ((result.back() - 0xd800) << 10) + value - 0xdc00;
        else
            result.push_back(value);
    }
    return result;
}

struct Row
{
    MadQuickItem item;
    MadFuzzyMatch match;
    bool matchedAlias;
};
}

bool MadQuickMatches(const wxString &candidate, const wxString &filter)
{
    return filter.empty() || MadFuzzyFind(Scalars(candidate), Scalars(filter)).has_value();
}

class MadQuickList : public wxVListBox
{
public:
    explicit MadQuickList(wxWindow *parent)
        : wxVListBox(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE)
    {
        SetSelectionBackground(wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT));
        SetMargins(FromDIP(10), FromDIP(4));
    }

    wxString SelectedId() const
    {
        const int index = GetSelection();
        return index == wxNOT_FOUND ? wxString() : m_rows[index].item.id;
    }

    void Filter(MadQuickCandidates candidates, bool retainSelection)
    {
        const wxString previous = SelectedId();
        const auto query = Scalars(candidates.filter);
        std::vector<Row> rows;
        for (auto &item : candidates.items)
        {
            if (item.id.empty())
                continue;
            auto match = MadFuzzyFind(Scalars(item.title), query, candidates.basenameWeight);
            bool matchedAlias = false;
            if (!query.empty() && !item.alias.empty())
            {
                auto alias = MadFuzzyFind(Scalars(item.alias), query);
                if (alias && (!match || alias->score > match->score))
                {
                    match = std::move(alias);
                    matchedAlias = true;
                }
            }
            if (match)
                rows.push_back({std::move(item), std::move(*match), matchedAlias});
        }
        if (!query.empty())
            std::stable_sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) {
                return a.match.score > b.match.score;
            });

        int next = rows.empty() || retainSelection ? wxNOT_FOUND : 0;
        if (retainSelection && !previous.empty())
        {
            for (size_t i = 0; i < rows.size(); ++i)
                if (rows[i].item.id == previous)
                {
                    next = int(i);
                    break;
                }
        }
        SetSelection(wxNOT_FOUND);
        m_rows.swap(rows);
        SetItemCount(m_rows.size());
        SetSelection(next);
        Refresh();
    }

private:
    std::vector<Row> m_rows;

    wxCoord OnMeasureItem(size_t) const override
    {
        return GetCharHeight() + FromDIP(8);
    }

    void OnDrawItem(wxDC &dc, const wxRect &rect, size_t index) const override
    {
        const Row &row = m_rows[index];
        const auto &item = row.item;
        const bool selected = IsSelected(index);
        const auto ink = selected ? wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHTTEXT)
                                  : GetForegroundColour();
        dc.SetFont(GetFont());
        const int y = rect.y + (rect.height - dc.GetCharHeight()) / 2;
        int width = rect.width;
        if (!item.subtitle.empty())
        {
            const auto detailInk = GetBackgroundColour().GetLuminance() < 0.35
                ? wxColour("#AEC0D7") : wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT);
            dc.SetTextForeground(selected ? ink : detailInk);
            const auto detail = wxControl::Ellipsize(item.subtitle, dc, wxELLIPSIZE_END, width / 2);
            width -= dc.GetTextExtent(detail).x;
            dc.DrawText(detail, rect.x + width, y);
            width -= FromDIP(12);
        }
        if (width <= 0)
            return;
        wxDCClipper clip(dc, rect.x, rect.y, width, rect.height);
        dc.SetTextForeground(ink);
        const wxString &label = row.matchedAlias ? item.alias : item.title;
        wxString text = label;
        if (!item.alias.empty())
            text += "  (" + (row.matchedAlias ? item.title : item.alias) + ")";
        dc.DrawText(wxControl::Ellipsize(text, dc, wxELLIPSIZE_END, width), rect.x, y);

        // Underline hits without splitting a surrogate pair or changing layout.
        if (row.match.positions.empty())
            return;
        const auto chars = Scalars(label);
        auto hit = row.match.positions.begin();
        wxString prefix;
        dc.SetPen(wxPen(ink));
        for (size_t i = 0; i < chars.size() && hit != row.match.positions.end(); ++i)
        {
            const bool underline = i == *hit;
            const int x = underline ? dc.GetTextExtent(prefix).x : 0;
            prefix += wxUniChar(static_cast<wxUint32>(chars[i]));
            if (underline)
            {
                const int base = y + dc.GetCharHeight();
                dc.DrawLine(rect.x + x, base, rect.x + dc.GetTextExtent(prefix).x, base);
                ++hit;
            }
        }
    }
};

MadQuickPanel::MadQuickPanel(wxWindow *parent, const wxString &title, MadQuickSource &source)
    : wxDialog(parent, wxID_ANY, title, wxDefaultPosition, wxDefaultSize,
               wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER), m_source(source)
{
    const int gap = FromDIP(8);
    auto *sizer = new wxBoxSizer(wxVERTICAL);
    m_input = new wxTextCtrl(this, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                             wxTE_PROCESS_ENTER);
    m_input->SetName("QuickPanelInput");
    m_list = new MadQuickList(this);
    m_list->SetMinSize(FromDIP(wxSize(360, 150)));
    m_status = new wxStaticText(this, wxID_ANY, {});
    MadDisplay::PanelColours(*this);
    MadDisplay::PanelColours(*m_input);
    MadDisplay::PanelColours(*m_list);
    MadDisplay::PanelColours(*m_status);
    sizer->Add(m_input, 0, wxEXPAND | wxALL, gap);
    sizer->Add(m_list, 1, wxEXPAND | wxLEFT | wxRIGHT, gap);
    sizer->Add(m_status, 0, wxEXPAND | wxALL, gap);
    SetSizerAndFit(sizer);
    SetSize(FromDIP(wxSize(600, 410)));
    CentreOnParent();

    // Text controls let the platform input method consume composition keys
    // before emitting CHAR and TEXT_ENTER. Do not intercept Return in KEY_DOWN.
    Bind(wxEVT_TIMER, [this](wxTimerEvent &) {
        if (!IsModal() || !m_source.Pending()) return;
        if (m_source.Changed()) Rebuild(!m_list->SelectedId().empty());
        else m_timer.StartOnce(m_source.PollInterval());
    }, m_timer.GetId());
    m_input->Bind(wxEVT_TEXT, [this](wxCommandEvent &) { Rebuild(false); });
    m_input->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent &) { Accept(); });
    m_input->Bind(wxEVT_CHAR, &MadQuickPanel::OnChar, this);
    Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent &event) {
        if (event.GetKeyCode() == WXK_ESCAPE && IsModal())
            EndModal(wxID_CANCEL);
        else
            event.Skip();
    });
    m_list->Bind(wxEVT_LISTBOX, [this](wxCommandEvent &) {
        ShowPreview();
        m_input->SetFocus();
    });
    m_list->Bind(wxEVT_LISTBOX_DCLICK, [this](wxCommandEvent &) { Accept(); });
}

void MadQuickPanel::Run()
{
    wxWeakRef<wxWindow> focus = wxWindow::FindFocus();
    m_confirmed.clear();
    Rebuild(false);
    m_input->SetFocus();
    const int result = ShowModal();
    m_timer.Stop();
    if (focus)
        focus->SetFocus();
    if (result == wxID_OK && !m_confirmed.empty())
        m_source.Confirm(m_confirmed);
    else
        m_source.Cancel();
}

void MadQuickPanel::RefreshItems()
{
    Rebuild(true);
}

void MadQuickPanel::Rebuild(bool retainSelection)
{
    const wxString previous = m_list->SelectedId();
    m_list->Filter(m_source.Query(m_input->GetValue()), retainSelection);
    const wxString next = m_list->SelectedId();
    if (!retainSelection || previous != next || m_source.RetryPreview())
        ShowPreview();
    else
        ShowStatus();
    if (m_source.Pending()) m_timer.StartOnce(m_source.PollInterval());
    else m_timer.Stop();
}

void MadQuickPanel::ShowPreview()
{
    m_source.Preview(m_list->SelectedId());
    ShowStatus();
}

void MadQuickPanel::ShowStatus()
{
    auto message = m_source.Status();
    if (message.empty())
        message = m_list->GetItemCount() ? _("Enter to select    Esc to cancel") : _("No matches");
    m_status->SetLabel(message);
}

void MadQuickPanel::OnChar(wxKeyEvent &event)
{
    const int key = event.GetKeyCode();
    if (key != WXK_UP && key != WXK_DOWN)
    {
        event.Skip();
        return;
    }
    const int count = int(m_list->GetItemCount());
    if (!count)
        return;
    const int old = m_list->GetSelection();
    const int next = key == WXK_DOWN ? std::min(count - 1, old + 1) : std::max(0, old - 1);
    if (next != old)
    {
        m_list->SetSelection(next);
        ShowPreview();
    }
}

void MadQuickPanel::Accept()
{
    const auto selected = m_list->SelectedId();
    if (selected.empty() || !IsModal())
        return;
    RefreshItems();
    if (m_list->SelectedId() != selected) return;
    if (!m_source.Validate(selected))
    {
        RefreshItems();
        return;
    }
    m_confirmed = selected;
    EndModal(wxID_OK);
}
