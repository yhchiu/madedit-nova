///////////////////////////////////////////////////////////////////////////////
// Name:        MadOptionsDialog.cpp
// Description:
// Author:      madedit@gmail.com
// Licence:     GPL
///////////////////////////////////////////////////////////////////////////////

#include "MadOptionsDialog.h"
#include <wx/fileconf.h>
#include <wx/config.h>
#include <wx/choice.h>
#include <wx/scrolwin.h>
#include "MadEdit/MadEncoding.h"
#include "MadEdit/MadEditCommand.h"
#include "MadEdit/MadEdit.h"
#include "MadEditFrame.h"
#include "MadDisplay.h"
#include "MadChanges.h"
#include "MadUtils.h"
#include <wx/display.h>
#include <algorithm>

//Do not add custom headers.
//wx-dvcpp designer will remove them
////Header Include Start
////Header Include End

MadOptionsDialog *g_OptionsDialog=NULL;

extern const wxChar *g_LanguageString[];
extern const size_t g_LanguageCount;
extern MadEdit *g_ActiveMadEdit;

TreeItemData *g_SelectedCommandItem=NULL;
int g_SelectedKeyId=-1;
TreeItemData *g_CommandItemOfNewKey=NULL;


namespace
{
wxString SearchText(wxString text)
{
    text.MakeLower();
    for (const auto &separator : {" ", "-", "_", "&"}) text.Replace(separator, "");
    return text;
}

const char *const featureLabels[] = {
    wxTRANSLATE("Watch workspace"), wxTRANSLATE("Background project symbol index"),
    wxTRANSLATE("Live completion"), wxTRANSLATE("Cross-file completion"),
    wxTRANSLATE("Automatic code folding analysis"), wxTRANSLATE("Periodic crash recovery"),
    wxTRANSLATE("Syntax-colored minimap"), wxTRANSLATE("Automatic Git status updates"),
    wxTRANSLATE("Incremental Diff"), wxTRANSLATE("Python plugins"), wxTRANSLATE("External text commands")
};
static_assert(std::size(featureLabels) == size_t(MadFeature::Count));
}

bool MadOptionsDialog::Topic::Matches(const wxString &query) const
{
    const auto text = SearchText(query);
    return SearchText(title).Contains(text) || SearchText(alias).Contains(text);
}

// Keep the palette index independent of the dialog and its heavyweight key tree.
const std::vector<MadOptionsDialog::Topic> &MadOptionsDialog::Topics()
{
    static const auto topics = [] {
        std::vector<Topic> items;
        auto add = [&](const wxString &key, const char *label, const wxString &aliases = {}) {
            items.push_back({key, wxMenuItem::GetLabelText(wxGetTranslation(label)),
                             key + " " + wxMenuItem::GetLabelText(label) + " " + aliases});
        };
        for (size_t i = 0; i < MadSettings::Count; ++i)
        {
            const auto &field = MadSettings::Describe(i);
            wxString aliases;
            if (i == MadSettings::AutoIndent) aliases = L"Enter Return newline 自動縮排 換行";
            if (i == MadSettings::TrimOnSave)
                aliases = L"trailing whitespace modified lines whole document 儲存時自動刪除行尾空格 行尾空白";
            add(field.key, field.label, aliases);
        }
        add("EditingSettings", wxTRANSLATE("Editing Settings"), L"override source project language 繼承 覆寫 來源");
        add("Language", wxTRANSLATE("Language of User Interface (must restart MadEdit Nova)"));
        add("SingleInstance", wxTRANSLATE("Single Instance (must restart MadEdit Nova)"));
        add("RecordCaretMovements", wxTRANSLATE("Record caret movements in undo list"));
        add("MaxSizeToLoad", wxTRANSLATE("Max file size to load whole file into memory"));
        add("MaxTextFileSize", wxTRANSLATE("Max file size to load as a text file"));
        add("DefaultEncoding", wxTRANSLATE("Default encoding"));
        add("ReloadFiles", wxTRANSLATE("Reload files previously open on startup"));
        add("HotExit", wxTRANSLATE("Hot Exit (keep unsaved changes and drafts on this computer)"));
        add("RestoreCaretPos", wxTRANSLATE("Restore previous caret position when files are opened"));
        add("DoNotSaveSettings", wxTRANSLATE("Do not save settings when closing MadEdit Nova (this session only)"));
        add("MaxLineLength", wxTRANSLATE("Max line length before Line-Wrap (must restart MadEdit Nova)"));
        add("MaxColumns", wxTRANSLATE("Columns of Wrap-By-Column"));
        add("DateTimeFormat", wxTRANSLATE("Format of Date/Time"));
        add("DateTimeInEnglish", wxTRANSLATE("Use English instead of current locale"));
        add("MouseSelectToCopy", wxTRANSLATE("Copy selected text automatically"), "mouse clipboard");
        add("MouseSelectToCopyWithCtrlKey", wxTRANSLATE("Require Ctrl for automatic copy"));
        add("MiddleMouseToPaste", wxTRANSLATE("Paste text from clipboard when pressing middle mouse button"));
        for (size_t i = 0; i < MadDisplay::FieldCount; ++i)
            add(MadDisplay::Describe(i).key, MadDisplay::Describe(i).label);
        add("LocalViewChanges", wxTRANSLATE("View menu scope"));
        add("Theme", wxTRANSLATE("Theme"), _("Dark Theme") + " " + _("High Contrast Theme") + " DarkTheme HighContrast");
        add("Minimap", wxTRANSLATE("Minimap"));
        add("SideBar", wxTRANSLATE("Side Bar"));
        add("DiffBase", wxTRANSLATE("Compare against"), "incremental diff disk Git HEAD index");
        add("menuSetFont", wxTRANSLATE("Set Font..."), L"font size typeface 字型 字級");
        add("menuHighlighting", wxTRANSLATE("&Syntax Highlighting Settings..."), L"syntax colors 配色");
        add("menuContextShortcuts", wxTRANSLATE("Context Shortcuts..."));
        add("menuSublimeNavigation", wxTRANSLATE("Sublime &Navigation Shortcuts"));
        add("menuConfigureExternal", wxTRANSLATE("Configure External Commands..."));
#ifdef __WXMSW__
        add("menuFileAssociation", wxTRANSLATE("&File Type Associations..."));
#endif
        add("LanguageHighlighting", wxTRANSLATE("Highlighting by language"), "syntax highlighting override");
        add("SyntaxHighlighting", wxTRANSLATE("Syntax highlighting"), "basic full lexer embedded");
        add("PerformanceMode", wxTRANSLATE("Performance &mode"), "lightweight standard developer custom");
        for (size_t i = 0; i < std::size(featureLabels); ++i)
            add(wxString(MadPerformance::Key(MadFeature(i))).AfterLast('/'), featureLabels[i]);
        add("PrintSyntax", wxTRANSLATE("Print Syntax Highlighter"));
        add("PrintLineNumber", wxTRANSLATE("Print Line Number"));
        add("PrintEndOfLine", wxTRANSLATE("Print End of Line"));
        add("PrintTabChar", wxTRANSLATE("Print Tab Char"));
        add("PrintSpaceChar", wxTRANSLATE("Print Space Char"));
        add("PrintOffsetHeader", wxTRANSLATE("Print Offset Header"));
        add("PrintPageHeader", wxTRANSLATE("Print Page Header"));
        add("PrintPageFooter", wxTRANSLATE("Print Page Footer"));
        add("Keys", wxTRANSLATE("Keys"), L"keyboard shortcuts 快捷鍵");
        add("ResetKeys", wxTRANSLATE("Reset all keys to default (must restart MadEdit Nova)"));
#ifdef __WXMSW__
        add("RightClickMenu", wxTRANSLATE("Add MadEdit Nova to the RightClickMenu of Explorer(Deselect to Remove the Entry from Windows Registry)"));
#endif
        return items;
    }();
    return topics;
}

wxScrolledWindow *MadOptionsDialog::AddPage(const wxString &name)
{
    auto *page = new wxScrolledWindow(WxNotebook1, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                      wxTAB_TRAVERSAL | wxVSCROLL | wxHSCROLL);
    page->SetScrollRate(FromDIP(10), FromDIP(10));
    page->SetSizer(new wxBoxSizer(wxVERTICAL));
    WxNotebook1->AddPage(page, name);
    return page;
}

void MadOptionsDialog::CreateNavigation()
{
    const int gap = FromDIP(10);
    auto *body = new wxBoxSizer(wxHORIZONTAL);
    auto *side = new wxBoxSizer(wxVERTICAL);
    auto *content = new wxBoxSizer(wxVERTICAL);
    WxBoxSizer1->Add(body, 1, wxEXPAND | wxALL, gap);
    body->Add(side, 0, wxEXPAND | wxRIGHT, gap);
    body->Add(content, 1, wxEXPAND);
    m_Search = new wxSearchCtrl(this, wxID_ANY, {}, wxDefaultPosition, FromDIP(wxSize(214, -1)), wxTE_PROCESS_ENTER);
    m_Search->SetName("SearchSettings");
    m_Search->SetDescriptiveText(_("Search settings"));
    m_Search->ShowCancelButton(true);
    side->Add(m_Search, 0, wxEXPAND | wxBOTTOM, gap);
    m_List = new wxListBox(this, wxID_ANY, wxDefaultPosition, FromDIP(wxSize(214, 100)), 0, nullptr,
                           wxLB_SINGLE | wxLB_HSCROLL);
    m_List->SetName("SettingsNavigation");
    side->Add(m_List, 1, wxEXPAND);
    m_Title = new wxStaticText(this, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize, wxST_ELLIPSIZE_END);
    m_Title->SetFont(GetFont().Bold().Larger());
    m_Title->SetMinSize(wxSize(1, m_Search->GetBestSize().y));
    content->Add(m_Title, 0, wxEXPAND | wxBOTTOM, gap);
    WxNotebook1 = new wxSimplebook(this, ID_WXNOTEBOOK1);
    WxNotebook1->SetMinSize(FromDIP(wxSize(200, 150)));
    content->Add(WxNotebook1, 1, wxEXPAND);
    m_Search->Bind(wxEVT_TEXT, [this](wxCommandEvent &) { FilterSettings(); });
    m_Search->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent &) { SelectResult(true); });
    m_Search->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent &event) {
        int key = event.GetKeyCode();
        if ((key == WXK_DOWN || key == WXK_UP) && m_List->GetCount())
        {
            int row = m_List->GetSelection() + (key == WXK_DOWN ? 1 : -1);
            m_List->SetSelection(std::clamp(row, 0, int(m_List->GetCount()) - 1));
            SelectResult(false);
        }
        else event.Skip();
    });
    m_List->Bind(wxEVT_LISTBOX, [this](wxCommandEvent &) { SelectResult(false); });
    m_List->Bind(wxEVT_LISTBOX_DCLICK, [this](wxCommandEvent &) { SelectResult(true); });
    Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent &event) {
        if (event.CmdDown() && event.GetKeyCode() == 'F' && (!FindFocus() || FindFocus()->GetId() != ID_WXEDITKEY))
        {
            m_Search->SetFocus();
            m_Search->SelectAll();
        }
        else event.Skip();
    });
}

void MadOptionsDialog::ShowTarget(wxWindow *target, bool focus)
{
    if (!target) return;
    wxWindow *page = target;
    while (page && page->GetParent() != WxNotebook1) page = page->GetParent();
    if (!page) return;
    int index = WxNotebook1->FindPage(page);
    if (index == wxNOT_FOUND) return;
    // Changing a book page can move focus to its first control. Keep the
    // navigation control active while typing or moving through the list.
    auto *previous = FindFocus();
    WxNotebook1->ChangeSelection(index);
    if (!focus && previous && (previous == m_List || previous == m_Search || m_Search->IsDescendant(previous)))
        previous->SetFocus();
    auto title = WxNotebook1->GetPageText(index);
    if (page != target)
    {
        for (const auto &topic : Topics())
            if (topic.key == target->GetName()) title += L"  ›  " + topic.title;
    }
    m_Title->SetLabelText(title);
    m_Title->SetToolTip(title);
    if (SearchText(m_Search->GetValue()).empty()) m_List->SetSelection(index);
    page->Layout();
    if (auto *scroll = dynamic_cast<wxScrolledWindow *>(page))
    {
        scroll->FitInside();
        scroll->Scroll(0, 0);
        if (page != target)
        {
            const auto pos = page->ScreenToClient(target->ClientToScreen(wxPoint(0, 0)));
            int x, y;
            scroll->GetScrollPixelsPerUnit(&x, &y);
            if (x && y) scroll->Scroll(std::max(0, pos.x / x - 3), std::max(0, pos.y / y - 5));
        }
    }
    if (focus && target->IsEnabled()) target->SetFocus();
}

void MadOptionsDialog::SelectResult(bool focus)
{
    int row = m_List->GetSelection();
    if (row != wxNOT_FOUND) ShowTarget(m_Targets.at(row), focus);
}

void MadOptionsDialog::FilterSettings()
{
    const auto query = SearchText(m_Search->GetValue());
    m_List->Freeze();
    m_List->Clear();
    m_Targets.clear();
    if (query.empty())
    {
        for (size_t i = 0; i < WxNotebook1->GetPageCount(); ++i)
        {
            m_List->Append(WxNotebook1->GetPageText(i));
            m_Targets.push_back(WxNotebook1->GetPage(i));
        }
        m_List->SetSelection(WxNotebook1->GetSelection());
    }
    else
    {
        for (const auto &topic : Topics())
        {
            auto *target = WxNotebook1->FindWindow(topic.key);
            if (!target || !topic.Matches(query)) continue;
            m_List->Append(topic.title);
            m_Targets.push_back(target);
        }
        if (!m_Targets.empty()) m_List->SetSelection(0);
        else m_Title->SetLabel(_("No matching settings"));
    }
    m_List->Thaw();
    SelectResult(false);
}

