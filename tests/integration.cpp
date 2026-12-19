// Exercise the actual frame, syntax loader and renderer with isolated settings.
#include "MadEditApp.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include "MadQuickPanel.h"

#include <wx/file.h>
#include <set>
#include <stdexcept>

extern MadEdit *g_ActiveMadEdit;

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(#expr); } while (0)

class MadSyntaxTest
{
    // Use the editor's own row state and decoded words, including the
    // continuation state for fenced blocks. Ignore whitespace markers.
    static void checkLine(MadLineIterator &line, const wxString &expected)
    {
        auto *syntax = g_ActiveMadEdit->GetSyntax();
        syntax->InitNextWord2(line, 0);
        wxString colors;
        int width;
        while (const int count = syntax->NextWord(width))
        {
            if (syntax->IsSpace(syntax->nw_Word[0]))
                continue;
            static const std::pair<MadAttributeElement, wxChar> codes[] = {
                {aeText, 't'}, {aeString, 's'}, {aeNumber, 'n'}, {aeSpecialWord, 'a'},
                {aeDirective, 'h'}, {aeComment, 'c'}, {aeDelimiter, 'd'}
            };
            wxChar code = '?';
            for (auto [attr, symbol] : codes)
            {
                if (syntax->nw_Color == syntax->GetAttributes(attr)->color)
                    code = symbol;
            }
            if (!syntax->m_CustomKeyword.empty() &&
                syntax->nw_Color == syntax->m_CustomKeyword[0].m_Attr.color)
                code = 'k';
            colors += wxString(code, size_t(count));
        }
        if (colors != expected)
            throw std::runtime_error("Expected " + expected.ToStdString() +
                                     ", got " + colors.ToStdString());
        ++line;
    }

    static void open(const wxString &extension, const wxString &title,
                     const wxString &text, std::initializer_list<wxString> colors)
    {
        const wxString path = wxGetCwd() + "/sample." + extension;
        wxFile file(path, wxFile::write);
        CHECK(file.Write(text, wxConvUTF8) && file.Close());
        g_MainFrame->OpenFile(path, true);
        CHECK(g_ActiveMadEdit && g_ActiveMadEdit->GetFileName() == path);
        CHECK(g_ActiveMadEdit->GetSyntaxTitle() == title);
        auto line = g_ActiveMadEdit->m_Lines->m_LineList.begin();
        for (const auto &expected : colors)
        {
            CHECK(line != g_ActiveMadEdit->m_Lines->m_LineList.end());
            checkLine(line, expected);
        }
    }

public:
    static void run()
    {
        for (auto ext : {"md", "markdown"})
            open(ext, "Markdown", L"# 標題\n```cpp\n# 中文\n```\nend\n~~~\ncode\n~~~\n",
                 {"hhh", "cccccc", "ccc", "ccc", "ttt", "ccc", "cccc", "ccc"});
        open("json", "JSON", LR"({"鍵":"a\"#","值":-1.25e+3}
[true,false,null]
)", {"dsssdssssssdsssdnnnnnnnnd", "dkkkkdkkkkkdkkkkd"});
        for (auto ext : {"yml", "yaml"})
            open(ext, "YAML", L"  鍵名: \"a\\\"#\" # 註解\nsome-key: 'x#y'\n",
                 {"aadssssssccc", "aaaaaaaadsssss"});
        open("cpp", "C/C++", "int main() {}\n", {});
        open("txt", "Plain Text", "hello\n", {});

        for (auto title : {"Markdown", "JSON", "YAML"})
        {
            auto *menu = g_MainFrame->GetMenuBar()->FindItem(menuSyntax);
            CHECK(menu && menu->GetSubMenu());
            const int item = menu->GetSubMenu()->FindItem(title);
            CHECK(item != wxNOT_FOUND);
            wxCommandEvent event(wxEVT_MENU, item);
            CHECK(g_MainFrame->ProcessWindowEvent(event));
            CHECK(g_ActiveMadEdit->GetSyntaxTitle() == title);
        }
    }
};

static void testBindings()
{
    MadKeyBindings keys;
    const auto key = StringToShortCut("Ctrl-W");
    keys.Add(key, ecUndo, true);
    keys.Add(key, ecRedo, false);
    CHECK(keys.FindCommand(key) == ecUndo);
    keys.Add(key, ecRedo, true);
    CHECK(keys.FindCommand(key) == ecRedo);
    keys.SetMenuOverrides({{key, menuClose}});
    CHECK(keys.FindCommand(key) == ecNone);
    CHECK(keys.EffectiveKeys(0, ecRedo).empty());
    CHECK(keys.EffectiveKeys(menuClose, 0)[0] == "Ctrl-W");
    std::vector<wxAcceleratorEntry> entries;
    keys.BuildAccelEntries(true, entries);
    CHECK(entries.size() == 1 && entries.front().GetCommand() == menuClose);
    keys.SetMenuOverrides({});
    CHECK(keys.FindCommand(key) == ecRedo);
}

static MadCommandInfo lookup(const wxString &id)
{
    for (const auto &command : g_MainFrame->ListCommands())
        if (command.id == id)
            return command;
    throw std::runtime_error("Missing command " + id.ToStdString());
}

