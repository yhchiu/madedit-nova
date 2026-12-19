// Exercise the actual frame, syntax loader and renderer with isolated settings.
#include "MadEditApp.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"

#include <wx/file.h>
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

class IntegrationApp : public MadEditApp
{
public:
    int OnRun() override
    {
        int status = 0;
        try
        {
            MadSyntaxTest::run();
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