void MadOptionsDialog::OpenTopic(const wxString &key)
{
    m_Search->ChangeValue({});
    FilterSettings();
    if (!key.empty()) ShowTarget(WxNotebook1->FindWindow(key), true);
}

class MadPerformancePage final : public wxScrolledWindow
{
    MadPerformance draft;
    wxChoice *mode, *highlighting, *language, *languageLevel;
    std::array<wxCheckBox *, size_t(MadFeature::Count)> options{};

    std::map<MadFeature, wxCheckBox *> mirrors;
    wxWindow *external = nullptr;
    void ShowSelection()
    {
        if (external) external->Enable(draft.Enabled(MadFeature::ExternalCommands));
        mode->SetSelection(int(draft.Selection()));
        highlighting->SetSelection(int(draft.Highlighting()));
        const auto level = draft.LanguageLevel(language->GetStringSelection());
        languageLevel->SetSelection(level ? int(*level) + 1 : 0);
        for (size_t i = 0; i < options.size(); ++i)
            options[i]->SetValue(draft.Selected(MadFeature(i)));
        for (const auto &entry : mirrors) entry.second->SetValue(draft.Selected(entry.first));
    }

public:
    explicit MadPerformancePage(wxWindow *parent)
        : wxScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                           wxHSCROLL | wxVSCROLL | wxTAB_TRAVERSAL)
    {
        SetName("Performance");
        SetScrollRate(FromDIP(10), FromDIP(10));
        const int gap = FromDIP(8);
        auto *layout = new wxBoxSizer(wxVERTICAL);
        auto *row = new wxBoxSizer(wxHORIZONTAL);
        row->Add(new wxStaticText(this, wxID_ANY, _("Performance &mode")), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
        mode = new wxChoice(this, wxID_ANY);
        mode->SetName("PerformanceMode");
        mode->Append(_("Lightweight"));
        mode->Append(_("Standard"));
        mode->Append(_("Developer"));
        mode->Append(_("Custom"));
        mode->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) {
            auto next = draft;
            next.Select(MadPerformanceMode(mode->GetSelection()));
            if (draft.Selection() == MadPerformanceMode::Custom)
            {
                for (size_t i = 0; i < options.size(); ++i)
                {
                    if (next.Highlighting() == draft.Highlighting() &&
                        next.Selected(MadFeature(i)) == draft.Selected(MadFeature(i))) continue;
                    if (!MadDialog::Confirm(this, _("Replace your custom performance settings with this preset?") +
                                           "\n\n" + mode->GetStringSelection()))
                    {
                        ShowSelection();
                        return;
                    }
                    break;
                }
            }
            draft = next;
            ShowSelection();
        });
        row->Add(mode, 1, wxALIGN_CENTER_VERTICAL);
        layout->Add(row, 0, wxEXPAND | wxALL, gap);

        auto *syntax = new wxBoxSizer(wxHORIZONTAL);
        syntax->Add(new wxStaticText(this, wxID_ANY, _("Syntax highlighting")),
                    0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
        highlighting = new wxChoice(this, wxID_ANY);
        highlighting->SetName("SyntaxHighlighting");
        highlighting->Append(_("Basic"));
        highlighting->Append(_("Full"));
        highlighting->Append(_("Off"));
        highlighting->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) {
            draft.SetHighlighting(MadHighlightLevel(highlighting->GetSelection()));
            ShowSelection();
        });
        syntax->Add(highlighting, 1, wxALIGN_CENTER_VERTICAL);
        layout->Add(syntax, 0, wxEXPAND | wxALL, gap);

        layout->Add(new wxStaticText(this, wxID_ANY, _("Highlighting by language")),
                    0, wxLEFT | wxRIGHT | wxTOP, gap);
        auto *overrides = new wxBoxSizer(wxHORIZONTAL);
        language = new wxChoice(this, wxID_ANY);
        language->SetName("HighlightingLanguage");
        for (size_t i = 0; i < MadSyntax::GetSyntaxCount(); ++i)
            language->Append(MadSyntax::GetSyntaxTitle(i));
        language->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) { ShowSelection(); });
        languageLevel = new wxChoice(this, wxID_ANY);
        languageLevel->SetName("LanguageHighlighting");
        languageLevel->Append(_("Use global setting"));
        languageLevel->Append(highlighting->GetStrings());
        languageLevel->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) {
            const int index = languageLevel->GetSelection();
            std::optional<MadHighlightLevel> level;
            if (index > 0) level = MadHighlightLevel(index - 1);
            draft.SetLanguageLevel(language->GetStringSelection(), level);
        });
        overrides->Add(language, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
        overrides->Add(languageLevel, 1, wxALIGN_CENTER_VERTICAL);
        layout->Add(overrides, 0, wxEXPAND | wxALL, gap);

        for (bool available : {true, false})
        {
            auto *label = new wxStaticText(this, wxID_ANY, available ?
                _("Available features") : _("Future features (preferences only)"));
            label->SetFont(label->GetFont().Bold());
            layout->Add(label, 0, wxLEFT | wxTOP | wxRIGHT, gap);
            for (size_t i = 0; i < options.size(); ++i)
            {
                const auto feature = MadFeature(i);
                if (MadPerformance::Available(feature) != available) continue;
                auto *box = options[i] = new wxCheckBox(this, wxID_ANY, wxGetTranslation(featureLabels[i]));
                box->SetName(wxString(MadPerformance::Key(feature)).AfterLast('/'));
                box->Bind(wxEVT_CHECKBOX, [this, feature, box](wxCommandEvent &) {
                    draft.Set(feature, box->GetValue());
                    ShowSelection();
                });
                layout->Add(box, 0, wxLEFT | wxRIGHT | wxTOP, gap);
            }
        }
        layout->AddSpacer(gap);
        SetSizer(layout);
    }
    void SetExternalTool(wxWindow *tool) { external = tool; }
    void Mirror(wxWindow *page, MadFeature feature)
    {
        auto *box = new wxCheckBox(page, wxID_ANY, wxGetTranslation(featureLabels[size_t(feature)]));
        mirrors[feature] = box;
        box->SetName("Linked" + wxString(MadPerformance::Key(feature)).AfterLast('/'));
        box->Bind(wxEVT_CHECKBOX, [this, feature, box](wxCommandEvent &) {
            draft.Set(feature, box->IsChecked());
            ShowSelection();
        });
        page->GetSizer()->Add(box, 0, wxALL, page->FromDIP(5));
    }
    void Load(const MadPerformance &options)
    {
        draft = options;
        if (!g_ActiveMadEdit || !language->SetStringSelection(g_ActiveMadEdit->GetSyntaxTitle()))
            language->SetSelection(0);
        ShowSelection();
    }
    MadPerformance Value() const { return draft; }
};

MadPerformance MadOptionsDialog::PerformanceOptions() const
{
    return m_PerformancePage->Value();
}

class KeyTextCtrl : public wxTextCtrl
{
    DECLARE_EVENT_TABLE()
public:
    KeyTextCtrl(wxWindow *parent, wxWindowID id,
               const wxString& value = wxEmptyString,
               const wxPoint& pos = wxDefaultPosition,
               const wxSize& size = wxDefaultSize,
               long style = 0,
               const wxValidator& validator = wxDefaultValidator,
               const wxString& name = wxTextCtrlNameStr)
               :wxTextCtrl(parent, id, value, pos, size, style, validator, name)
    {
    }

    void OnKeyDown(wxKeyEvent& evt)
    {
        int flags=wxACCEL_NORMAL;
        int key=evt.GetKeyCode();

        if(evt.ControlDown()) flags|=wxACCEL_CTRL;
        if(evt.AltDown())     flags|=wxACCEL_ALT;
        if(evt.ShiftDown())   flags|=wxACCEL_SHIFT;

        MadEditShortCut sc=ShortCut(flags, key);
        static MadEditShortCut prevsc=0;

        if(sc==prevsc) return;
        prevsc=sc;

        wxString scstr=ShortCutToString(sc);
        SetValue(scstr);

        g_OptionsDialog->UpdateKeyHint();
        //evt.Skip();
    }
    void OnSetFocus(wxFocusEvent &evt)
    {   // for getting Ctrl-Tab
        g_OptionsDialog->SetWindowStyleFlag(g_OptionsDialog->GetWindowStyleFlag() & ~wxTAB_TRAVERSAL);
        g_OptionsDialog->WxNotebook1->wxControl::SetWindowStyleFlag(g_OptionsDialog->WxNotebook1->wxControl::GetWindowStyleFlag() & ~wxTAB_TRAVERSAL);
        g_OptionsDialog->WxNoteBookPage4->SetWindowStyleFlag(g_OptionsDialog->WxNoteBookPage4->GetWindowStyleFlag() & ~wxTAB_TRAVERSAL);
        g_OptionsDialog->SetEscapeId(wxID_NONE);
        evt.Skip();
    }
    void OnKillFocus(wxFocusEvent &evt)
    {   // restore wxTAB_TRAVERSAL
        g_OptionsDialog->SetWindowStyleFlag(g_OptionsDialog->GetWindowStyleFlag() | wxTAB_TRAVERSAL);
        g_OptionsDialog->WxNotebook1->wxControl::SetWindowStyleFlag(g_OptionsDialog->WxNotebook1->wxControl::GetWindowStyleFlag() | wxTAB_TRAVERSAL);
        g_OptionsDialog->WxNoteBookPage4->SetWindowStyleFlag(g_OptionsDialog->WxNoteBookPage4->GetWindowStyleFlag() | wxTAB_TRAVERSAL);
        g_OptionsDialog->SetEscapeId(wxID_ANY);
        evt.Skip();
    }
};

BEGIN_EVENT_TABLE(KeyTextCtrl,wxTextCtrl)
    EVT_KEY_DOWN(KeyTextCtrl::OnKeyDown)
    EVT_SET_FOCUS(KeyTextCtrl::OnSetFocus)
    EVT_KILL_FOCUS (KeyTextCtrl::OnKillFocus)
END_EVENT_TABLE()


//----------------------------------------------------------------------------
// MadOptionsDialog
//----------------------------------------------------------------------------
     //Add Custom Events only in the appropriate Block.
    // Code added in  other places will be removed by wx-dvcpp
    ////Event Table Start
BEGIN_EVENT_TABLE(MadOptionsDialog,wxDialog)
	////Manual Code Start
	EVT_BUTTON(ID_WXBUTTON1,MadOptionsDialog::PrintMarkButtonClick)
	EVT_BUTTON(ID_WXBUTTON2,MadOptionsDialog::PrintMarkButtonClick)
	EVT_BUTTON(ID_WXBUTTON3,MadOptionsDialog::PrintMarkButtonClick)
	EVT_BUTTON(ID_WXBUTTON4,MadOptionsDialog::PrintMarkButtonClick)
	EVT_BUTTON(ID_WXBUTTON5,MadOptionsDialog::PrintMarkButtonClick)
	EVT_BUTTON(ID_WXBUTTON6,MadOptionsDialog::PrintMarkButtonClick)
	////Manual Code End
	
	EVT_CLOSE(MadOptionsDialog::MadOptionsDialogClose)
	EVT_ACTIVATE(MadOptionsDialog::MadOptionsDialogActivate)
	EVT_MENU(ID_MNU___Y__M__D_I__M__S_P_2007_02_2408_30_55AM_1191 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___D__M__Y_24_02_2007_1192 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___A__D_B_Y_H__M__S_Z_RFC822TIMESTAMP_1195 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU_MENUITEM1_1170 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___A_FULLWEEKDAYNAME_1171 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___B_ABBREVIATEDMONTHNAME_1172 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___B_FULLMONTHNAME_1173 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___C_DATEANDTIMEREPRESENTATIONAPPROPRIATEFORLOCALE_1174 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___D_DAYOFMONTHASDECIMALNUMBER_01_31__1175 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___H_HOURIN24_HOURFORMAT_00_23__1176 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___I_HOURIN12_HOURFORMAT_01_12__1177 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___J_DAYOFYEARASDECIMALNUMBER_001_366__1178 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___M_MONTHASDECIMALNUMBER_01_12__1179 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___M_MINUTEASDECIMALNUMBER_00_59__1180 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___P_CURRENTLOCALESA_M__P_M_INDICATORFOR12_HOURCLOCK_1181 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___S_SECONDASDECIMALNUMBER_00_59__1182 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___U_WEEKOFYEARASDECIMALNUMBER_WITHSUNDAYASFIRSTDAYOFWEEK_00_53__1183 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___W_WEEKDAYASDECIMALNUMBER_0_6_SUNDAYIS0__1184 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___W_WEEKOFYEARASDECIMALNUMBER_WITHMONDAYASFIRSTDAYOFWEEK_00_53__1185 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___X_DATEREPRESENTATIONFORCURRENTLOCALE_1186 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___X_TIMEREPRESENTATIONFORCURRENTLOCALE_1187 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___Y_YEARWITHOUTCENTURY_ASDECIMALNUMBER_00_99__1188 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___Y_YEARWITHCENTURY_ASDECIMALNUMBER_1189 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___Z_TIME_ZONENAME_1193 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU___Z_TIME_ZONEABBREVIATION_1194 , MadOptionsDialog::DateTimeMarkClick)
	EVT_MENU(ID_MNU_MENUITEM1_1110 , MadOptionsDialog::PrintMarkClick)
	EVT_MENU(ID_MNU___P__PATHNAME_1111 , MadOptionsDialog::PrintMarkClick)
	EVT_MENU(ID_MNU___N_PAGE_NUMBER_1113 , MadOptionsDialog::PrintMarkClick)
	EVT_MENU(ID_MNU___S__TOTALPAGES_1114 , MadOptionsDialog::PrintMarkClick)
	EVT_MENU(ID_MNU___D__DATE_1116 , MadOptionsDialog::PrintMarkClick)
	EVT_MENU(ID_MNU___T__TIME_1117 , MadOptionsDialog::PrintMarkClick)
	EVT_BUTTON(ID_WXBUTTONOK,MadOptionsDialog::WxButtonOKClick)
	EVT_BUTTON(ID_WXBUTTONSHOWINMENU,MadOptionsDialog::WxButtonShowInMenuClick)
	EVT_BUTTON(ID_WXBUTTONDELETEKEY,MadOptionsDialog::WxButtonDeleteKeyClick)
	EVT_BUTTON(ID_WXBUTTONADDKEY,MadOptionsDialog::WxButtonAddKeyClick)
	EVT_LISTBOX(ID_WXLISTBOXKEYS,MadOptionsDialog::WxListBoxKeysSelected)
	
	EVT_TREE_SEL_CHANGED(ID_WXTREECTRL1,MadOptionsDialog::WxTreeCtrl1SelChanged)
	EVT_BUTTON(ID_WXBUTTONDATETIME,MadOptionsDialog::WxButtonDateTimeClick)