static void testCommands()
{
    std::set<wxString> ids;
    for (const auto &command : g_MainFrame->ListCommands())
    {
        CHECK(!command.id.empty() && !command.title.empty());
        CHECK(ids.insert(command.id).second);
    }
    CHECK(!g_MainFrame->ExecuteCommand("missing"));
    CHECK(lookup("menuWordCount").original == "Word Count");
    CHECK(lookup("menuConvertEncoding").original == "Convert File Encoding...");
    CHECK(!lookup("menuNewLineToWordWrap").enabled);
    CHECK(!lookup("menuTabToSpace").enabled);
    g_ActiveMadEdit->SetCaretPosition(1, 0, 1);
    CHECK(lookup("menuNewLineToWordWrap").enabled);
    g_ActiveMadEdit->SetReadOnly(true);
    CHECK(lookup("menuCopy").enabled);
    for (auto id : {"menuCut", "menuDelete", "menuToUpperCase", "menuNewLineToWordWrap",
                    "menuSortAscending", "menuPaste", "ecTab", "ecBackSpace"})
        CHECK(!lookup(id).enabled);
    g_ActiveMadEdit->SetReadOnly(false);
    g_ActiveMadEdit->SetCaretPosition(0);
    CHECK(lookup("menuPrint").keys[0] == "Ctrl-P");
    CHECK(lookup("menuWrapByWindow").keys[0] == "Ctrl-W");
    g_MainFrame->SetSublimeNavigation(true);
    CHECK(lookup("menuClose").keys[0] == "Ctrl-W");
    CHECK(lookup("menuWrapByWindow").keys.empty());
    CHECK(lookup("menuPrint").keys[0] == "Ctrl-P");
    g_MainFrame->SetSublimeNavigation(false);
    CHECK(lookup("menuWrapByWindow").keys[0] == "Ctrl-W");

    const bool numbered = g_ActiveMadEdit->GetDisplayLineNumber();
    CHECK(g_MainFrame->ExecuteCommand("menuDisplayLineNumber"));
    CHECK(g_ActiveMadEdit->GetDisplayLineNumber() != numbered);
    CHECK(g_MainFrame->ExecuteCommand("menuHexMode"));
    CHECK(g_ActiveMadEdit->GetFileSize() > 0);
    CHECK(g_MainFrame->ExecuteCommand("ecTab"));
    CHECK(g_MainFrame->ExecuteCommand("ecBeginDoc"));
    CHECK(!g_ActiveMadEdit->IsSelected());
    CHECK(!lookup("menuDelete").enabled);
    g_ActiveMadEdit->SetCaretPosition(1, 0, 1);
    CHECK(lookup("menuDelete").enabled);
    for (auto id : {"menuWordWrapToNewLine", "menuNewLineToWordWrap", "menuTabToSpace",
                    "menuSpaceToTab", "ecBackSpace", "ecToggleInsertMode"})
    {
        CHECK(!lookup(id).enabled);
        CHECK(!g_MainFrame->ExecuteCommand(id));
    }
    CHECK(!lookup("menuDeleteLine").enabled);
    CHECK(!g_MainFrame->ExecuteCommand("menuDeleteLine"));
    CHECK(!g_MainFrame->ExecuteCommand("ecReturn"));
    CHECK(g_MainFrame->ExecuteCommand("menuTextMode"));
    CHECK(g_MainFrame->ExecuteCommand("ecBeginDoc"));
    CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
    CHECK(!lookup("menuSave").enabled);
    CHECK(!g_MainFrame->ExecuteCommand("menuWordCount"));
    CHECK(!g_MainFrame->ExecuteCommand("ecLeft"));
    CHECK(g_MainFrame->ExecuteCommand("menuNew"));
    CHECK(g_MainFrame->OpenedFileCount() == 1);
}

static void testQuickPanel()
{
    struct Source : MadQuickSource
    {
        std::vector<MadQuickItem> items = {{"1", L"計算字數", "Ctrl-W", "Word Count"},
                                           {"2", L"計算行數", "", "Line Count"}};
        wxString preview;
        std::vector<wxString> confirmed;
        int cancelled = 0;
        MadQuickCandidates Query(const wxString &input) override { return {input, items}; }
        void Preview(const wxString &id) override { preview = id; }
        void Confirm(const wxString &id) override { confirmed.push_back(id); }
        void Cancel() override { ++cancelled; }
    } source;

    MadQuickPanel panel(g_MainFrame, "Test", source);
    auto *input = wxDynamicCast(panel.FindWindow("QuickPanelInput"), wxTextCtrl);
    CHECK(input);
    auto enter = [input] {
        wxCommandEvent event(wxEVT_TEXT_ENTER, input->GetId());
        input->ProcessWindowEvent(event);
    };
    auto arrow = [input](int key) {
        wxKeyEvent event(wxEVT_CHAR);
        event.m_keyCode = key;
        input->ProcessWindowEvent(event);
    };
    panel.CallAfter([&] {
        input->SetValue("no such item");
        arrow(WXK_DOWN);
        enter();
        CHECK(panel.IsModal() && source.preview.empty());
        input->SetValue(L"計算");
        CHECK(source.preview == "1");
        arrow(WXK_DOWN);
        CHECK(source.preview == "2" && source.confirmed.empty());
        source.items.pop_back();
        enter();
        CHECK(panel.IsModal() && source.confirmed.empty());
        panel.EndModal(wxID_CANCEL);
    });
    panel.Run();
    CHECK(source.cancelled == 1 && source.confirmed.empty());
    panel.CallAfter([&] {
        input->SetValue("word count");
        CHECK(source.preview == "1");
        enter();
    });
    panel.Run();
    CHECK(source.cancelled == 1 && source.confirmed == std::vector<wxString>{"1"});
}

class IntegrationApp : public MadEditApp
{
public:
    int OnRun() override
    {
        int status = 0;
        try
        {
            MadSyntaxTest::run();
            testBindings();
            testCommands();
            testQuickPanel();
        }
        catch (const std::exception &error)
        {
            fprintf(stderr, "Integration test failed: %s\n", error.what());
            status = 1;
        }
        CallAfter([] { g_MainFrame->Close(); });
        wxApp::OnRun();
        return status;
    }
};

wxIMPLEMENT_APP(IntegrationApp);