END_EVENT_TABLE()
    ////Event Table End



MadOptionsDialog::MadOptionsDialog( wxWindow *parent, wxWindowID id, const wxString &title, const wxPoint &position, const wxSize& size, long style )
    : wxDialog( parent, id, title, position, size, style)
{
    ButtonID=0;
    CreateGUIControls();
}

MadOptionsDialog::~MadOptionsDialog()
{
    delete WxPopupMenuPrintMark;
}

using MadDialog::ResizeItem;

namespace
{
wxString TopicTitle(const wxString &key)
{
    for (const auto &topic : MadOptionsDialog::Topics())
        if (topic.key == key) return topic.title;
    wxFAIL_MSG("Missing preference title");
    return key;
}

void AddRow(wxWindow *page, wxSizer *row)
{
    page->GetSizer()->Add(row, 0, wxEXPAND | wxALL, page->FromDIP(5));
}

void Heading(wxWindow *page, const wxString &text)
{
    auto *label = new wxStaticText(page, wxID_ANY, text);
    label->SetFont(label->GetFont().Bold());
    page->GetSizer()->Add(label, 0, wxALL, page->FromDIP(6));
}

wxCheckBox *Check(wxWindow *page, const wxString &key, wxSizer *row = nullptr)
{
    auto *box = new wxCheckBox(page, wxID_ANY, TopicTitle(key));
    box->SetName(key);
    if (row) row->Add(box, 0, wxALIGN_CENTER_VERTICAL);
    else page->GetSizer()->Add(box, 0, wxALL, page->FromDIP(5));
    return box;
}

wxBoxSizer *FieldRow(wxWindow *page, const wxString &key, wxWindow *control)
{
    auto *row = new wxBoxSizer(wxHORIZONTAL);
    control->SetName(key);
    auto *label = new wxStaticText(page, wxID_ANY, TopicTitle(key));
    label->SetMinSize(wxSize(std::max(page->FromDIP(150), label->GetBestSize().x), -1));
    row->Add(label, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, page->FromDIP(10));
    row->Add(control, 0, wxALIGN_CENTER_VERTICAL);
    AddRow(page, row);
    return row;
}

wxTextCtrl *Number(wxWindow *page, const wxString &key, int width = 110)
{
    auto *input = new wxTextCtrl(page, wxID_ANY, {}, wxDefaultPosition, page->FromDIP(wxSize(width, -1)),
                                 0, wxTextValidator(wxFILTER_NUMERIC));
    FieldRow(page, key, input);
    return input;
}
}

class MadAppearancePage final : public wxScrolledWindow
{
    using V = MadDisplay;
    MadEditFrame &frame;
    wxChoice *theme, *diffBase, *scope;
    wxCheckBox *minimap, *sidebar;
    wxButton *promote;
    std::array<wxChoice *, V::FieldCount> personal{}, local{};
    V::View draft;

    void ShowView()
    {
        for (size_t i = 0; i < V::FieldCount; ++i)
        {
            const int base = i == V::Spacing ? 100 : 0;
            personal[i]->SetSelection(draft.defaults[i] - base);
            local[i]->SetSelection(draft.local[i] ? 1 + *draft.local[i] - base : 0);
        }
    }
    void ReadView()
    {
        for (size_t i = 0; i < V::FieldCount; ++i)
        {
            const int base = i == V::Spacing ? 100 : 0;
            draft.defaults[i] = personal[i]->GetSelection() + base;
            const int choice = local[i]->GetSelection();
            if (choice > 0) draft.local[i] = choice - 1 + base;
            else draft.local[i].reset();
        }
    }
public:
    MadAppearancePage(wxWindow *parent, MadEditFrame &owner, MadPerformancePage &performance)
        : wxScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                           wxTAB_TRAVERSAL | wxVSCROLL | wxHSCROLL), frame(owner)
    {
        const int gap = FromDIP(6);
        SetScrollRate(FromDIP(10), FromDIP(10));
        auto *layout = new wxBoxSizer(wxVERTICAL);
        SetSizer(layout);
        theme = new wxChoice(this, wxID_ANY);
        theme->Append(_("Default"));
        theme->Append(_("Dark Theme"));
        theme->Append(_("High Contrast Theme"));
        FieldRow(this, "Theme", theme);
        auto *row = new wxBoxSizer(wxHORIZONTAL);
        sidebar = Check(this, "SideBar", row);
        row->AddSpacer(gap * 3);
        minimap = Check(this, "Minimap", row);
        AddRow(this, row);
        performance.Mirror(this, MadFeature::ColourMinimap);
        scope = new wxChoice(this, wxID_ANY);
        scope->Append(_("User defaults"));
        scope->Append(_("Document (this tab only)"));
        FieldRow(this, "LocalViewChanges", scope);
        auto *grid = new wxFlexGridSizer(3, gap, gap * 2);
        for (const auto &title : {_("Setting"), _("User defaults"), _("Document (this tab only)")})
            grid->Add(new wxStaticText(this, wxID_ANY, title), 0, wxALIGN_CENTER_VERTICAL);
        for (size_t i = 0; i < V::FieldCount; ++i)
        {
            const auto key = wxString(V::Describe(i).key);
            grid->Add(new wxStaticText(this, wxID_ANY, TopicTitle(key)), 0, wxALIGN_CENTER_VERTICAL);
            personal[i] = new wxChoice(this, wxID_ANY);
            local[i] = new wxChoice(this, wxID_ANY);
            personal[i]->SetName(key);
            local[i]->SetName("Document" + key);
            local[i]->Append(_("Inherit"));
            local[i]->Bind(wxEVT_CHOICE, [this, i](wxCommandEvent &) {
                if (!local[i]->GetSelection() && draft.local[i] &&
                    !MadDialog::Confirm(this, _("Remove this override and inherit the setting?") +
                                        "\n\n" + TopicTitle(V::Describe(i).key)))
                {
                    const int base = i == V::Spacing ? 100 : 0;
                    local[i]->SetSelection(1 + *draft.local[i] - base);
                    return;
                }
                ReadView();
            });
            wxArrayString choices;
            if (i == V::Wrap)
            {
                for (const auto &label : {_("&No Wrap"), _("Wrap By &Window"), _("Wrap By Column")})
                    choices.Add(wxMenuItem::GetLabelText(label));
            }
            else if (i == V::Spacing)
            {
                for (int n = 100; n <= 500; ++n) choices.Add(wxString::Format("%d%%", n));
            }
            else
            {
                choices.Add(_("Off"));
                choices.Add(_("On"));
            }
            for (auto *box : {personal[i], local[i]})
            {
                box->Append(choices);
                grid->Add(box, 0, wxEXPAND);
            }
        }
        layout->Add(grid, 0, wxALL, gap);
        auto *buttons = new wxBoxSizer(wxHORIZONTAL);
        promote = new wxButton(this, wxID_ANY, _("Use this tab as default"));
        promote->SetName("UseViewAsDefault");
        promote->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
            ReadView();
            if (draft.local == V::Overrides{} ||
                !MadDialog::Confirm(this, _("Copy this tab's display overrides to your defaults and clear the overrides? Other tabs using these defaults will also change."))) return;
            for (size_t i = 0; i < V::FieldCount; ++i)
                if (draft.local[i]) draft.defaults[i] = *draft.local[i];
            draft.local = {};
            ShowView();
        });
        buttons->Add(promote, 0, wxRIGHT, gap);
        auto *reset = new wxButton(this, wxID_ANY, _("Reset display defaults"));
        reset->SetName("ResetDisplayDefaults");
        reset->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
            ReadView();
            auto defaults = draft.defaults;
            for (size_t i = 0; i < V::FieldCount; ++i) defaults[i] = V::Describe(i).fallback;
            if (draft.defaults == defaults ||
                !MadDialog::Confirm(this, _("Reset all nine display defaults? Tab overrides will be kept."))) return;
            draft.defaults = defaults;
            ShowView();
        });
        buttons->Add(reset);
        AddRow(this, buttons);
    }
    void AddWorkspace(wxWindow *page, MadPerformancePage &performance)
    {
        performance.Mirror(page, MadFeature::WatchWorkspace);
        performance.Mirror(page, MadFeature::GitStatus);
        performance.Mirror(page, MadFeature::IncrementalDiff);
        diffBase = new wxChoice(page, wxID_ANY);
        for (const auto &title : {_("Diff Against Disk"), _("Diff Against Git HEAD"), _("Diff Against Git Index")})
            diffBase->Append(title);
        FieldRow(page, "DiffBase", diffBase);
    }
    void Load(MadEdit *editor)
    {
        auto &config = *frame.m_Config;
        theme->SetSelection(config.ReadBool("/MadEdit/HighContrast", false) ? 2 :
                            config.ReadBool("/MadEdit/DarkTheme", false) ? 1 : 0);
        scope->SetSelection(config.ReadBool("/MadEdit/LocalViewChanges", false) ? 1 : 0);
        minimap->SetValue(frame.Display().MinimapEnabled());
        sidebar->SetValue(frame.m_AuiManager.GetPane("workspace").IsShown());
        sidebar->Enable(!frame.InFocusMode());
        diffBase->SetSelection(std::clamp(config.ReadLong("/MadEdit/DiffBase", 0), 0L, 2L));
        draft = frame.Display().Preferences(editor);
        ShowView();
        for (auto *box : local) box->Enable(editor != nullptr);
        promote->Enable(editor != nullptr);
    }
    void AppendSelections(std::vector<int> &values) const
    {
        values.insert(values.end(), {theme->GetSelection(), scope->GetSelection(), diffBase->GetSelection(),
                                     sidebar->IsChecked(), minimap->IsChecked()});
        for (size_t i = 0; i < V::FieldCount; ++i)
        {
            values.push_back(personal[i]->GetSelection());
            values.push_back(local[i]->GetSelection());
        }
    }
    void Save(MadEdit *editor)
    {
        ReadView();
        frame.Display().Commit(editor, draft);
        auto &config = *frame.m_Config;
        const int selected = theme->GetSelection();
        if (config.ReadBool("/MadEdit/LocalViewChanges", false) != (scope->GetSelection() == 1))
            config.Write("/MadEdit/LocalViewChanges", scope->GetSelection() == 1);
        const bool previous = config.ReadBool("/MadEdit/DarkTheme", false);
        const bool dark = selected == 2 ? previous : selected == 1;
        if (previous != dark || config.ReadBool("/MadEdit/HighContrast", false) != (selected == 2))
            frame.Display().SetTheme(dark, selected == 2);
        frame.Display().SetMinimap(minimap->IsChecked());
        if (sidebar->IsEnabled() && frame.m_AuiManager.GetPane("workspace").IsShown() != sidebar->IsChecked())
            frame.ExecuteCommand("menuSideBar");
        if (config.ReadLong("/MadEdit/DiffBase", 0) != diffBase->GetSelection())
            frame.Changes()->SetSource(MadRevision::Source(diffBase->GetSelection()));
    }
};

void MadOptionsDialog::AddTool(wxWindow *page, const wxString &command, wxSizer *row)
{
    auto *open = new wxButton(page, wxID_ANY, TopicTitle(command));
    open->SetName(command);
    open->Bind(wxEVT_BUTTON, [this, command](wxCommandEvent &) {
        if (!ValidateNumbers()) return;
        m_NextCommand = command;
        EndModal(wxID_OK);
    });
    (row ? row : page->GetSizer())->Add(open, 0, wxALL, FromDIP(5));
}

void MadOptionsDialog::CreatePreferences()
{
    WxNoteBookPage1 = AddPage(_("General"));
    auto combo = [](wxWindow *page, const wxString &key) {
        auto *input = new wxComboBox(page, wxID_ANY, {}, wxDefaultPosition, page->FromDIP(wxSize(165, -1)),
                                     0, nullptr, wxCB_READONLY);
        FieldRow(page, key, input);
        return input;
    };
    WxComboBoxLanguage = combo(WxNoteBookPage1, "Language");
    WxCheckBoxSingleInstance = Check(WxNoteBookPage1, "SingleInstance");
    WxCheckBoxDoNotSaveSettings = Check(WxNoteBookPage1, "DoNotSaveSettings");
#ifdef __WXMSW__
    WxCheckBoxRightClickMenu = Check(WxNoteBookPage1, "RightClickMenu");
#endif

    m_Appearance = new MadAppearancePage(WxNotebook1, *g_MainFrame, *m_PerformancePage);
    WxNotebook1->AddPage(m_Appearance, _("Appearance and display"));
    using F = MadSettings;
    auto *edit = AddPage(_("Edit"));
    WxNoteBookPage2 = edit;
    const int gap = FromDIP(6);
    Heading(edit, _("Tab and indentation"));
    auto *actions = new wxBoxSizer(wxHORIZONTAL);
    actions->Add(new wxStaticText(edit, wxID_ANY, _("User defaults")), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
    m_Overrides = new wxButton(edit, wxID_ANY, _("Editing Settings..."));
    m_Overrides->SetName("EditingSettings");
    m_Overrides->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
        auto candidate = m_Editing;
        if (!ValidateNumbers() || !ReadEditing(candidate.layers)) return;
        if (candidate.Edit(*this))
        {
            m_Editing.layers = candidate.layers;
            LoadEditing();
        }
    });
    actions->Add(m_Overrides, 0, wxRIGHT, gap);
    auto *reset = new wxButton(edit, wxID_ANY, _("Reset editing defaults"));
    reset->SetName("ResetEditingDefaults");
    reset->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
        if (!MadDialog::Confirm(this, _("Reset personal indentation, character pairing and trim-on-save settings? Other layers and wrapping will be kept."))) return;
        m_Editing.layers.user = {};
        LoadEditing();
    });
    actions->Add(reset);
    AddRow(edit, actions);
    m_Sources = new wxStaticText(edit, wxID_ANY, {});
    m_Sources->SetName("EffectiveSettings");
    edit->GetSizer()->Add(m_Sources, 0, wxALL, gap);
    WxEditTabColumns = Number(edit, F::Key(F::TabColumns), 70);
    WxEditIndentColumns = Number(edit, F::Key(F::IndentColumns), 70);
    WxCheckBoxTabOrSpaces = Check(edit, F::Key(F::Spaces));
    WxCheckBoxAutoIndent = Check(edit, F::Key(F::AutoIndent));
    edit->GetSizer()->Add(new wxStaticText(edit, wxID_ANY, _("Shift+Enter skips indentation for one line.")),
                          0, wxLEFT | wxBOTTOM, gap * 2);
    WxCheckBoxAutoCompletePair = Check(edit, F::Key(F::CompletePair));
    auto *trim = new wxBoxSizer(wxHORIZONTAL);
    m_TrimOnSave = Check(edit, F::Key(F::TrimOnSave), trim);
    m_TrimScope = new wxChoice(edit, wxID_ANY);
    m_TrimScope->SetName("TrimScope");
    m_TrimScope->Append(F::ValueLabel(F::TrimOnSave, 1));
    m_TrimScope->Append(F::ValueLabel(F::TrimOnSave, 2));
    m_TrimOnSave->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent &) {
        m_TrimScope->Enable(m_TrimOnSave->IsChecked());
    });
    trim->Add(m_TrimScope, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, gap);
    AddRow(edit, trim);
    Heading(edit, wxMenuItem::GetLabelText(_("&Word Wrap")));
    WxEditMaxColumns = Number(edit, "MaxColumns");
    WxEditMaxLineLength = Number(edit, "MaxLineLength");

    auto *input = AddPage(_("Input and clipboard"));
    WxCheckBoxRecordCaretMovements = Check(input, "RecordCaretMovements");
    WxCheckBoxMouseSelectToCopy = Check(input, "MouseSelectToCopy");
    WxRequireCtrl = Check(input, "MouseSelectToCopyWithCtrlKey");
    WxCheckBoxMiddleMouseToPaste = Check(input, "MiddleMouseToPaste");
    WxEditDateTime = new wxTextCtrl(input, wxID_ANY, {}, wxDefaultPosition, FromDIP(wxSize(225, -1)));
    auto *date = FieldRow(input, "DateTimeFormat", WxEditDateTime);
    WxButtonDateTime = new wxButton(input, ID_WXBUTTONDATETIME, _(">>"), wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
    date->Add(WxButtonDateTime, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, gap);
    WxCheckBoxDateTimeInEnglish = Check(input, "DateTimeInEnglish");

    auto *files = AddPage(_("Files and encoding"));
    WxComboBoxEncoding = combo(files, "DefaultEncoding");
    WxComboBoxEncoding->SetToolTip(_("Use this encoding to create new file or when MadEdit Nova cannot determine the encoding of old file"));
    WxEditMaxSizeToLoad = Number(files, "MaxSizeToLoad");
    WxEditMaxTextFileSize = Number(files, "MaxTextFileSize");
    auto *session = AddPage(_("Session and recovery"));
    WxCheckBoxReloadFiles = Check(session, "ReloadFiles");
    WxCheckBoxHotExit = Check(session, "HotExit");
    WxCheckBoxRestoreCaretPos = Check(session, "RestoreCaretPos");
    m_PerformancePage->Mirror(session, MadFeature::PeriodicRecovery);
    m_Appearance->AddWorkspace(AddPage(_("Workspace and Git")), *m_PerformancePage);

    auto *tools = AddPage(_("Fonts and tools"));
    m_PerformancePage->Mirror(tools, MadFeature::ExternalCommands);
    Heading(tools, _("Apply changes and open"));
    AddTool(tools, "menuSetFont");
    AddTool(tools, "menuHighlighting");
    AddTool(tools, "menuConfigureExternal");
    m_PerformancePage->SetExternalTool(tools->FindWindow("menuConfigureExternal"));
#ifdef __WXMSW__
    AddTool(tools, "menuFileAssociation");
#endif
}

bool MadOptionsDialog::ValidateNumbers()
{
    for (auto *input : {WxEditMaxSizeToLoad, WxEditMaxTextFileSize, WxEditMaxLineLength, WxEditMaxColumns,
                        WxEditTabColumns, WxEditIndentColumns})
    {
        const auto key = input->GetName();
        long value;
        bool valid;
        if (input == WxEditTabColumns || input == WxEditIndentColumns)
            valid = MadSettings::Parse(input->GetValue(), input == WxEditTabColumns ?
                        MadSettings::TabColumns : MadSettings::IndentColumns, value);
        else
            valid = input->GetValue().ToLong(&value) &&
                    value >= (input == WxEditMaxLineLength ? 80 : input == WxEditMaxColumns ? 1 : 0);
        if (!valid)
        {
            OpenTopic(key);
            input->SelectAll();
            wxLogError(_("Invalid value of \"%s\""), TopicTitle(key).c_str());
            return false;
        }
    }
    return true;
}

// filter '&' and '.'
wxString FilterChar(const wxChar *ws)
{
    wxString str;
    wxChar wc;

    while((wc=*ws) != wxT('\0'))
    {
        if(wc!=wxT('&') && wc!=wxT('.'))
        {
            str << wc;
        }
        ++ws;
    }

    return str;
}

void MadOptionsDialog::CreateGUIControls(void)
{
    //do not set FontName, it is not exist on all platforms
    #define wxFont(p0,p1,p2,p3,p4,p5) wxFont(wxDEFAULT,wxDEFAULT,p2,p3,p4)

    //Do not add custom Code here
    //wx-devcpp designer will remove them.
    //Add the custom code before or after the Blocks
    ////GUI Items Creation Start

	WxBoxSizer1 = new wxBoxSizer(wxVERTICAL);
	this->SetSizer(WxBoxSizer1);
	this->SetAutoLayout(true);

    CreateNavigation();
    m_PerformancePage = new MadPerformancePage(WxNotebook1);
    CreatePreferences();
    WxNotebook1->AddPage(m_PerformancePage, _("Performance"));
    WxNoteBookPage3 = AddPage(_("Print"));
	WxBoxSizer14 = new wxBoxSizer(wxHORIZONTAL);
    WxNoteBookPage3->GetSizer()->Add(WxBoxSizer14, 1, wxEXPAND);
	WxNoteBookPage3->SetAutoLayout(true);

	WxBoxSizer15 = new wxBoxSizer(wxVERTICAL);
	WxBoxSizer14->Add(WxBoxSizer15, 0, wxALIGN_LEFT | wxALL, 2);

	wxStaticBox* WxStaticBoxSizer1_StaticBoxObj = new wxStaticBox(WxNoteBookPage3, wxID_ANY, _("Text Mode"));
	WxStaticBoxSizer1 = new wxStaticBoxSizer(WxStaticBoxSizer1_StaticBoxObj, wxVERTICAL);
	WxBoxSizer15->Add(WxStaticBoxSizer1, 0, wxALIGN_LEFT | wxALL, 4);

	WxCheckBoxPrintSyntax = new wxCheckBox(WxStaticBoxSizer1_StaticBoxObj, ID_WXCHECKBOXPRINTSYNTAX, _("Print Syntax Highlighter"), wxPoint(6, 16), wxSize(150, 17), 0, wxDefaultValidator, _("WxCheckBoxPrintSyntax"));
	WxCheckBoxPrintSyntax->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxStaticBoxSizer1->Add(WxCheckBoxPrintSyntax,0,wxALIGN_LEFT | wxALL,1);

	WxCheckBoxPrintLineNumber = new wxCheckBox(WxStaticBoxSizer1_StaticBoxObj, ID_WXCHECKBOXPRINTLINENUMBER, _("Print Line Number"), wxPoint(6, 35), wxSize(150, 17), 0, wxDefaultValidator, _("WxCheckBoxPrintLineNumber"));
	WxCheckBoxPrintLineNumber->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxStaticBoxSizer1->Add(WxCheckBoxPrintLineNumber,0,wxALIGN_LEFT | wxALL,1);

	WxCheckBoxPrintEndOfLine = new wxCheckBox(WxStaticBoxSizer1_StaticBoxObj, ID_WXCHECKBOXPRINTENDOFLINE, _("Print End of Line"), wxPoint(6, 54), wxSize(150, 17), 0, wxDefaultValidator, _("WxCheckBoxPrintEndOfLine"));
	WxCheckBoxPrintEndOfLine->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxStaticBoxSizer1->Add(WxCheckBoxPrintEndOfLine,0,wxALIGN_LEFT | wxALL,1);

	WxCheckBoxPrintTabChar = new wxCheckBox(WxStaticBoxSizer1_StaticBoxObj, ID_WXCHECKBOXPRINTTABCHAR, _("Print Tab Char"), wxPoint(6, 73), wxSize(150, 17), 0, wxDefaultValidator, _("WxCheckBoxPrintTabChar"));
	WxCheckBoxPrintTabChar->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxStaticBoxSizer1->Add(WxCheckBoxPrintTabChar,0,wxALIGN_LEFT | wxALL,1);

	WxCheckBoxPrintSpaceChar = new wxCheckBox(WxStaticBoxSizer1_StaticBoxObj, ID_WXCHECKBOXPRINTSPACECHAR, _("Print Space Char"), wxPoint(6, 92), wxSize(150, 17), 0, wxDefaultValidator, _("WxCheckBoxPrintSpaceChar"));
	WxCheckBoxPrintSpaceChar->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxStaticBoxSizer1->Add(WxCheckBoxPrintSpaceChar,0,wxALIGN_LEFT | wxALL,1);

	wxStaticBox* WxStaticBoxSizer2_StaticBoxObj = new wxStaticBox(WxNoteBookPage3, wxID_ANY, _("Hex Mode"));
	WxStaticBoxSizer2 = new wxStaticBoxSizer(WxStaticBoxSizer2_StaticBoxObj, wxHORIZONTAL);
	WxBoxSizer15->Add(WxStaticBoxSizer2, 0, wxALIGN_LEFT | wxALL, 4);

	wxArrayString arrayStringFor_WxRadioBoxPrintOffset;
	arrayStringFor_WxRadioBoxPrintOffset.Add(_("None"));
	arrayStringFor_WxRadioBoxPrintOffset.Add(_("First Page Only"));
	arrayStringFor_WxRadioBoxPrintOffset.Add(_("Every Page"));
	WxRadioBoxPrintOffset = new wxRadioBox(WxStaticBoxSizer2_StaticBoxObj, ID_WXRADIOBOXPRINTOFFSET, _("Print Offset Header"), wxPoint(6, 16), wxSize(150, 130), arrayStringFor_WxRadioBoxPrintOffset, 1, wxRA_SPECIFY_COLS, wxDefaultValidator, _("WxRadioBoxPrintOffset"));
	WxRadioBoxPrintOffset->SetSelection(0);
	WxRadioBoxPrintOffset->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxStaticBoxSizer2->Add(WxRadioBoxPrintOffset,1,wxALIGN_LEFT | wxALL,1);

	WxBoxSizer16 = new wxBoxSizer(wxVERTICAL);
	WxBoxSizer14->Add(WxBoxSizer16, 1, wxEXPAND | wxALL, 2);

	wxStaticBox* WxStaticBoxSizer3_StaticBoxObj = new wxStaticBox(WxNoteBookPage3, wxID_ANY, _("Page Header"));
	WxStaticBoxSizer3 = new wxStaticBoxSizer(WxStaticBoxSizer3_StaticBoxObj, wxVERTICAL);
	WxBoxSizer16->Add(WxStaticBoxSizer3, 1, wxEXPAND | wxALL, 4);

	WxCheckBoxPrintPageHeader = new wxCheckBox(WxStaticBoxSizer3_StaticBoxObj, ID_WXCHECKBOXPRINTPAGEHEADER, _("Print Page Header"), wxPoint(86, 16), wxSize(150, 17), 0, wxDefaultValidator, _("WxCheckBoxPrintPageHeader"));
	WxCheckBoxPrintPageHeader->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxStaticBoxSizer3->Add(WxCheckBoxPrintPageHeader,0,wxALIGN_LEFT | wxALL,1);

	WxFlexGridSizer1 = new wxFlexGridSizer(0, 3, 0, 0);
	WxStaticBoxSizer3->Add(WxFlexGridSizer1, 1, wxEXPAND | wxALL, 2);

	WxStaticText7 = new wxStaticText(WxStaticBoxSizer3_StaticBoxObj, ID_WXSTATICTEXT7, _("Left:"), wxPoint(8, 5), wxDefaultSize, 0, _("WxStaticText7"));
	WxStaticText7->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxStaticText7,0,wxALIGN_RIGHT | wxALL,2);

	WxEditHeaderLeft = new wxTextCtrl(WxStaticBoxSizer3_StaticBoxObj, ID_WXEDITHEADERLEFT, _(""), wxPoint(44, 3), wxSize(240, 21), 0, wxDefaultValidator, _("WxEditHeaderLeft"));
	WxEditHeaderLeft->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxEditHeaderLeft,0,0 | wxALL,2);

	WxButton1 = new wxButton(WxStaticBoxSizer3_StaticBoxObj, ID_WXBUTTON1, _(">>"), wxPoint(287, 1), wxDefaultSize, wxBU_EXACTFIT, wxDefaultValidator, _("WxButton1"));
	WxButton1->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxButton1,0,wxALIGN_LEFT | wxALL,1);

	WxStaticText8 = new wxStaticText(WxStaticBoxSizer3_StaticBoxObj, ID_WXSTATICTEXT8, _("Center:"), wxPoint(2, 32), wxDefaultSize, 0, _("WxStaticText8"));
	WxStaticText8->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxStaticText8,0,wxALIGN_RIGHT | wxALL,2);

	WxEditHeaderCenter = new wxTextCtrl(WxStaticBoxSizer3_StaticBoxObj, ID_WXEDITHEADERCENTER, _(""), wxPoint(44, 30), wxSize(240, 21), 0, wxDefaultValidator, _("WxEditHeaderCenter"));
	WxEditHeaderCenter->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxEditHeaderCenter,0,0 | wxALL,2);

	WxButton2 = new wxButton(WxStaticBoxSizer3_StaticBoxObj, ID_WXBUTTON2, _(">>"), wxPoint(287, 28), wxDefaultSize, wxBU_EXACTFIT, wxDefaultValidator, _("WxButton2"));
	WxButton2->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxButton2,0,wxALIGN_LEFT | wxALL,1);

	WxStaticText9 = new wxStaticText(WxStaticBoxSizer3_StaticBoxObj, ID_WXSTATICTEXT9, _("Right:"), wxPoint(5, 59), wxDefaultSize, 0, _("WxStaticText9"));
	WxStaticText9->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxStaticText9,0,wxALIGN_RIGHT | wxALL,2);

	WxEditHeaderRight = new wxTextCtrl(WxStaticBoxSizer3_StaticBoxObj, ID_WXEDITHEADERRIGHT, _(""), wxPoint(44, 57), wxSize(240, 21), 0, wxDefaultValidator, _("WxEditHeaderRight"));
	WxEditHeaderRight->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxEditHeaderRight,0,0 | wxALL,2);

	WxButton3 = new wxButton(WxStaticBoxSizer3_StaticBoxObj, ID_WXBUTTON3, _(">>"), wxPoint(287, 55), wxDefaultSize, wxBU_EXACTFIT, wxDefaultValidator, _("WxButton3"));
	WxButton3->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer1->Add(WxButton3,0,wxALIGN_LEFT | wxALL,1);

	wxStaticBox* WxStaticBoxSizer4_StaticBoxObj = new wxStaticBox(WxNoteBookPage3, wxID_ANY, _("Page Footer"));
	WxStaticBoxSizer4 = new wxStaticBoxSizer(WxStaticBoxSizer4_StaticBoxObj, wxVERTICAL);
	WxBoxSizer16->Add(WxStaticBoxSizer4, 1, wxEXPAND | wxALL, 4);

	WxCheckBoxPrintPageFooter = new wxCheckBox(WxStaticBoxSizer4_StaticBoxObj, ID_WXCHECKBOXPRINTPAGEFOOTER, _("Print Page Footer"), wxPoint(86, 16), wxSize(150, 17), 0, wxDefaultValidator, _("WxCheckBoxPrintPageFooter"));
	WxCheckBoxPrintPageFooter->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxStaticBoxSizer4->Add(WxCheckBoxPrintPageFooter,0,wxALIGN_LEFT | wxALL,1);

	WxFlexGridSizer2 = new wxFlexGridSizer(0, 3, 0, 0);
	WxStaticBoxSizer4->Add(WxFlexGridSizer2, 1, wxEXPAND | wxALL, 2);

	WxStaticText10 = new wxStaticText(WxStaticBoxSizer4_StaticBoxObj, ID_WXSTATICTEXT7, _("Left:"), wxPoint(8, 5), wxDefaultSize, 0, _("WxStaticText10"));
	WxStaticText10->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxStaticText10,0,wxALIGN_RIGHT | wxALL,2);

	WxEditFooterLeft = new wxTextCtrl(WxStaticBoxSizer4_StaticBoxObj, ID_WXEDITHEADERLEFT, _(""), wxPoint(44, 3), wxSize(240, 21), 0, wxDefaultValidator, _("WxEditFooterLeft"));
	WxEditFooterLeft->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxEditFooterLeft,0,0 | wxALL,2);

	WxButton4 = new wxButton(WxStaticBoxSizer4_StaticBoxObj, ID_WXBUTTON4, _(">>"), wxPoint(287, 1), wxDefaultSize, wxBU_EXACTFIT, wxDefaultValidator, _("WxButton4"));
	WxButton4->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxButton4,0,wxALIGN_LEFT | wxALL,1);

	WxStaticText11 = new wxStaticText(WxStaticBoxSizer4_StaticBoxObj, ID_WXSTATICTEXT8, _("Center:"), wxPoint(2, 32), wxDefaultSize, 0, _("WxStaticText11"));
	WxStaticText11->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxStaticText11,0,wxALIGN_RIGHT | wxALL,2);

	WxEditFooterCenter = new wxTextCtrl(WxStaticBoxSizer4_StaticBoxObj, ID_WXEDITHEADERCENTER, _(""), wxPoint(44, 30), wxSize(240, 21), 0, wxDefaultValidator, _("WxEditFooterCenter"));
	WxEditFooterCenter->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxEditFooterCenter,0,0 | wxALL,2);

	WxButton5 = new wxButton(WxStaticBoxSizer4_StaticBoxObj, ID_WXBUTTON5, _(">>"), wxPoint(287, 28), wxDefaultSize, wxBU_EXACTFIT, wxDefaultValidator, _("WxButton5"));
	WxButton5->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxButton5,0,wxALIGN_LEFT | wxALL,1);

	WxStaticText12 = new wxStaticText(WxStaticBoxSizer4_StaticBoxObj, ID_WXSTATICTEXT9, _("Right:"), wxPoint(5, 59), wxDefaultSize, 0, _("WxStaticText12"));
	WxStaticText12->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxStaticText12,0,wxALIGN_RIGHT | wxALL,2);

	WxEditFooterRight = new wxTextCtrl(WxStaticBoxSizer4_StaticBoxObj, ID_WXEDITHEADERRIGHT, _(""), wxPoint(44, 57), wxSize(240, 21), 0, wxDefaultValidator, _("WxEditFooterRight"));
	WxEditFooterRight->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxEditFooterRight,0,0 | wxALL,2);

	WxButton6 = new wxButton(WxStaticBoxSizer4_StaticBoxObj, ID_WXBUTTON6, _(">>"), wxPoint(287, 55), wxDefaultSize, wxBU_EXACTFIT, wxDefaultValidator, _("WxButton6"));
	WxButton6->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxFlexGridSizer2->Add(WxButton6,0,wxALIGN_LEFT | wxALL,1);

    WxNoteBookPage4 = AddPage(_("Keys"));
    m_NavigationKeys = Check(WxNoteBookPage4, "menuSublimeNavigation");
    auto *shortcuts = new wxBoxSizer(wxHORIZONTAL);
    shortcuts->Add(new wxStaticText(WxNoteBookPage4, wxID_ANY, _("Apply changes and open")), 0,
                   wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(6));
    AddTool(WxNoteBookPage4, "menuContextShortcuts", shortcuts);
    AddRow(WxNoteBookPage4, shortcuts);
	WxBoxSizer18 = new wxBoxSizer(wxHORIZONTAL);
    WxNoteBookPage4->GetSizer()->Add(WxBoxSizer18, 1, wxEXPAND);
	WxNoteBookPage4->SetAutoLayout(true);

	WxBoxSizer19 = new wxBoxSizer(wxHORIZONTAL);
	WxBoxSizer18->Add(WxBoxSizer19, 2, wxEXPAND | wxALL, 4);

	WxTreeCtrl1 = new wxTreeCtrl(WxNoteBookPage4, ID_WXTREECTRL1, wxPoint(3, 3), wxSize(250, 240), wxTR_HAS_BUTTONS | wxTR_DEFAULT_STYLE, wxDefaultValidator, _("WxTreeCtrl1"));
	WxTreeCtrl1->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer19->Add(WxTreeCtrl1,1,wxEXPAND | wxALL,3);

	WxBoxSizer20 = new wxBoxSizer(wxVERTICAL);
	WxBoxSizer18->Add(WxBoxSizer20, 3, wxEXPAND | wxALL, 2);

	WxBoxSizer24 = new wxBoxSizer(wxHORIZONTAL);
	WxBoxSizer20->Add(WxBoxSizer24, 0, wxEXPAND | wxALL, 2);

	WxStaticTextCommandHint = new wxStaticText(WxNoteBookPage4, ID_WXSTATICTEXTCOMMANDHINT, _("Hint:"), wxPoint(5, 7), wxDefaultSize, 0, _("WxStaticTextCommandHint"));
	WxStaticTextCommandHint->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer24->Add(WxStaticTextCommandHint,0,wxALIGN_LEFT | wxALL,5);

	WxEditCommandHint = new wxTextCtrl(WxNoteBookPage4, ID_WXEDITHINT, _(""), wxPoint(41, 5), wxSize(300, 21), wxTE_READONLY, wxDefaultValidator, _("WxEditCommandHint"));
	WxEditCommandHint->SetBackgroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));
	WxEditCommandHint->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer24->Add(WxEditCommandHint,1,wxEXPAND | wxALL,5);

	WxBoxSizer21 = new wxBoxSizer(wxHORIZONTAL);
	WxBoxSizer20->Add(WxBoxSizer21, 1, wxEXPAND | wxALL, 2);

	WxBoxSizer22 = new wxBoxSizer(wxVERTICAL);
	WxBoxSizer21->Add(WxBoxSizer22, 0, wxEXPAND | wxALL, 2);

	WxStaticText14 = new wxStaticText(WxNoteBookPage4, ID_WXSTATICTEXT14, _("Assigned Keys:"), wxPoint(34, 5), wxDefaultSize, 0, _("WxStaticText14"));
	WxStaticText14->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer22->Add(WxStaticText14,0,wxALIGN_LEFT | wxALL,5);

	wxArrayString arrayStringFor_WxListBoxKeys;
	WxListBoxKeys = new wxListBox(WxNoteBookPage4, ID_WXLISTBOXKEYS, wxPoint(2, 29), wxSize(140, 200), arrayStringFor_WxListBoxKeys, wxLB_SINGLE);
	WxListBoxKeys->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer22->Add(WxListBoxKeys,1,wxEXPAND | wxALL,2);

	WxBoxSizer25 = new wxBoxSizer(wxVERTICAL);
	WxBoxSizer21->Add(WxBoxSizer25, 5, wxEXPAND | wxALL, 1);

	WxStaticText15 = new wxStaticText(WxNoteBookPage4, ID_WXSTATICTEXT15, _("New Key:"), wxPoint(70, 5), wxDefaultSize, 0, _("WxStaticText15"));
	WxStaticText15->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer25->Add(WxStaticText15,0,wxALIGN_LEFT | wxALL,5);

	WxEditKey = new KeyTextCtrl(WxNoteBookPage4, ID_WXEDITKEY, _(""), wxPoint(5, 32), wxSize(180, 21), wxWANTS_CHARS | wxTE_PROCESS_TAB, wxDefaultValidator, _("WxEditKey"));
	WxEditKey->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer25->Add(WxEditKey,0,wxEXPAND | wxALL,5);

	WxEditKeyHint = new wxTextCtrl(WxNoteBookPage4, ID_WXEDITKEYHINT, _(""), wxPoint(5, 63), wxSize(180, 21), wxTE_READONLY, wxDefaultValidator, _("WxEditKeyHint"));
	WxEditKeyHint->SetBackgroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));
	WxEditKeyHint->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer25->Add(WxEditKeyHint,1,wxEXPAND | wxALL,5);

	WxButtonAddKey = new wxButton(WxNoteBookPage4, ID_WXBUTTONADDKEY, _("<== Add Key"), wxPoint(15, 94), wxSize(160, 28), 0, wxDefaultValidator, _("WxButtonAddKey"));
	WxButtonAddKey->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer25->Add(WxButtonAddKey,0,wxALIGN_LEFT | wxALL,5);

	WxButtonDeleteKey = new wxButton(WxNoteBookPage4, ID_WXBUTTONDELETEKEY, _("==> Delete Key"), wxPoint(15, 132), wxSize(160, 28), 0, wxDefaultValidator, _("WxButtonDeleteKey"));
	WxButtonDeleteKey->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer25->Add(WxButtonDeleteKey,0,wxALIGN_LEFT | wxALL,5);

	WxButtonShowInMenu = new wxButton(WxNoteBookPage4, ID_WXBUTTONSHOWINMENU, _("Show the Key in Menu"), wxPoint(15, 170), wxSize(160, 28), 0, wxDefaultValidator, _("WxButtonShowInMenu"));
	WxButtonShowInMenu->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer25->Add(WxButtonShowInMenu,0,wxALIGN_LEFT | wxALL,5);

	WxBoxSizer26 = new wxBoxSizer(wxHORIZONTAL);
	WxBoxSizer20->Add(WxBoxSizer26, 0, wxALIGN_LEFT | wxALL, 2);

	WxCheckBoxResetAllKeys = new wxCheckBox(WxNoteBookPage4, ID_WXCHECKBOXRESETALLKEYS, _("Reset all keys to default (must restart MadEdit Nova)"), wxPoint(5, 5), wxSize(250, 17), 0, wxDefaultValidator, _("WxCheckBoxResetAllKeys"));
	WxCheckBoxResetAllKeys->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer26->Add(WxCheckBoxResetAllKeys,0,wxALIGN_LEFT | wxALL,5);

	WxBoxSizer2 = new wxBoxSizer(wxHORIZONTAL);
    WxBoxSizer1->Add(WxBoxSizer2, 0, wxALIGN_RIGHT | wxRIGHT | wxBOTTOM, FromDIP(8));

	WxButtonOK = new wxButton(this, ID_WXBUTTONOK, _("&OK"), wxPoint(6, 6), wxSize(85, 30), 0, wxDefaultValidator, _("WxButtonOK"));
	WxButtonOK->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer2->Add(WxButtonOK,0,wxALIGN_CENTER | wxALL,5);

	WxButtonCancel = new wxButton(this, ID_WXBUTTONCANCEL, _("&Cancel"), wxPoint(100, 5), wxSize(90, 30), 0, wxDefaultValidator, _("WxButtonCancel"));
	WxButtonCancel->SetFont(wxFont(8, wxSWISS, wxNORMAL, wxNORMAL, false, _("MS Sans Serif")));
	WxBoxSizer2->Add(WxButtonCancel,0,wxALIGN_CENTER | wxALL,5);

	WxPopupMenuPrintMark = new wxMenu(_(""));WxPopupMenuPrintMark->Append(ID_MNU_MENUITEM1_1110, _("[%f] &File Name"), _(""), wxITEM_NORMAL);
	WxPopupMenuPrintMark->Append(ID_MNU___P__PATHNAME_1111, _("[%p] &Path Name"), _(""), wxITEM_NORMAL);
	WxPopupMenuPrintMark->AppendSeparator();
	WxPopupMenuPrintMark->Append(ID_MNU___N_PAGE_NUMBER_1113, _("[%n] Page &Number"), _(""), wxITEM_NORMAL);
	WxPopupMenuPrintMark->Append(ID_MNU___S__TOTALPAGES_1114, _("[%s] Total Page&s"), _(""), wxITEM_NORMAL);
	WxPopupMenuPrintMark->AppendSeparator();
	WxPopupMenuPrintMark->Append(ID_MNU___D__DATE_1116, _("[%d] &Date"), _(""), wxITEM_NORMAL);
	WxPopupMenuPrintMark->Append(ID_MNU___T__TIME_1117, _("[%t] &Time"), _(""), wxITEM_NORMAL);

	WxPopupMenuDateTimeMark = new wxMenu(_(""));WxPopupMenuDateTimeMark->Append(ID_MNU___Y__M__D_I__M__S_P_2007_02_2408_30_55AM_1191, _("[%Y/%m/%d %I:%M:%S %p] 2007/02/24 08:30:55 AM"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___D__M__Y_24_02_2007_1192, _("[%d/%m/%Y] 24/02/2007"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___A__D_B_Y_H__M__S_Z_RFC822TIMESTAMP_1195, _("[%a, %d %b %Y %H:%M:%S %z] RFC822 timestamp"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->AppendSeparator();
	WxPopupMenuDateTimeMark->Append(ID_MNU_MENUITEM1_1170, _("[%a] Abbreviated weekday name"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___A_FULLWEEKDAYNAME_1171, _("[%A] Full weekday name"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___B_ABBREVIATEDMONTHNAME_1172, _("[%b] Abbreviated month name"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___B_FULLMONTHNAME_1173, _("[%B] Full month name"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___C_DATEANDTIMEREPRESENTATIONAPPROPRIATEFORLOCALE_1174, _("[%c] Date and time representation appropriate for locale"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___D_DAYOFMONTHASDECIMALNUMBER_01_31__1175, _("[%d] Day of month as decimal number (01 - 31)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___H_HOURIN24_HOURFORMAT_00_23__1176, _("[%H] Hour in 24-hour format (00 - 23)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___I_HOURIN12_HOURFORMAT_01_12__1177, _("[%I] Hour in 12-hour format (01 - 12)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___J_DAYOFYEARASDECIMALNUMBER_001_366__1178, _("[%j] Day of year as decimal number (001 - 366)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___M_MONTHASDECIMALNUMBER_01_12__1179, _("[%m] Month as decimal number (01 - 12)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___M_MINUTEASDECIMALNUMBER_00_59__1180, _("[%M] Minute as decimal number (00 - 59)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___P_CURRENTLOCALESA_M__P_M_INDICATORFOR12_HOURCLOCK_1181, _("[%p] Current locale's A.M./P.M. indicator for 12-hour clock"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___S_SECONDASDECIMALNUMBER_00_59__1182, _("[%S] Second as decimal number (00 - 59)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___U_WEEKOFYEARASDECIMALNUMBER_WITHSUNDAYASFIRSTDAYOFWEEK_00_53__1183, _("[%U] Week of year as decimal number, with Sunday as first day of week (00 - 53)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___W_WEEKDAYASDECIMALNUMBER_0_6_SUNDAYIS0__1184, _("[%w] Weekday as decimal number (0 - 6; Sunday is 0)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___W_WEEKOFYEARASDECIMALNUMBER_WITHMONDAYASFIRSTDAYOFWEEK_00_53__1185, _("[%W] Week of year as decimal number, with Monday as first day of week (00 - 53)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___X_DATEREPRESENTATIONFORCURRENTLOCALE_1186, _("[%x] Date representation for current locale"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___X_TIMEREPRESENTATIONFORCURRENTLOCALE_1187, _("[%X] Time representation for current locale"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___Y_YEARWITHOUTCENTURY_ASDECIMALNUMBER_00_99__1188, _("[%y] Year without century, as decimal number (00 - 99)"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___Y_YEARWITHCENTURY_ASDECIMALNUMBER_1189, _("[%Y] Year with century, as decimal number"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___Z_TIME_ZONENAME_1193, _("[%z] Time-zone name"), _(""), wxITEM_NORMAL);
	WxPopupMenuDateTimeMark->Append(ID_MNU___Z_TIME_ZONEABBREVIATION_1194, _("[%Z] Time-zone abbreviation"), _(""), wxITEM_NORMAL);

	SetTitle(_("Options"));
	SetIcon(wxNullIcon);
	
    ////GUI Items Creation End

    //restore wxFont
    #undef wxFont

    wxString systemenc(_("System Default"));
    WxComboBoxEncoding->Append(systemenc);
    size_t cnt=MadEncoding::GetEncodingsCount();
    size_t i;
    for(i=0; i<cnt; i++)
    {
        WxComboBoxEncoding->Append(MadEncoding::GetEncodingName(i));//enc+des);
    }
    WxComboBoxEncoding->SetValue(systemenc);

    for(i=0; i<g_LanguageCount; i++)
    {
        WxComboBoxLanguage->Append(wxString(g_LanguageString[i]));
    }
    WxComboBoxLanguage->SetValue(wxString(g_LanguageString[0]));

    ResizeItem(WxStaticBoxSizer1, WxCheckBoxPrintSyntax, 25, 4);
    ResizeItem(WxStaticBoxSizer1, WxCheckBoxPrintLineNumber, 25, 4);
    ResizeItem(WxStaticBoxSizer1, WxCheckBoxPrintEndOfLine, 25, 4);
    ResizeItem(WxStaticBoxSizer1, WxCheckBoxPrintTabChar, 25, 4);
    ResizeItem(WxStaticBoxSizer1, WxCheckBoxPrintSpaceChar, 25, 4);

    int strx=0, stry=0;
    wxString str=WxRadioBoxPrintOffset->GetLabel();
    WxRadioBoxPrintOffset->GetTextExtent(str, &strx, &stry);
    for(i=0;i<WxRadioBoxPrintOffset->GetCount();i++)
    {
        int x;
        str=WxRadioBoxPrintOffset->GetString((unsigned int)i);
        WxRadioBoxPrintOffset->GetTextExtent(str, &x, &stry);
        if(x>strx) strx=x;
    }
    stry = (stry *((int)WxRadioBoxPrintOffset->GetCount()+2))*4/3;
    WxRadioBoxPrintOffset->SetSize(strx+=25, stry);
    WxStaticBoxSizer2->SetItemMinSize(WxRadioBoxPrintOffset, strx, stry);

    ResizeItem(WxStaticBoxSizer3, WxCheckBoxPrintPageHeader, 25, 4);
    ResizeItem(WxStaticBoxSizer3, WxStaticText7, 2, 2);
    ResizeItem(WxStaticBoxSizer3, WxStaticText8, 2, 2);
    ResizeItem(WxStaticBoxSizer3, WxStaticText9, 2, 2);
    ResizeItem(WxStaticBoxSizer3, WxEditHeaderLeft, 0, 2);
    ResizeItem(WxStaticBoxSizer3, WxEditHeaderCenter, 0, 2);
    ResizeItem(WxStaticBoxSizer3, WxEditHeaderRight, 0, 2);

    ResizeItem(WxStaticBoxSizer4, WxCheckBoxPrintPageFooter, 25, 4);
    ResizeItem(WxStaticBoxSizer4, WxStaticText10, 2, 2);
    ResizeItem(WxStaticBoxSizer4, WxStaticText11, 2, 2);
    ResizeItem(WxStaticBoxSizer4, WxStaticText12, 2, 2);
    ResizeItem(WxStaticBoxSizer4, WxEditFooterLeft, 0, 2);
    ResizeItem(WxStaticBoxSizer4, WxEditFooterCenter, 0, 2);
    ResizeItem(WxStaticBoxSizer4, WxEditFooterRight, 0, 2);

    ResizeItem(WxBoxSizer22, WxStaticText14, 2, 2);
    ResizeItem(WxBoxSizer25, WxStaticText15, 2, 2);
    ResizeItem(WxBoxSizer24, WxStaticTextCommandHint, 2, 2);

    ResizeItem(WxBoxSizer26, WxCheckBoxResetAllKeys, 25, 4);


    WxCheckBoxPrintSyntax->SetName("PrintSyntax");
    WxCheckBoxPrintLineNumber->SetName("PrintLineNumber");
    WxCheckBoxPrintEndOfLine->SetName("PrintEndOfLine");
    WxCheckBoxPrintTabChar->SetName("PrintTabChar");
    WxCheckBoxPrintSpaceChar->SetName("PrintSpaceChar");
    WxRadioBoxPrintOffset->SetName("PrintOffsetHeader");
    WxCheckBoxPrintPageHeader->SetName("PrintPageHeader");
    WxCheckBoxPrintPageFooter->SetName("PrintPageFooter");
    WxTreeCtrl1->SetName("Keys");
    WxCheckBoxResetAllKeys->SetName("ResetKeys");

    // build Command Tree
    WxTreeCtrl1->SetImageList(g_MainFrame->m_ImageList);
    wxTreeItemId root=WxTreeCtrl1->AddRoot(_("Commands"));

    wxTreeItemId menuRoot=WxTreeCtrl1->AppendItem(root, _("Menu"));
    wxTreeItemId editorRoot=WxTreeCtrl1->AppendItem(root, _("Editor"));

    list<wxTreeItemId> tree_stack;
    CommandData *cd = &CommandTable[0];
    wxTreeItemId tid;

    // Menu command
    do
    {
        if(cd->menu_level==0)
        {
            tid=WxTreeCtrl1->AppendItem(menuRoot, FilterChar(wxGetTranslation(cd->text)));
            tree_stack.clear();
            tree_stack.push_back(tid);
            ++cd;
            continue;
        }
        else if(cd->menu_level < int(tree_stack.size()))
        {
            do
            {
                tree_stack.pop_back();
            }
            while(cd->menu_level < int(tree_stack.size()));
        }

        if(cd->menu_ptr != 0)
        {
            tid=WxTreeCtrl1->AppendItem(tree_stack.back(), FilterChar(wxGetTranslation(cd->text)));
            tree_stack.push_back(tid);
        }
        else if(cd->kind != wxITEM_SEPARATOR)
        {
            TreeItemData *data=new TreeItemData;
            data->cmddata=cd;
            TreeItemDataList.push_back(data);

            tid=WxTreeCtrl1->AppendItem(tree_stack.back(), FilterChar(wxGetTranslation(cd->text)), cd->image_idx, cd->image_idx, data);
            WxTreeCtrl1->SetItemBold(tid, true);
        }

        ++cd;
    }
    while(cd->menu_level>=0);

    // Editor command
    do
    {
        TreeItemData *data=new TreeItemData;
        data->cmddata=cd;
        TreeItemDataList.push_back(data);

        tid=WxTreeCtrl1->AppendItem(editorRoot, MadKeyBindings::CommandToText(cd->command), cd->image_idx, cd->image_idx, data);
        WxTreeCtrl1->SetItemBold(tid, true);
        cd++;
    }
    while(cd->command > 0);

    auto size = FromDIP(wxSize(960, 720));
    const auto area = wxDisplay(GetParent()).GetClientArea().GetSize();
    size.DecTo(area - FromDIP(wxSize(40, 60)));
    SetMinClientSize(FromDIP(wxSize(500, 315)));
    SetClientSize(size);
    CentreOnParent();
    WxButtonCancel->SetId(wxID_CANCEL);
    MadDialog::GuardUnsaved(*this, [this] { return HasUnsavedChanges(); }, WxButtonOK->GetId());
    auto *apply = new wxButton(this, wxID_APPLY);
    apply->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
        if (ValidateNumbers() && g_MainFrame->ApplyOptions()) LoadOptions();
    });
    WxBoxSizer2->Insert(0, apply, 0, wxALIGN_CENTER | wxALL, FromDIP(5));
    Layout();
}

void MadOptionsDialog::MadOptionsDialogClose(wxCloseEvent& event)
{
    // --> Don't use Close with a wxDialog,
    // use Destroy instead.

    if(event.CanVeto())
    {
        event.Veto();
        Show(false);
        return;
    }

    g_OptionsDialog=NULL;
    Destroy();
}


/*
 * MadOptionsDialogActivate
 */
void MadOptionsDialog::MadOptionsDialogActivate(wxActivateEvent& event)
{
    if(event.GetActive())
    {
        if(FindFocus()==NULL)
        {
            SetReturnCode(wxID_CANCEL);
            WxButtonCancel->SetFocus();
        }
    }

    event.Skip();
}

void MadOptionsDialog::LoadEditing()
{
    using F = MadSettings;
    const auto values = m_Editing.layers.Resolve();
    WxEditTabColumns->ChangeValue(wxString::Format("%ld", values[F::TabColumns].UserValue()));
    WxEditIndentColumns->ChangeValue(wxString::Format("%ld", values[F::IndentColumns].UserValue()));
    WxCheckBoxTabOrSpaces->SetValue(values[F::Spaces].UserValue() != 0);
    WxCheckBoxAutoIndent->SetValue(values[F::AutoIndent].UserValue() != 0);
    WxCheckBoxAutoCompletePair->SetValue(values[F::CompletePair].UserValue() != 0);
    const long trim = values[F::TrimOnSave].UserValue();
    m_TrimOnSave->SetValue(trim != 0);
    m_TrimScope->SetSelection(trim == 2 ? 1 : 0);
    m_TrimScope->Enable(trim != 0);
    m_Overrides->Enable(m_Editing.id != 0);
    wxString summary;
    for (size_t i = 0; i < values.size(); ++i)
    {
        const auto &value = values[i];
        if (value.Source() <= MadSettingScope::User) continue;
        if (summary.empty()) summary = _("Effective") + "  /  " + _("Source");
        summary += "\n" + wxGetTranslation(F::Describe(i).label) + "   " +
                   F::ValueLabel(i, value.Value()) + "  /  " + F::SourceLabel(value.Source());
    }
    m_Sources->SetLabelText(summary);
    m_Sources->Show(!summary.empty());
    WxNoteBookPage2->Layout();
    static_cast<wxScrolledWindow *>(WxNoteBookPage2)->FitInside();
}

bool MadOptionsDialog::ReadEditing(MadSettings::Layers &layers) const
{
    using F = MadSettings;
    std::array<long, F::Count> input{};
    if (!F::Parse(WxEditTabColumns->GetValue(), F::TabColumns, input[F::TabColumns]) ||
        !F::Parse(WxEditIndentColumns->GetValue(), F::IndentColumns, input[F::IndentColumns])) return false;
    input[F::Spaces] = WxCheckBoxTabOrSpaces->IsChecked();
    input[F::AutoIndent] = WxCheckBoxAutoIndent->IsChecked();
    input[F::CompletePair] = WxCheckBoxAutoCompletePair->IsChecked();
    input[F::TrimOnSave] = TrimOnSave();
    const auto values = layers.Resolve();
    const auto original = m_Editing.original.Resolve();
    for (size_t i = 0; i < input.size(); ++i)
    {
        if (input[i] == values[i].UserValue()) continue;
        // Undoing a control edit after a declined review must restore
        // inheritance as well as the displayed value.
        if (input[i] == original[i].UserValue()) layers.user[i] = m_Editing.original.user[i];
        else layers.user[i] = input[i];
    }
    return true;
}

MadOptionsDialog::Snapshot MadOptionsDialog::CaptureOptions() const
{
    // Snapshot only persisted values and session options. Search text,
    // selected categories and the shortcut input are navigation state.
    Snapshot result;
    result.text = {WxComboBoxLanguage->GetValue(), WxComboBoxEncoding->GetValue(), WxEditDateTime->GetValue(),
                   WxEditHeaderLeft->GetValue(), WxEditHeaderCenter->GetValue(), WxEditHeaderRight->GetValue(),
                   WxEditFooterLeft->GetValue(), WxEditFooterCenter->GetValue(), WxEditFooterRight->GetValue()};
    for (auto *field : {WxEditMaxSizeToLoad, WxEditMaxTextFileSize, WxEditMaxLineLength, WxEditMaxColumns})
    {
        const auto input = field->GetValue();
        long n;
        result.text.push_back(input.ToLong(&n) ? wxString::Format("%ld", n) : input);
    }
    auto &values = result.selections;
    values.reserve(64);
    for (auto *box : {WxCheckBoxSingleInstance, WxCheckBoxDoNotSaveSettings, WxCheckBoxRecordCaretMovements,
                      WxCheckBoxMouseSelectToCopy, WxRequireCtrl, WxCheckBoxMiddleMouseToPaste,
                      WxCheckBoxDateTimeInEnglish, WxCheckBoxReloadFiles, WxCheckBoxHotExit,
                      WxCheckBoxRestoreCaretPos, WxCheckBoxPrintSyntax, WxCheckBoxPrintLineNumber,
                      WxCheckBoxPrintEndOfLine, WxCheckBoxPrintTabChar, WxCheckBoxPrintSpaceChar,
                      WxCheckBoxPrintPageHeader, WxCheckBoxPrintPageFooter, WxCheckBoxResetAllKeys, m_NavigationKeys})
        values.push_back(box->IsChecked());
#ifdef __WXMSW__
    values.push_back(WxCheckBoxRightClickMenu->IsChecked());
#endif
    values.push_back(WxRadioBoxPrintOffset->GetSelection());
    m_Appearance->AppendSelections(values);
    const auto performance = PerformanceOptions();
    values.push_back(int(performance.Selection()));
    values.push_back(int(performance.Highlighting()));
    for (const auto &entry : performance.LanguageLevels())
    {
        result.text.push_back(entry.first);
        values.push_back(int(entry.second));
    }
    for (size_t i = 0; i < size_t(MadFeature::Count); ++i)
        values.push_back(performance.Selected(MadFeature(i)));
    return result;
}

bool MadOptionsDialog::HasUnsavedChanges() const
{
    auto layers = m_Editing.layers;
    if (!ReadEditing(layers) || !(layers == m_Editing.original)) return true;
    const auto current = CaptureOptions();
    if (current.text != m_OriginalOptions.text || current.selections != m_OriginalOptions.selections) return true;

    // The live bindings stay unchanged until Apply. Only the first key
    // determines the menu label. Secondary keys form an unordered set.
    for (const auto *item : ChangedTreeItemDataList)
    {
        wxArrayString original;
        MadEdit::ms_KeyBindings.GetKeys(item->cmddata->menu_id, item->cmddata->command, original);
        if (item->keys == original) continue;
        if (item->keys.size() != original.size() || item->keys[0] != original[0]) return true;
        auto keys = item->keys;
        original.Sort();
        keys.Sort();
        if (keys != original) return true;
    }
    return false;
}

bool MadOptionsDialog::ConfirmChanges()
{
    if (!ReadEditing(m_Editing.layers)) return false;
    auto warnings = m_Editing.Warnings();
    auto &config = *g_MainFrame->m_Config;
    const auto &current = g_MainFrame->Performance();
    const auto next = PerformanceOptions();
    extern bool g_DoNotSaveSettings, g_ResetAllKeys;

    if (WxCheckBoxResetAllKeys->IsChecked() && !g_ResetAllKeys)
        warnings.Add(_("Saving settings on exit will erase all custom keys, context shortcuts and navigation overrides."));
    if (WxCheckBoxDoNotSaveSettings->IsChecked() && !g_DoNotSaveSettings)
        warnings.Add(_("Skip saving settings on exit and suspend Hot Exit and periodic recovery for this session."));

    const bool hotExit = WxCheckBoxHotExit->IsChecked();
    if (hotExit != config.ReadBool("/MadEdit/HotExit", false))
        warnings.Add(hotExit ? _("Hot Exit will store unsaved text on this computer without encryption.") :
                               _("Turn off Hot Exit. Unsaved edits will no longer be kept on normal exit."));
    const auto recovery = MadFeature::PeriodicRecovery;
    if (current.Selected(recovery) != next.Selected(recovery))
        warnings.Add(next.Selected(recovery) ?
            _("Periodic recovery will store drafts on this computer without encryption.") :
            _("Stop writing crash recovery drafts. Existing drafts will be kept."));

    const auto external = MadFeature::ExternalCommands;
    if (current.Selected(external) != next.Selected(external))
        warnings.Add(next.Selected(external) ?
            _("Enable external commands. When run, they receive selected text and can replace it.") :
            _("Disable external commands, cancel any running command and close its output panel."));

    // Raising these limits can allocate larger buffers. A lower file
    // limit can also exclude documents from recovery or stop a running tool.
    long load, text, line;
    if (!WxEditMaxSizeToLoad->GetValue().ToLong(&load) ||
        !WxEditMaxTextFileSize->GetValue().ToLong(&text) ||
        !WxEditMaxLineLength->GetValue().ToLong(&line)) return false;
    const auto previousLoad = config.ReadLong("/MadEdit/MaxSizeToLoad", 20000000);
    const auto previousText = config.ReadLong("/MadEdit/MaxTextFileSize", 10000000);
    if (load > previousLoad || text > previousText || line > config.ReadLong("/MadEdit/MaxLineLength", 4096))
        warnings.Add(_("Higher file or line limits can increase memory use and make the editor unresponsive."));
    if (std::min(load, text) < std::min(previousLoad, previousText) && next.Selected(recovery))
        warnings.Add(_("Lower file limits can exclude more documents from periodic recovery."));
    if (std::min(load, text) != std::min(previousLoad, previousText) &&
        next.Selected(external) && g_MainFrame->External().Running())
        warnings.Add(_("Changing file limits can stop the running external command."));

    const bool copy = config.ReadBool("/MadEdit/MouseSelectToCopy", false);
    const bool ctrl = config.ReadBool("/MadEdit/MouseSelectToCopyWithCtrlKey", false);
    if (WxCheckBoxMouseSelectToCopy->IsChecked() && (!copy || (ctrl && !WxRequireCtrl->IsChecked())))
        warnings.Add(_("Automatically copying mouse selections can put sensitive text on the clipboard."));

#ifdef __WXMSW__
    if (ExplorerChanged())
        warnings.Add(WxCheckBoxRightClickMenu->IsChecked() ?
            _("Add or replace the MadEdit Nova command in the Windows Explorer context menu.") :
            _("Remove the MadEdit Nova command from the Windows Explorer context menu."));
#endif
    if (NavigationKeys() && !g_MainFrame->IsSublimeNavigation())
        warnings.Add(g_MainFrame->NavigationPrompt());

    return MadDialog::ConfirmChanges(IsShown() ? static_cast<wxWindow *>(this) : GetParent(), warnings);
}

bool MadOptionsDialog::SavePreferences()
{
    if (!g_MainFrame->Settings().Save(*g_MainFrame, m_Editing)) return false;
    m_Appearance->Save(g_MainFrame->FindDocument(m_Editing.id));
    return true;
}

void MadOptionsDialog::LoadOptions(void)
{
    m_NextCommand.clear();
    m_NavigationKeys->SetValue(g_MainFrame->IsSublimeNavigation());
    WxNotebook1->FindWindow("menuSetFont")->Enable(g_ActiveMadEdit && !g_MainFrame->Previewing());
    m_PerformancePage->Load(g_MainFrame->Performance());
    wxConfigBase *cfg=wxConfigBase::Get(false);
    wxString oldpath=cfg->GetPath();
    cfg->SetPath(wxT("/MadEdit"));

    long ll;
    bool bb;
    wxString ss;

    // General page
    ss=g_LanguageString[0];
    cfg->Read(wxT("Language"), &ss);
    WxComboBoxLanguage->SetValue(ss);

    cfg->Read(wxT("SingleInstance"), &bb);
    WxCheckBoxSingleInstance->SetValue(bb);

    cfg->Read(wxT("RecordCaretMovements"), &bb);
    WxCheckBoxRecordCaretMovements->SetValue(bb);

    cfg->Read(wxT("MaxSizeToLoad"), &ll);
    WxEditMaxSizeToLoad->SetValue(wxString()<<ll);

    cfg->Read(wxT("MaxTextFileSize"), &ll);
    WxEditMaxTextFileSize->SetValue(wxString()<<ll);

    ss=_("System Default");
    cfg->Read(wxT("DefaultEncoding"), &ss);
    WxComboBoxEncoding->SetValue(ss);

#ifdef __WXMSW__
    m_ExplorerEnabled = false;
    wxRegKey *pRegKey = new wxRegKey(wxT("HKEY_CURRENT_USER\\Software\\Classes\\*\\shell\\MadEdit Nova\\command"));
    if(pRegKey->Exists())
    {
        wxString str;
        if(pRegKey->QueryValue(wxEmptyString, str))
        {
            wxString exepath=GetExecutablePath();
            m_ExplorerEnabled = str.Upper().Find(exepath.Upper()) >= 0;
        }
    }
    delete pRegKey;
    WxCheckBoxRightClickMenu->SetValue(m_ExplorerEnabled);
#endif

    // Edit page
    cfg->Read(wxT("MaxLineLength"), &ll);
    WxEditMaxLineLength->SetValue(wxString()<<ll);

    cfg->Read(wxT("MaxColumns"), &ll);
    WxEditMaxColumns->SetValue(wxString()<<ll);

    m_Editing = g_MainFrame->Settings().Begin(*g_MainFrame, g_ActiveMadEdit);
    m_Appearance->Load(g_MainFrame->FindDocument(m_Editing.id));
    LoadEditing();

    cfg->Read(wxT("DateTimeFormat"), &ss, wxT("%c"));
    WxEditDateTime->SetValue(ss);

    cfg->Read(wxT("DateTimeInEnglish"), &bb, false);
    WxCheckBoxDateTimeInEnglish->SetValue(bb);

    cfg->Read(wxT("MouseSelectToCopy"), &bb);
    WxCheckBoxMouseSelectToCopy->SetValue(bb);

    cfg->Read(wxT("MouseSelectToCopyWithCtrlKey"), &bb);
    WxRequireCtrl->SetValue(bb);

    cfg->Read(wxT("MiddleMouseToPaste"), &bb);
    WxCheckBoxMiddleMouseToPaste->SetValue(bb);

    extern bool g_DoNotSaveSettings;
    WxCheckBoxDoNotSaveSettings->SetValue(g_DoNotSaveSettings);

    cfg->Read(wxT("ReloadFiles"), &bb, true);
    WxCheckBoxReloadFiles->SetValue(bb);
    WxCheckBoxHotExit->SetValue(cfg->ReadBool("HotExit", false));

    cfg->Read(wxT("RestoreCaretPos"), &bb, true);
    WxCheckBoxRestoreCaretPos->SetValue(bb);

    // Print page
    cfg->Read(wxT("PrintSyntax"), &bb);
    WxCheckBoxPrintSyntax->SetValue(bb);

    cfg->Read(wxT("PrintLineNumber"), &bb);
    WxCheckBoxPrintLineNumber->SetValue(bb);

    cfg->Read(wxT("PrintEndOfLine"), &bb);
    WxCheckBoxPrintEndOfLine->SetValue(bb);

    cfg->Read(wxT("PrintTabChar"), &bb);
    WxCheckBoxPrintTabChar->SetValue(bb);

    cfg->Read(wxT("PrintSpaceChar"), &bb);
    WxCheckBoxPrintSpaceChar->SetValue(bb);

    cfg->Read(wxT("PrintOffsetHeader"), &ll);
    WxRadioBoxPrintOffset->SetSelection(ll);

    cfg->Read(wxT("PrintPageHeader"), &bb);
    WxCheckBoxPrintPageHeader->SetValue(bb);

    cfg->Read(wxT("PageHeaderLeft"), &ss);
    WxEditHeaderLeft->SetValue(ss);
    cfg->Read(wxT("PageHeaderCenter"), &ss);
    WxEditHeaderCenter->SetValue(ss);
    cfg->Read(wxT("PageHeaderRight"), &ss);
    WxEditHeaderRight->SetValue(ss);

    cfg->Read(wxT("PrintPageFooter"), &bb);
    WxCheckBoxPrintPageFooter->SetValue(bb);

    cfg->Read(wxT("PageFooterLeft"), &ss);
    WxEditFooterLeft->SetValue(ss);
    cfg->Read(wxT("PageFooterCenter"), &ss);
    WxEditFooterCenter->SetValue(ss);
    cfg->Read(wxT("PageFooterRight"), &ss);
    WxEditFooterRight->SetValue(ss);


    extern bool g_ResetAllKeys;
    WxCheckBoxResetAllKeys->SetValue(g_ResetAllKeys);

    ChangedTreeItemDataList.clear();

    // get all keys of each command and srore them in TreeItemDataList
    list<TreeItemData*>::iterator tidit=TreeItemDataList.begin();
    list<TreeItemData*>::iterator tiditend=TreeItemDataList.end();
    do
    {
        CommandData *cd=(*tidit)->cmddata;
        (*tidit)->keys.Clear();
        MadEdit::ms_KeyBindings.GetKeys(cd->menu_id, cd->command, (*tidit)->keys);
    }
    while(++tidit != tiditend);

    g_SelectedCommandItem=NULL;
    g_SelectedKeyId=-1;
    WxEditCommandHint->Clear();
    WxListBoxKeys->Clear();
    UpdateKeyHint();

    wxTreeItemId selid=WxTreeCtrl1->GetSelection();
    if(selid.IsOk())
    {
        WxTreeCtrl1->Unselect();
        WxTreeCtrl1->SelectItem(selid, true);
    }

    cfg->SetPath(oldpath);
    m_OriginalOptions = CaptureOptions();
}

/*
 * WxButtonOKClick
 */
void MadOptionsDialog::WxButtonOKClick(wxCommandEvent& event)
{
    if (ValidateNumbers()) EndModal(wxID_OK);
}

void MadOptionsDialog::PrintMarkButtonClick(wxCommandEvent& event)
{
    ButtonID=event.GetId();
    PopupMenu(WxPopupMenuPrintMark);
}

void MadOptionsDialog::PrintMarkClick(wxCommandEvent& event)
{
    wxString str=WxPopupMenuPrintMark->GetLabel(event.GetId());
    wxTextCtrl *edit=NULL;
    switch(ButtonID)
    {
    case ID_WXBUTTON1: edit=WxEditHeaderLeft; break;
    case ID_WXBUTTON2: edit=WxEditHeaderCenter; break;
    case ID_WXBUTTON3: edit=WxEditHeaderRight; break;
    case ID_WXBUTTON4: edit=WxEditFooterLeft; break;
    case ID_WXBUTTON5: edit=WxEditFooterCenter; break;
    case ID_WXBUTTON6: edit=WxEditFooterRight; break;
    }

    if(edit!=NULL && str[0]==wxT('[') && str[3]==wxT(']'))
    {
        wxString text=edit->GetValue();
        edit->SetValue(text+ str.Mid(1, 2));
    }
    ButtonID=0;
}


/*
 * WxTreeCtrl1SelChanged
 */
void MadOptionsDialog::WxTreeCtrl1SelChanged(wxTreeEvent& event)
{
    wxTreeItemId id=event.GetItem();
    if(!id.IsOk()) return;

    g_SelectedCommandItem=(TreeItemData*)WxTreeCtrl1->GetItemData(id);
    g_SelectedKeyId=-1;

    if(g_SelectedCommandItem==NULL)
    {
        WxListBoxKeys->Clear();
        WxEditCommandHint->SetValue(_("Cannot assign key to this item"));
    }
    else
    {
        WxListBoxKeys->Set(g_SelectedCommandItem->keys);
        wxString hint=wxT('[');
        if(g_SelectedCommandItem->cmddata->menuid_name != nullptr)
        {
            hint+= wxString(g_SelectedCommandItem->cmddata->menuid_name);
        }
        if(g_SelectedCommandItem->cmddata->command > 0)
        {
            wxString text=MadKeyBindings::CommandToText(g_SelectedCommandItem->cmddata->command);
            if(!text.IsEmpty())
            {
                if(hint.Length()>1)
                {
                    hint+= wxT(',');
                }
                hint+= text;
            }
        }
        hint+= wxT("] ");
        hint+= wxString(wxGetTranslation(g_SelectedCommandItem->cmddata->hint));

        WxEditCommandHint->SetValue(hint);
    }
}

/*
 * WxListBoxKeysSelected
 */
void MadOptionsDialog::WxListBoxKeysSelected(wxCommandEvent& event)
{
    g_SelectedKeyId=event.GetSelection();
}

// find key in TreeItemDataList
TreeItemData* MadOptionsDialog::FindKeyInList(const wxString &key)
{
    list<TreeItemData*>::iterator tidit=TreeItemDataList.begin();
    list<TreeItemData*>::iterator tiditend=TreeItemDataList.end();

    wxString lkey=key.Lower();

    while(tidit!=tiditend)
    {
        TreeItemData *tid = (*tidit);
        if(!tid->keys.IsEmpty())
        {
            size_t count=tid->keys.GetCount();
            size_t idx=0;
            for(;idx<count;idx++)
            {
                if(tid->keys[idx].Lower() == lkey)
                {
                    return tid;
                }
            }
        }

        ++tidit;
    }
    return NULL;
}

bool MadOptionsDialog::FindItemInList(TreeItemData* tid, const list<TreeItemData*> &tlist)
{
    list<TreeItemData*>::const_iterator tidit=tlist.begin();
    list<TreeItemData*>::const_iterator tiditend=tlist.end();

    while(tidit!=tiditend)
    {
        if((*tidit) == tid)
        {
            return true;
        }
        ++tidit;
    }
    return false;
}

void MadOptionsDialog::UpdateKeyHint()
{
    wxString scstr=WxEditKey->GetValue();
    g_CommandItemOfNewKey=NULL;

    if(scstr.IsEmpty())
    {
        g_OptionsDialog->WxEditKeyHint->Clear();
    }
    else
    {
        // find the key is assigned to which command
        TreeItemData *tid = g_OptionsDialog->FindKeyInList(scstr);
        if(tid==NULL)
        {
            g_OptionsDialog->WxEditKeyHint->SetValue(_("This key is not assigned"));
        }
        else
        {
            g_CommandItemOfNewKey=tid;
            wxString cmd;

            if(tid->cmddata->menuid_name != nullptr)
            {
                cmd+= wxString(tid->cmddata->menuid_name);
            }
            if(tid->cmddata->command > 0)
            {
                wxString text=MadKeyBindings::CommandToText(tid->cmddata->command);
                if(!text.IsEmpty())
                {
                    if(cmd.Length()>1)
                    {
                        cmd+= wxT(',');
                    }
                    cmd+= text;
                }
            }

            wxString str=wxString::Format(_("This key is assigned to [%s]"), cmd.c_str());
            g_OptionsDialog->WxEditKeyHint->SetValue(str);
        }
    }
}

/*
 * WxButtonAddKeyClick
 */
void MadOptionsDialog::WxButtonAddKeyClick(wxCommandEvent& event)
{
    if(g_SelectedCommandItem!=NULL && g_SelectedCommandItem!=g_CommandItemOfNewKey)
    {
        wxString key=WxEditKey->GetValue();
        if(g_CommandItemOfNewKey!=NULL) // new key is assigned to another command
        {
            int idx = g_CommandItemOfNewKey->keys.Index(key, false);
            if (idx == wxNOT_FOUND || !MadDialog::Confirm(this,
                _("Reassign this shortcut and remove it from its current command?") +
                "\n\n" + key + "\n" + WxEditKeyHint->GetValue())) return;
            g_CommandItemOfNewKey->keys.RemoveAt(idx);
            if(FindItemInList(g_CommandItemOfNewKey, ChangedTreeItemDataList)==false)
            {
                ChangedTreeItemDataList.push_back(g_CommandItemOfNewKey);
            }
        }

        // add the key to g_SelectedCommandItem
        g_SelectedCommandItem->keys.Add(key);

        WxListBoxKeys->Set(g_SelectedCommandItem->keys);
        if(FindItemInList(g_SelectedCommandItem, ChangedTreeItemDataList)==false)
        {
            ChangedTreeItemDataList.push_back(g_SelectedCommandItem);
        }

        g_SelectedKeyId=-1;
        UpdateKeyHint();
    }
}

/*
 * WxButtonDeleteKeyClick
 */
void MadOptionsDialog::WxButtonDeleteKeyClick(wxCommandEvent& event)
{
    if(g_SelectedCommandItem!=NULL && g_SelectedKeyId >= 0)
    {
        if (!MadDialog::Confirm(this, _("Delete this shortcut?") + "\n\n" +
                               g_SelectedCommandItem->keys[g_SelectedKeyId])) return;
        g_SelectedCommandItem->keys.RemoveAt(g_SelectedKeyId);

        WxListBoxKeys->Set(g_SelectedCommandItem->keys);
        if(FindItemInList(g_SelectedCommandItem, ChangedTreeItemDataList)==false)
        {
            ChangedTreeItemDataList.push_back(g_SelectedCommandItem);
        }

        g_SelectedKeyId=-1;
        UpdateKeyHint();
    }
}

/*
 * WxButtonShowInMenuClick
 */
void MadOptionsDialog::WxButtonShowInMenuClick(wxCommandEvent& event)
{
    // move the selected key to first element of WxListBoxKeys
    if(g_SelectedCommandItem!=NULL && g_SelectedCommandItem->cmddata->menu_id>0 && g_SelectedKeyId > 0)
    {
        wxString key=g_SelectedCommandItem->keys[g_SelectedKeyId];

        g_SelectedCommandItem->keys.RemoveAt(g_SelectedKeyId);
        g_SelectedCommandItem->keys.Insert(key, 0);

        WxListBoxKeys->Set(g_SelectedCommandItem->keys);
        if(FindItemInList(g_SelectedCommandItem, ChangedTreeItemDataList)==false)
        {
            ChangedTreeItemDataList.push_back(g_SelectedCommandItem);
        }

        g_SelectedKeyId=-1;
    }
}


/*
 * WxButtonDateTimeClick
 */
void MadOptionsDialog::WxButtonDateTimeClick(wxCommandEvent& event)
{
    PopupMenu(WxPopupMenuDateTimeMark);
}

void MadOptionsDialog::DateTimeMarkClick(wxCommandEvent& event)
{
    wxString str=WxPopupMenuDateTimeMark->GetLabel(event.GetId());
    int pos=str.Find(wxT(']'));
    if(pos != wxNOT_FOUND && str[0]==wxT('['))
    {
        str = str.Mid(1, pos-1);
    }

    wxString text=WxEditDateTime->GetValue();
    WxEditDateTime->SetValue(text+str);
}
