// Exercise the actual frame, syntax loader and renderer with isolated settings.
#include "MadEditApp.h"
#include "MadEditFrame.h"
#include "MadDisplay.h"
#include "MadEdit/MadEdit.h"
#include "MadEdit/MadEmbedded.h"
#include "MadQuickPanel.h"
#include "MadSession.h"
#include "MadOptionsDialog.h"
#include "MadHighlightingDialog.h"
#include "MadAboutDialog.h"
#include <wx/scrolwin.h>
#include "MadFindInFilesDialog.h"
#include "MadChanges.h"
#include "MadGoto.h"
#include "MadSideBar.h"
#include "MadSearchDialog.h"
#include <wx/stopwatch.h>
#include "MadBookmarks.h"
#if defined(__WXGTK__) && __has_include(<wx/private/textinput.h>)
#include <wx/private/textinput.h>
#endif

#include <wx/file.h>
#include <wx/textfile.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <map>
#include <wx/choice.h>
#include <wx/modalhook.h>
#include <wx/msgdlg.h>
#include <wx/filename.h>
#include <memory>
#include <set>
#include <stdexcept>

extern MadEdit *g_ActiveMadEdit;
extern void ApplySyntaxAttributes(MadSyntax *syn);

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(#expr); } while (0)

static void waitForUI(const std::function<bool()> &ready);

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
    static void checkPrinting(MadSyntax *syntax, const wxColour &paper)
    {
        syntax->BeginPrint(true);
        CHECK(syntax->DisplayAttributes(aeText)->bgcolor == paper);
        syntax->EndPrint();
        syntax->BeginPrint(false);
        CHECK(syntax->DisplayAttributes(aeText)->bgcolor == *wxWHITE);
        syntax->EndPrint();
        CHECK(syntax->GetAttributes(aeText)->bgcolor == paper);
    }

    static void verifyReopen(MadEdit &edit)
    {
        wxString text;
        edit.GetText(text);
        const auto path = wxGetCwd() + "/compare-buffer";
        wxFile file(path, wxFile::write);
        CHECK(file.Write(text, wxConvUTF8) && file.Close());
        MadEdit reopened(g_MainFrame);
        CHECK(reopened.LoadFromFile(path, "UTF-8"));
        reopened.SetSyntax(edit.GetSyntaxTitle());
        auto snapshot = [](MadEdit &view) {
            std::vector<wxColour> colors;
            auto *syntax = view.GetSyntax();
            auto &lines = view.m_Lines->m_LineList;
            for (auto line = lines.begin(); line != lines.end(); ++line)
            {
                syntax->InitNextWord2(line, 0);
                int width;
                while (int count = syntax->NextWord(width))
                    colors.insert(colors.end(), count, syntax->nw_Color);
            }
            return colors;
        };
        CHECK(snapshot(edit) == snapshot(reopened));
        auto &lines = edit.m_Lines->m_LineList;
        auto &reference = reopened.m_Lines->m_LineList;
        CHECK(lines.size() == reference.size());
        auto line = lines.begin();
        for (const auto &expected : reference)
        {
            CHECK(line->m_State == expected.m_State);
            ++line;
        }
    }

    static void checkEdits(MadEdit &edit, const wxString &source,
                           std::initializer_list<wxString> boundaries)
    {
        edit.SetText(source);
        verifyReopen(edit);
        for (const auto &marker : boundaries)
        {
            const auto pos = source.find(marker);
            CHECK(pos != wxString::npos);
            edit.SetCaretPosition(source.Left(pos).utf8_str().length());
            edit.ProcessCommand(ecDelete);
            wxString changed;
            edit.GetText(changed);
            CHECK(changed != source);
            verifyReopen(edit);
            edit.Undo();
            verifyReopen(edit);
            edit.Redo();
            verifyReopen(edit);
            edit.Undo();
            changed.clear();
            edit.GetText(changed);
            CHECK(changed == source);
        }
    }

    static void streamingEdits()
    {
        MadEdit edit(g_MainFrame);
        for (auto title : {"Plain Text", "C/C++", "JavaScript", "Python"})
        {
            edit.SetSyntax(title);
            CHECK(!edit.GetSyntax()->m_Lexer && !edit.GetSyntax()->m_Embedded);
        }
        for (auto title : {"JSX", "TSX"})
        {
            edit.SetSyntax(title);
            checkEdits(edit, "const x = <Panel\n prop={fn({x: 1})}>\n<>{value}</>\n</Panel>;\nconst a = 1;",
                       {"<Panel", "{fn", "}>", "</Panel>"});
            // Typing before a tag can turn the first angle into a comparison.
            // The following complete element must restore the original state.
            wxString tags = "{x}";
            for (int i = 0; i < 24; ++i) tags = "<A>" + tags + "</A>";
            tags += "\n";
            edit.SetText(tags + tags + tags);
            auto &lines = edit.m_Lines->m_LineList;
            const auto after = std::next(lines.begin(), 2)->m_State;
            edit.SetCaretPosition(0);
            edit.ProcessCommand('x');
            CHECK(std::next(lines.begin(), 2)->m_State == after);
            verifyReopen(edit);
            edit.Undo();
            verifyReopen(edit);
        }
        for (auto title : {"Vue", "Svelte"})
        {
            edit.SetSyntax(title);
            for (wxString language : {"js", "ts"})
                checkEdits(edit, "<script lang='" + language + "'>const re = /[/*]/;</script>\n"
                           "<style>p { color: red }</style>", {"[/*]", "/[", "]/"});
            for (wxString language : {"scss", "less"})
                checkEdits(edit, "<style lang='" + language + "'>p {background:url(\n"
                           " https://assets.example/a)}</style>\n<script>const x = 1;</script>",
                           {"\n", "url(", ")}</style>"});
            checkEdits(edit, "<script lang='ts'>\nconst x = '</script>';\n</script>\n<style>\np {}\n</style>",
                       {"<script", "'ts", "</script>\n", "<style", "</style>"});
        }
        edit.SetSyntax("Markdown");
        auto inlineWords = [&](wxChar ch) {
            const wxString text(ch, 8192);
            edit.SetText(text);
            auto first = edit.m_Lines->m_LineList.begin();
            auto *syntax = edit.GetSyntax();
            syntax->InitNextWord2(first, 0);
            size_t words = 0, total = 0;
            int width;
            while (int n = syntax->NextWord(width))
            {
                CHECK(syntax->nw_Color == syntax->GetAttributes(aeText)->color);
                total += n;
                ++words;
            }
            CHECK(total == text.size());
            return words;
        };
        const auto proseWords = inlineWords('x');
        CHECK(inlineWords('[') <= proseWords * 2);
        checkEdits(edit, "~~~ts\nconst val: string = '~~~';\n~~~\n# next\n",
                   {"~~~ts", "ts", "~~~\n", "val"});
        wxString block = "~~~js\n";
        for (int i = 0; i < 4096; ++i) block += "let a = 1;\n";
        checkEdits(edit, block + "~~~\n", {"~~~js", "~~~\n"});
        edit.SetSyntax("Rust");
        CHECK(edit.GetSyntax()->m_Lexer && !edit.GetSyntax()->m_Embedded);
        checkEdits(edit, L"let s = r##\"繁中\r\n\"# no\r\n\"##;\r\nfn end() {}", {"r##", "##;", "\"##"});
        checkEdits(edit, "/* a /* inner */\nb */ fn end() {}", {"/* inner", "*/\n", "*/ fn"});
        checkEdits(edit, "let x = \"ab\\\"cd\";\nfn end() {}", {"\\", "\";"});
        checkEdits(edit, "r#\"" + wxString('z', 65536) + L"\n中\"#\nfn f() {}", {"\"#"});
        auto *syntax = edit.GetSyntax();
        int width;
        auto checkNext = [&] {
            auto line = std::next(edit.m_Lines->m_LineList.begin());
            CHECK(line->m_State.StringId == 0 && line->m_State.CommentId == 0);
            syntax->InitNextWord2(line, 0);
            CHECK(syntax->NextWord(width) == 2 && syntax->nw_Color == syntax->m_CustomKeyword[0].m_Attr.color);
        };
        for (wxString value : {"'\"'", "'\\\"'"})
        {
            edit.SetText("let x = " + value + ";\nfn good() {}");
            edit.SetCaretPosition(8 + value.size() - 1);
            edit.ProcessCommand(ecDelete);
            checkNext();
            edit.Undo();
            checkNext();
            edit.Redo();
            checkNext();
        }
        const wxString hashes('#', 255);
        edit.SetText("r" + hashes + "\"a\"" + hashes + "\nfn end() {}");
        checkNext();
        wxString nested;
        for (int i = 0; i < 255; ++i) nested += "/*";
        for (int i = 0; i < 255; ++i) nested += "*/";
        edit.SetText(nested + "\nfn end() {}");
        checkNext();
        edit.SetText(wxString('x', 256) + "fn");
        auto line = edit.m_Lines->m_LineList.begin();
        syntax->InitNextWord2(line, 0);
        int total = 0;
        while (int n = syntax->NextWord(width))
        {
            CHECK(syntax->nw_Color == syntax->GetAttributes(aeText)->color);
            total += n;
        }
        CHECK(total == 258);

        syntax->GetAttributes(aeSpecialWord)->bgcolor = *wxRED;
        edit.SetText("fn");
        line = edit.m_Lines->m_LineList.begin();
        syntax->InitNextWord2(line, 0);
        CHECK(syntax->NextWord(width) && syntax->nw_BgColor == syntax->GetAttributes(aeText)->bgcolor);
        syntax->m_CustomKeyword[0].m_Attr.bgcolor = *wxGREEN;
        syntax->GetAttributes(aeString)->bgcolor = *wxBLUE;
        syntax->GetAttributes(aeComment)->bgcolor = *wxRED;
        edit.SetText("fn\n/* a\n\n*/\n\" b\n\n\"");
        line = edit.m_Lines->m_LineList.begin();
        syntax->InitNextWord2(line, 0);
        CHECK(syntax->NextWord(width) && syntax->nw_BgColor == *wxGREEN);
        for (wxColour bg : {*wxRED, *wxBLUE})
        {
            syntax->InitNextWord2(++line, 0);
            CHECK(syntax->NextWord(width) && syntax->nw_BgColor == bg);
            CHECK(syntax->NextWord(width) && syntax->nw_Word[0] == ' ' && syntax->nw_BgColor == bg);
            syntax->InitNextWord2(++line, 0);
            CHECK(!syntax->NextWord(width) && syntax->nw_CurrentBgColor == bg);
            ++line;
        }
        edit.SetSyntax("C/C++");
        verifyReopen(edit);
        edit.SetSyntax("Go");
        CHECK(edit.GetSyntax()->m_Lexer && !edit.GetSyntax()->m_Embedded);
        checkEdits(edit, "var s = `one\nsecond\\`\nfunc f() {}", {"`one", "`\n", "\\"});
        const auto path = wxGetCwd() + "/reloaded.cpp";
        wxFile file(path, wxFile::write);
        CHECK(file.Write("void f() {}") && file.Close() && edit.LoadFromFile(path, "UTF-8"));
        CHECK(edit.GetSyntaxTitle() == "C/C++");
        verifyReopen(edit);
    }

    static void highlightingLevels()
    {
        using H = MadHighlightLevel;
        auto &frame = *g_MainFrame;
        const auto previous = frame.Performance();
        auto basic = previous;
        basic.SetHighlighting(H::Basic);
        frame.ApplyPerformance(basic);
        open("tsx", "TSX", "const el = <A>{x}</A>;\n/* a\nb */\n", {});
        auto &edit = *g_ActiveMadEdit;
        auto *syntax = edit.GetSyntax();
        CHECK(!syntax->m_Embedded && !syntax->m_Lexer);
        auto line = edit.m_Lines->m_LineList.begin();
        syntax->InitNextWord2(line, 0);
        int width;
        CHECK(syntax->NextWord(width) == 5 && syntax->nw_Color == syntax->m_CustomKeyword[0].m_Attr.color);
        edit.SetCaretPosition(6);
        edit.ProcessCommand('x');
        for (auto title : {"TSX", "JSX", "Rust", "Go", "Markdown", "Vue", "Svelte"})
        {
            edit.SetSyntax(title);
            syntax = edit.GetSyntax();
            CHECK(!syntax->m_Embedded && !syntax->m_Lexer);
            frame.ApplyPerformance(previous);
            CHECK(syntax->m_Embedded || syntax->m_Lexer);
            CHECK(edit.GetCaretPosition() == 7 && edit.IsModified() && edit.CanUndo());
            verifyReopen(edit);
            frame.ApplyPerformance(basic);
            CHECK(!syntax->m_Embedded && !syntax->m_Lexer);
            verifyReopen(edit);
        }
        edit.Undo();
        CHECK(!edit.IsModified() && edit.GetCaretPosition() == 6);
        edit.SetEditMode(emHexMode);
        frame.ApplyPerformance(previous);
        CHECK(!syntax->m_Embedded);
        edit.SetEditMode(emTextMode);
        CHECK(syntax->m_Embedded);
        CHECK(frame.ExecuteCommand("menuCloseAll"));

        open("tsx", "TSX", "x\nabcdef\nx\nconst r = /\\{x\\}/;", {});
        auto &column = *g_ActiveMadEdit;
        column.SetEditMode(emColumnMode);
        column.SetCaretPosition(1);
        column.ProcessCommand(ecRight);
        column.ProcessCommand(ecRight);
        frame.ApplyPerformance(basic);
        CHECK(column.m_CaretPos.extraspaces == 2);
        column.ProcessCommand('z');
        wxString text;
        column.GetText(text);
        CHECK(text.StartsWith("x  z"));
        column.Undo();
        column.SetCaretPosition(1);
        column.ProcessCommand(ecRight);
        column.ProcessCommand(ecSelDown);
        column.ProcessCommand(ecSelDown);
        column.ProcessCommand(ecSelRight);
        const auto left = column.m_SelLeftXPos, right = column.m_SelRightXPos;
        CHECK(left > 0 && right > left);
        frame.ApplyPerformance(previous);
        CHECK(column.m_Selection && column.m_SelLeftXPos == left && column.m_SelRightXPos == right);
        column.SetEditMode(emTextMode);
        column.SetCaretPosition(column.LineStart(3) + 12);
        CHECK(column.m_RightBrace_rowid == 3);
        frame.ApplyPerformance(basic);
        CHECK(column.m_RightBrace_rowid == -1);
        frame.ApplyPerformance(previous);
        CHECK(column.m_RightBrace_rowid == 3);
        CHECK(frame.ExecuteCommand("menuCloseAll"));
    }

    static void highlightingOverrides()
    {
        using H = MadHighlightLevel;
        auto &frame = *g_MainFrame;
        auto previous = frame.Performance();
        auto options = previous;
        options.SetLanguageLevel("TSX", H::Basic);
        frame.ApplyPerformance(options);
        open("tsx", "TSX", "const a = <A/>;\n", {});
        auto &tsx = *g_ActiveMadEdit;
        CHECK(!tsx.GetSyntax()->m_Embedded && tsx.Highlighting() == H::Basic);
        CHECK(frame.ExecuteCommand("menuHighlightFull") && tsx.GetSyntax()->m_Embedded);
        open("rs", "Rust", "fn main() {}\n", {});
        auto &rust = *g_ActiveMadEdit;
        CHECK(!rust.DocumentHighlighting() && rust.GetSyntax()->m_Lexer);
        CHECK(frame.ExecuteCommand("menuHighlightBasic") && !rust.GetSyntax()->m_Lexer);
        options.SetHighlighting(H::Basic);
        frame.ApplyPerformance(options);
        CHECK(tsx.GetSyntax()->m_Embedded && !rust.GetSyntax()->m_Lexer);
        rust.SetSyntax("TSX");
        CHECK(frame.ExecuteCommand("menuHighlightInherit") && !rust.DocumentHighlighting());
        CHECK(rust.Highlighting() == H::Basic && tsx.Highlighting() == H::Full);
        frame.ApplyPerformance(previous);
        CHECK(rust.GetSyntax()->m_Embedded && tsx.GetSyntax()->m_Embedded);
        CHECK(!rust.IsModified() && !tsx.IsModified());
        CHECK(frame.ExecuteCommand("menuHighlightBasic"));
        CHECK(frame.ExecuteCommand("menuCloseAll"));
        open("rs", "Rust", "fn main() {}\n", {});
        CHECK(!g_ActiveMadEdit->DocumentHighlighting() && g_ActiveMadEdit->GetSyntax()->m_Lexer);
        CHECK(frame.ExecuteCommand("menuCloseAll"));
    }

    static void highlightingOff()
    {
        using H = MadHighlightLevel;
        auto &frame = *g_MainFrame;
        auto previous = frame.Performance();
        auto options = previous;
        options.SetHighlighting(H::Off);
        options.Set(MadFeature::ColourMinimap, true);
        frame.ApplyPerformance(options);
        const wxString source = L"const x = {foo: 12};\r\n// \t測試\r\n";
        open("tsx", "TSX", source + wxString('a', 1024) + "\n", {});
        auto &edit = *g_ActiveMadEdit;
        auto *syntax = edit.GetSyntax();
        CHECK(edit.Highlighting() == H::Off && !syntax->m_Embedded);
        CHECK(edit.HasLineComment() && edit.HasBracePair());
        const auto ink = syntax->DisplayAttributes(aeText)->color;
        CHECK(frame.ExecuteCommand("menuMinimap"));
        waitForUI([&] { return frame.Display().HasColour(1, ink); });
        edit.SetAutoIndent(true);
        edit.SetTabColumns(4);
        edit.SetMaxColumns(20);
        edit.SetWordWrapMode(wwmWrapByColumn);
        auto checkPlain = [&] {
            auto &lines = edit.m_Lines->m_LineList;
            wxString decoded;
            for (auto line = lines.begin(); line != lines.end(); ++line)
            {
                CHECK(line->m_State == MadLineState());
                syntax->InitNextWord2(line, 0);
                int width, row = 0, pixels = 0;
                while (int n = syntax->NextWord(width))
                {
                    CHECK(width > 0 && n <= 256);
                    pixels += width;
                    for (int i = 0; i < n; ++i)
                    {
                        if (!syntax->IsSpace(syntax->nw_Word[i])) CHECK(syntax->nw_Color == ink);
                        decoded += wxUniChar(syntax->nw_Word[i]);
                    }
                    if (syntax->nw_LineWidth == 0)
                    {
                        CHECK(pixels == line->m_RowIndices[row++].m_Width);
                        pixels = 0;
                    }
                }
                if (line->m_Size) CHECK(row == int(line->RowCount()));
            }
            CHECK(decoded == L"const x = {foo: 12};// \t測試" + wxString('a', 1024));
        };
        checkPlain();
        edit.SetCaretPosition(10);
        CHECK(edit.m_RightBrace_rowid == 0);
        edit.CommentUncomment(true);
        wxString text;
        edit.GetText(text);
        CHECK(text.StartsWith("//"));
        edit.Undo();
        CHECK(frame.ExecuteCommand("menuHighlightFull") && syntax->m_Embedded);
        CHECK(frame.ExecuteCommand("menuHighlightOff") && !syntax->m_Embedded);
        CHECK(edit.GetAutoIndent() && edit.GetTabColumns() == 4);
        checkPlain();
        CHECK(frame.ExecuteCommand("menuMinimap"));
        CHECK(frame.ExecuteCommand("menuCloseAll"));
        open("cpp", "C/C++", "int i = 2;\n/* hi */\n", {});
        auto &cpp = *g_ActiveMadEdit;
        auto *definition = cpp.GetSyntax();
        CHECK(definition->m_DefaultCursor == MadSyntax::Cursor::Plain);
        auto &cppLines = cpp.m_Lines->m_LineList;
        for (auto line = cppLines.begin(); line != cppLines.end(); ++line)
        {
            definition->InitNextWord2(line, 0);
            int width;
            while (definition->NextWord(width))
                if (!definition->IsSpace(definition->nw_Word[0]))
                    CHECK(definition->nw_Color == definition->DisplayAttributes(aeText)->color);
        }
        verifyReopen(cpp);
        frame.ApplyPerformance(previous);
        CHECK(cpp.GetSyntax()->m_CheckState && !cpp.IsModified());
        verifyReopen(cpp);
        CHECK(frame.ExecuteCommand("menuCloseAll"));
    }

    static void highlightingWrapChange()
    {
        auto &frame = *g_MainFrame;
        open("cpp", "C/C++", "test", {});
        auto &edit = *g_ActiveMadEdit;
        edit.m_StorePropertiesToGlobalConfig = false;
        edit.SetFixedWidthMode(true);
        edit.SetDisplayLineNumber(true);
        edit.SetWordWrapMode(wwmWrapByWindow);
        const int width = edit.GetUCharWidth('x');
        const int columns = edit.GetMaxWordWrapWidth() / width;
        edit.SetText(wxString('x', columns) + "{}");
        edit.SetCaretPosition(columns);
        CHECK(edit.m_CaretPos.subrowid == 1 && edit.m_CaretPos.iter->RowCount() == 2);
        edit.SetDisplayLineNumber(false);
        CHECK(frame.ExecuteCommand("menuHighlightOff"));
        CHECK(edit.m_CaretPos.iter->RowCount() == 1 && edit.m_CaretPos.subrowid == 0);
        CHECK(edit.m_CaretPos.rowid == 0 && edit.m_CaretPos.xpos == columns * width);
        CHECK(edit.m_LeftBrace_rowid == 0 && edit.m_RightBrace_rowid == 0);
        edit.ProcessCommand(ecRight);
        CHECK(edit.GetCaretPosition() == columns + 1 && edit.m_CaretPos.xpos == (columns + 1) * width);

        edit.SetCaretPosition(columns + 2, columns, columns + 2);
        edit.SetDisplayLineNumber(true);
        CHECK(frame.ExecuteCommand("menuHighlightInherit"));
        CHECK(edit.m_CaretPos.subrowid == 1 && edit.m_CaretPos.rowid == 1);
        CHECK(edit.m_Selection && edit.m_SelectionBegin->rowid == 1 && edit.m_SelectionEnd->rowid == 1);
        CHECK(edit.m_SelectionBegin->xpos == 0 && edit.m_SelectionEnd->xpos == 2 * width);
        while (edit.IsModified()) { CHECK(edit.CanUndo()); edit.Undo(); }
        CHECK(frame.ExecuteCommand("menuCloseAll"));
    }

    static void incrementalPaint()
    {
        wxString tags = "{x}";
        for (int i = 0; i < 24; ++i) tags = "<A>" + tags + "</A>";
        tags += "\n";
        open("tsx", "TSX", tags + tags + tags + tags + tags, {});
        auto &edit = *g_ActiveMadEdit;
        edit.SetWordWrapMode(wwmNoWrap);
        edit.SetCaretPosition(0);
        edit.RefreshFoldHints();
        waitForUI([&] { edit.Update(); return !edit.m_RepaintAll; });
        struct PaintRange {
            MadEdit &edit;
            int first = -1, last = -1;
            void observe(wxPaintEvent &event)
            {
                if (edit.m_RepaintSelection && !edit.m_RepaintAll)
                {
                    first = first < 0 ? edit.m_SelFirstRow : std::min(first, edit.m_SelFirstRow);
                    last = std::max(last, edit.m_SelLastRow);
                }
                event.Skip();
            }
        } range{edit};
        edit.Bind(wxEVT_PAINT, &PaintRange::observe, &range);
        auto compare = [&](int expectedLast = 1) {
            waitForUI([&] { edit.Update(); return !edit.m_RepaintSelection && !edit.m_RepaintAll; });
            CHECK(range.first == 0 && range.last == expectedLast);
            range.first = range.last = -1;
            auto partial = edit.m_ClientBitmap->ConvertToImage();
            edit.RefreshFoldHints();
            waitForUI([&] { edit.Update(); return !edit.m_RepaintAll; });
            auto full = edit.m_ClientBitmap->ConvertToImage();
            CHECK(full.GetSize() == partial.GetSize());
            // Compare only the visible pixels. Repeated GTK border strokes
            // may round a colour channel by one at the viewport corners.
            for (int y = 0; y < edit.m_ClientHeight; ++y)
            {
                const int row = 3 * y * full.GetWidth();
                for (int i = row; i < row + 3 * edit.m_ClientWidth; ++i)
                    CHECK(std::abs(full.GetData()[i] - partial.GetData()[i]) <= 1);
            }
        };
        edit.ProcessCommand('x');
        compare();
        edit.Undo();
        compare();
        edit.Redo();
        compare();
        edit.ProcessCommand(ecBackSpace);
        compare();
        edit.ProcessCommand('x');
        edit.ProcessCommand('y');
        compare();
        edit.RepaintEditedRows(edit.m_CaretPos.iter, 2, edit.m_Lines->m_RowCount, edit.m_Lines->m_LineCount);
        edit.SetSelection(edit.LineStart(2), edit.LineStart(2) + 2);
        compare(2);
        edit.SetCaretPosition(0);
        while (edit.IsModified()) { CHECK(edit.CanUndo()); edit.Undo(); }

        // A single overwrite may contain several replacements across lines.
        CHECK(edit.ReplaceTextAll("x", "xx", false, true, false, nullptr, nullptr,
                                  0, edit.LineStart(2)) == 2);
        for (int step = 0; step < 3; ++step)
        {
            waitForUI([&] { edit.Update(); return !edit.m_RepaintAll; });
            range.first = -1;
            if (step == 1) edit.Redo();
            else edit.Undo();
            waitForUI([&] { edit.Update(); return !edit.m_RepaintAll && !edit.m_RepaintSelection; });
            CHECK(range.first == -1);
        }
        edit.Unbind(wxEVT_PAINT, &PaintRange::observe, &range);
        CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
    }

    static void embedded()
    {
        auto &frame = *g_MainFrame;
        const auto path = wxGetCwd() + "/many.mix";
        const wxString segment = "<script>const a = 42; /* open\ncontinued */</script> end\n";
        wxString source;
        for (int i = 0; i < 350; ++i) source += segment;
        wxFile file(path, wxFile::write);
        CHECK(file.Write(source, wxConvUTF8) && file.Close());
        std::unique_ptr<MadSyntax> detected(MadSyntax::GetSyntaxByExt("mix"));
        CHECK(detected && !detected->m_Embedded);
        {
            MadEdit oversized(g_MainFrame);
            const auto limit = frame.m_Config->ReadLong("/MadEdit/MaxTextFileSize", 10000000);
            frame.m_Config->Write("/MadEdit/MaxTextFileSize", 64L);
            CHECK(oversized.LoadFromFile(path, "UTF-8"));
            frame.m_Config->Write("/MadEdit/MaxTextFileSize", limit);
            CHECK(!oversized.IsTextFile() && oversized.GetSyntaxTitle() == "Script Test");
            CHECK(!oversized.GetSyntax()->m_Embedded);
            oversized.SetEditMode(emTextMode);
            CHECK(oversized.GetSyntax()->m_Embedded);
            verifyReopen(oversized);
        }
        {
            MadEdit draft(g_MainFrame);
            MadSessionTab tab;
            tab.document.path = path;
            tab.document.encoding = "UTF-8";
            const std::string text = "<script>/*a\n*/</script>";
            tab.document.bytes.assign(text.begin(), text.end());
            tab.mode = emTextMode;
            draft.RestoreDraft(tab, false);
            CHECK(draft.GetSyntax()->m_Embedded);
            verifyReopen(draft);
        }
        {
            MadEdit ranges(g_MainFrame);
            ranges.SetSyntax("Range Test");
            CHECK(!ranges.GetSyntax()->m_Embedded && !ranges.GetSyntax()->m_CustomRange.empty());
        }
        frame.OpenFile(path, true);
        auto &edit = *g_ActiveMadEdit;
        auto *syntax = edit.GetSyntax();
        CHECK(edit.GetSyntaxTitle() == "Script Test");
        auto &lines = edit.m_Lines->m_LineList;
        auto *js = syntax->m_Embedded->definitions[MadEmbedded::JavaScript].get();
        CHECK(js && !js->m_Lexer && !js->m_Embedded);
        auto check = [&](int row, const wxColour &color) {
            auto it = std::next(lines.begin(), row);
            syntax->InitNextWord2(it, 0);
            int width;
            CHECK(syntax->NextWord(width) == 9 && syntax->nw_Color == color);
        };
        const auto comment = js->GetAttributes(aeComment)->color;
        CHECK(frame.ExecuteCommand("menuSplitView"));
        edit.SetCaretPosition(edit.GetFileSize());
        check(699, comment);
        edit.SetCaretPosition(0);
        check(1, comment);
        auto old = frame.Performance();
        frame.ToggleFeature(MadFeature::ColourMinimap);
        CHECK(frame.ExecuteCommand("menuMinimap"));
        waitForUI([&] { return frame.Display().HasColour(1, comment); });
        auto preview = std::unique_ptr<MadSyntax>(MadSyntax::GetSyntaxByTitle("JavaScript"));
        auto &paper = preview->GetAttributes(aeText)->bgcolor;
        paper = wxColour(243, 218, 201);
        preview->GetAttributes(aeComment)->color = *wxRED;
        preview->GetAttributes(aeSpace)->color = *wxBLUE;
        ApplySyntaxAttributes(preview.get());
        check(1, *wxRED);
        waitForUI([&] { return frame.Display().HasColour(1, *wxRED); });

        // Exercise the actual passive pane painter with a different scroll
        // offset, and check for the child paper on its continuation line.
        auto &other = edit.m_Views.at(1 - edit.m_ActiveView).state;
        other.top = 699;
        wxBitmap bitmap(600, edit.m_RowHeight);
        wxMemoryDC dc(bitmap);
        auto outer = syntax->DisplayAttributes(aeText)->bgcolor;
        dc.SetBackground(wxBrush(outer));
        dc.Clear();
        dc.SetFont(*edit.m_TextFont);
        edit.PaintTextLines(&dc, wxRect(0, 0, 600, edit.m_RowHeight), other.top, 1, outer, &other);
        dc.SelectObject(wxNullBitmap);
        auto image = bitmap.ConvertToImage();
        int filled = 0;
        for (int x = 0; x < image.GetWidth(); ++x)
            for (int y = 0; y < image.GetHeight(); ++y)
                if (image.GetRed(x, y) == paper.Red() && image.GetGreen(x, y) == paper.Green() &&
                    image.GetBlue(x, y) == paper.Blue()) ++filled;
        CHECK(filled > 20);
        auto first = lines.begin();
        syntax->InitNextWord2(first, 0);
        int width;
        CHECK(syntax->NextWord(width) == 8);
        for (int i = 0; i < 8; ++i)
        {
            CHECK(syntax->NextWord(width) && syntax->nw_BgColor == paper);
            if (syntax->nw_Word[0] == ' ') CHECK(syntax->nw_Color == *wxBLUE);
        }
        auto saved = std::unique_ptr<MadSyntax>(MadSyntax::GetSyntaxByTitle("JavaScript"));
        ApplySyntaxAttributes(saved.get());
        check(1, comment);
        waitForUI([&] { return frame.Display().HasColour(1, comment); });
        CHECK(frame.ExecuteCommand("menuMinimap"));
        frame.ApplyPerformance(old);
        CHECK(frame.ExecuteCommand("menuSingleView"));
        syntax->BeginPrint(false);
        check(1, *wxBLACK);
        syntax->EndPrint();
        syntax->BeginPrint(true);
        check(1, comment);
        syntax->EndPrint();
        CHECK(edit.PutTextToClipboard("<script>/* new\n*/</script>\n"));
        edit.PasteFromClipboard();
        CHECK(edit.IsModified());
        verifyReopen(edit);
        edit.Undo();
        CHECK(!edit.IsModified() && js == syntax->m_Embedded->definitions[MadEmbedded::JavaScript].get());
        check(1, comment);
        CHECK(frame.ExecuteCommand("menuCloseAll"));

        MadEdit local(g_MainFrame);
        local.SetSyntax("Script Test");
        checkEdits(local, segment + "const\n<script>let y = 0;</script>", {"<script>", "</script>", "*/"});
        for (wxString newline : {"\n", "\r\n"})
            for (wxString quote : {"\"", "'"})
            {
                const wxString input = "<script>let x = " + quote + "a\\" + newline +
                                       "</script>" + quote + "; const y = 1;</script>";
                checkEdits(local, input, {"\\"});
                auto after = std::next(local.m_Lines->m_LineList.begin());
                auto *syn = local.GetSyntax();
                syn->InitNextWord2(after, 0);
                CHECK(syn->NextWord(width) == 10 && syn->nw_Color == saved->GetAttributes(aeString)->color);
                CHECK(syn->NextWord(width) && syn->NextWord(width) &&
                      syn->NextWord(width) == 5 && syn->nw_Font->GetWeight() == wxFONTWEIGHT_BOLD);
            }
        local.SetText("<script>/*first\n\n*/</script>");
        local.ApplySyntaxAttributes(preview.get(), true);
        auto blank = std::next(local.m_Lines->m_LineList.begin());
        local.GetSyntax()->InitNextWord2(blank, 0);
        CHECK(local.GetSyntax()->nw_CurrentBgColor == paper);
        // Newline indicators are document decorations, alongside line
        // numbers. They keep the outer space ink on the inherited paper.
        local.SetShowEndOfLine(true);
        local.GetSyntax()->GetAttributes(aeSpace)->color = *wxGREEN;
        wxBitmap marker(240, local.m_RowHeight);
        wxMemoryDC markerDC(marker);
        markerDC.SetFont(*local.m_TextFont);
        local.PaintTextLines(&markerDC, wxRect(0, 0, 240, local.m_RowHeight), 1, 1, outer);
        markerDC.SelectObject(wxNullBitmap);
        const auto markerImage = marker.ConvertToImage();
        int ink = 0;
        for (int x = 0; x < markerImage.GetWidth(); ++x)
            for (int y = 0; y < markerImage.GetHeight(); ++y)
                if (markerImage.GetGreen(x, y) > 200 && markerImage.GetRed(x, y) < 80) ++ink;
        CHECK(ink > 0);
        local.SetSyntax("Plain Text");
        CHECK(!local.GetSyntax()->m_Lexer && !local.GetSyntax()->m_Embedded);
        local.SetText(source);
        verifyReopen(local);
    }

    static void inheritedEditing()
    {
        auto &frame = *g_MainFrame;
        auto &config = *frame.m_Config;
        config.Write("/MadEdit/TrimTrailingSpacesOnSave", 0L);
        config.Write("/MadEdit/InsertSpacesInsteadOfTab", 0L);
        for (auto base : {"UNIX Configuration", "JSON"})
        {
            config.Write(wxString("/EditingLanguages/") + base + "/TrimTrailingSpacesOnSave", 2L);
            config.Write(wxString("/EditingLanguages/") + base + "/InsertSpacesInsteadOfTab", 1L);
        }
        frame.Settings().Load(config);
        for (const auto &entry : std::map<wxString, bool>{
                 {"Makefile", true}, {"win.mak", true}, {"CMakeLists.txt", true},
                 {"GNUmakefile", false}, {"defs.mk", false}, {"flags.cmake", false},
                 {"tsconfig.json", true}, {"values.jsonc", false}})
        {
            const auto path = wxGetCwd() + "/samples/" + entry.first;
            frame.OpenFile(path, true);
            CHECK(g_ActiveMadEdit && g_ActiveMadEdit->GetFileName() == path);
            auto values = frame.Settings().Get(frame, *g_ActiveMadEdit).Resolve();
            CHECK(values[MadSettings::TrimOnSave].Value() == (entry.second ? 2 : 0));
            CHECK(values[MadSettings::Spaces].Value() == int(entry.second));
            CHECK(frame.ExecuteCommand("menuCloseAll"));
        }
    }

    static void inheritedPalettes(bool overridden)
    {
        using E = MadEmbedded;
        open("md", "Markdown", "~~~js\n'x'\n~~~\n~~~ts\n'y'\n~~~", {});
        auto *md = g_ActiveMadEdit;
        open("vue", "Vue", "<script lang='ts'>'x'</script>", {});
        auto *vue = g_ActiveMadEdit;
        open("ts", "TypeScript", "'x'", {});
        auto *ts = g_ActiveMadEdit;
        open("jsx", "JSX", "'x'", {});
        auto *jsx = g_ActiveMadEdit;
        open("tsx", "TSX", "'x'", {});
        auto *tsx = g_ActiveMadEdit;
        auto color = [](MadSyntax *syntax) -> wxColour & { return syntax->GetAttributes(aeString)->color; };
        auto check = [&](wxColour jsColor, wxColour tsColor) {
            auto &defs = md->GetSyntax()->m_Embedded->definitions;
            CHECK(color(defs[E::JavaScript].get()) == jsColor);
            CHECK(color(defs[E::TypeScript].get()) == tsColor);
            CHECK(color(vue->GetSyntax()->m_Embedded->definitions[E::TypeScript].get()) == tsColor);
            CHECK(color(ts->GetSyntax()) == tsColor);
            CHECK(color(jsx->GetSyntax()) == jsColor && color(tsx->GetSyntax()) == jsColor);
        };
        MadHighlightingDialog dialog(g_MainFrame, wxID_ANY);
        auto *parent = dialog.GetSyntax("JavaScript");
        const auto original = color(parent), originalTS = color(ts->GetSyntax());
        const wxColour ink(25, 56, 89);
        color(parent) = ink;
        dialog.SetToModifiedSyntax(parent);
        check(ink, overridden ? originalTS : ink);
        auto *child = dialog.GetSyntax("TypeScript");
        CHECK(color(child) == (overridden ? originalTS : ink));
        CHECK(dialog.GetSyntax("JavaScript") == parent);
        color(parent) = *wxBLACK;
        dialog.SetToModifiedSyntax(parent);
        child = dialog.GetSyntax("TypeScript");
        const auto inherited = overridden ? originalTS : *wxBLACK;
        CHECK(color(child) == inherited);
        color(child) = *wxGREEN;
        dialog.SetToModifiedSyntax(child);
        color(child) = inherited;
        dialog.SetToModifiedSyntax(child);
        CHECK(dialog.GetSyntax("JavaScript") == parent);
        color(parent) = ink;
        dialog.SetToModifiedSyntax(parent);
        child = dialog.GetSyntax("TypeScript");
        CHECK(color(child) == (overridden ? originalTS : ink));
        color(child) = *wxGREEN;
        dialog.SetToModifiedSyntax(child);
        color(parent) = *wxBLUE;
        dialog.SetToModifiedSyntax(parent);
        check(*wxBLUE, *wxGREEN);
        dialog.FreeSyntax(true);
        check(original, originalTS);
        parent = dialog.GetSyntax("JavaScript");
        color(parent) = ink;
        dialog.SetToModifiedSyntax(parent);
        dialog.FreeSyntax(false);
        check(ink, overridden ? originalTS : ink);
        CHECK(wxFileExists(MadSyntax::GetAttributeFileByTitle("TypeScript")) == overridden);
        if (overridden)
        {
            parent = dialog.GetSyntax("JavaScript");
            color(parent) = *wxBLUE;
            dialog.SetToModifiedSyntax(parent);
            CHECK(color(dialog.GetSyntax("TSX")) == *wxBLUE);
            CHECK(dialog.GetSyntax("JavaScript") == parent);
            color(parent) = *wxGREEN;
            dialog.SetToModifiedSyntax(parent);
            child = dialog.GetSyntax("TSX");
            child->GetAttributes(aeNumber)->style ^= fsItalic;
            dialog.SetToModifiedSyntax(child);
            dialog.FreeSyntax(false);
            check(*wxGREEN, originalTS);
        }
        for (auto *editor : {md, vue, ts, jsx, tsx}) verifyReopen(*editor);
        CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
    }

    static void scriptPreferences()
    {
        auto &frame = *g_MainFrame;
        auto &config = *frame.m_Config;
        config.Write("/EditingLanguages/JavaScript/TabColumns", 3L);
        config.Write("/EditingLanguages/TypeScript/IndentColumns", 5L);
        config.Write("/EditingLanguages/JavaScript/TrimTrailingSpacesOnSave", 2L);
        config.Write("/EditingLanguages/TypeScript/TrimTrailingSpacesOnSave", 0L);
        config.Write("/Snippets/JavaScript/alias", "legacy");
        frame.Settings().Load(config);
        CHECK(frame.Shortcuts().Save("syntax=JavaScript | Ctrl-9 | menuColumnMode").empty());
        const auto stroke = StringToShortCut("Ctrl-9");
        frame.OpenFile("", false);
        auto &edit = *g_ActiveMadEdit;
        config.Write("/MadEdit/TrimTrailingSpacesOnSave", 2L);
        for (auto base : {"UNIX Configuration", "Windows Registry File", "JSON"})
        {
            config.Write(wxString("/EditingLanguages/") + base + "/TrimTrailingSpacesOnSave", 0L);
            config.Write(wxString("/EditingLanguages/") + base + "/InsertSpacesInsteadOfTab", 0L);
        }
        config.Write("/MadEdit/InsertSpacesInsteadOfTab", 1L);
        frame.Settings().Load(config);
        for (auto title : {"Makefile", "CMake", "INI", "JSONC"})
        {
            edit.SetSyntax(title);
            auto layers = frame.Settings().Get(frame, edit);
            CHECK(layers.Resolve()[MadSettings::TrimOnSave].Value() == 0);
            CHECK(layers.Resolve()[MadSettings::Spaces].Value() == 0);
            layers.language[MadSettings::TrimOnSave] = 1;
            CHECK(frame.Settings().Commit(frame, edit, layers));
            CHECK(frame.Settings().Get(frame, edit).Resolve()[MadSettings::TrimOnSave].Value() == 1);
        }
        config.Write("/MadEdit/TrimTrailingSpacesOnSave", 0L);
        frame.Settings().Load(config);
        edit.SetSyntax("JavaScript");
        const wxColour old(20, 40, 60);
        edit.GetSyntax()->GetAttributes(aeString)->color = old;
        edit.GetSyntax()->SaveAttributes();
        edit.SetSyntax("TypeScript");
        frame.Settings().Update(frame, edit, true);
        CHECK(edit.GetTabColumns() == 3 && edit.GetIndentColumns() == 5);
        auto draft = frame.Settings().Begin(frame, &edit);
        CHECK(!draft.layers.language[MadSettings::TabColumns]);
        CHECK(draft.layers.Resolve()[MadSettings::TrimOnSave].Value() == 0);
        draft.layers.language[MadSettings::TrimOnSave].reset();
        draft.layers.language[MadSettings::TabColumns] = 3;
        CHECK(draft.layers.Resolve()[MadSettings::TrimOnSave].Value() == 2);
        CHECK(!draft.Warnings().empty() && draft.Warnings().Last().Contains("untouched"));
        CHECK(frame.Settings().Save(frame, draft));
        CHECK(config.ReadLong("/EditingLanguages/TypeScript/TabColumns", 0L) == 3);
        CHECK(!config.HasEntry("/EditingLanguages/TypeScript/TrimTrailingSpacesOnSave"));
        CHECK(frame.Settings().Get(frame, edit).Resolve()[MadSettings::TrimOnSave].Value() == 2);
        CHECK(edit.GetSyntax()->GetAttributes(aeString)->color == old);
        wxFileOffset from = 0;
        CHECK(edit.Completions(true, from).at("alias") == "legacy");
        CHECK(frame.Shortcuts().Lookup(edit, stroke, 0) == "menuColumnMode");
        config.Write("/Snippets/TypeScript/alias", "specific");
        CHECK(edit.Completions(true, from).at("alias") == "specific");
        CHECK(frame.Shortcuts().Save("syntax=JavaScript | Ctrl-9 | menuColumnMode\n"
                                     "syntax=TypeScript | Ctrl-9 | menuTextMode").empty());
        CHECK(frame.Shortcuts().Lookup(edit, stroke, 0) == "menuTextMode");
        edit.GetSyntax()->GetAttributes(aeString)->color = *wxRED;
        edit.GetSyntax()->SaveAttributes();
        edit.SetSyntax("JavaScript");
        CHECK(edit.GetSyntax()->GetAttributes(aeString)->color == old);
        CHECK(edit.Completions(true, from).at("alias") == "legacy");
        CHECK(frame.Shortcuts().Lookup(edit, stroke, 0) == "menuColumnMode");
        edit.SetSyntax("TypeScript");
        CHECK(edit.GetSyntax()->GetAttributes(aeString)->color == *wxRED);
        for (auto title : {"JSX", "TSX"})
        {
            edit.SetSyntax(title);
            frame.Settings().Update(frame, edit, true);
            CHECK(edit.GetTabColumns() == 3 && edit.GetSyntax()->GetAttributes(aeString)->color == old);
            CHECK(edit.Completions(true, from).at("alias") == "legacy");
            CHECK(frame.Shortcuts().Lookup(edit, stroke, 0) == "menuColumnMode");
        }
        CHECK(frame.ExecuteCommand("menuCloseAll"));
    }

    // Each row specifies a file name, title, source and optional ordered
    // style checks. Numeric styles refer to the existing keyword groups.
    // Additional interactions outside the frozen four-snapshot runner.
    static void measureSwitchingAndInput()
    {
        using Clock = std::chrono::steady_clock;
        struct Input { const char *extension, *title, *row; };
        const auto *element = "const x = <Panel value={count}/>;\n";
        const auto *component = "<script>let count = 1;</script>\n<style>p { color: red; }</style>\n";
        const Input inputs[] = {
            {"tf", "Terraform", "variable \"name\" { type = string }\n"},
            {"proto", "Protocol Buffers", "message X { int32 id = 1; }\n"},
            {"sv", "SystemVerilog", "always_ff @(posedge clk) q <= d;\n"},
            {"js", "JavaScript", element}, {"jsx", "JSX", element}, {"tsx", "TSX", element},
            {"vue", "Vue", component}, {"svelte", "Svelte", component}
        };
        for (const auto &input : inputs)
        {
            wxString text;
            while (text.size() < 128 * 1024) text += input.row;
            open(input.extension, input.title, text, {});
            auto &edit = *g_ActiveMadEdit;
            edit.SetCaretPosition(0);
            edit.Update();
            auto measure = [&](const char *name, auto action, auto verify) {
                std::array<double, 100> ms;
                for (size_t i = 0; i < ms.size(); ++i)
                {
                    auto start = Clock::now();
                    action(i);
                    edit.Update();
                    ms[i] = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
                    verify(i);
                }
                std::sort(ms.begin(), ms.end());
                printf("%s,%s,%.6f,%.6f\n", input.extension, name, (ms[49]+ms[50])/2, ms[94]);
            };
            measure("switch", [&](size_t) {
                edit.SetSyntax("Plain Text");
                edit.SetSyntax(input.title);
            }, [&](size_t) { CHECK(edit.GetSyntaxTitle() == input.title); });
            const auto size = edit.GetFileSize();
            if (input.row == element || input.row == component)
            {
                const wxString insert = input.row == component ? component : element;
                CHECK(edit.PutTextToClipboard(insert));
                measure("paste", [&](size_t) { edit.PasteFromClipboard(); }, [&](size_t) {
                    CHECK(edit.GetFileSize() == size + wxFileOffset(insert.size()));
                    edit.Undo();
                    edit.Update();
                    CHECK(edit.GetFileSize() == size && !edit.IsModified());
                });
            }
            if (input.row == element)
            {
                measure("angles", [&](size_t i) { edit.ProcessCommand(i % 2 ? '>' : '<'); },
                        [&](size_t i) { CHECK(edit.GetFileSize() == size + wxFileOffset(i+1)); });
                while (edit.IsModified()) { CHECK(edit.CanUndo()); edit.Undo(); }
                CHECK(edit.GetFileSize() == size);
            }
            CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
        }
    }

    static void fixtures()
    {
        streamingEdits();
        auto *menu = g_MainFrame->GetMenuBar()->FindItem(menuSyntax)->GetSubMenu();
        CHECK(menu && menu->GetMenuItemCount() == MadSyntax::GetSyntaxCount());
        if (wxGetenv("MADEDIT_EXTRA_SYNTAX")) CHECK(menu->GetMenuItemCount() > 200);
        g_MainFrame->OpenFile("", false);
        std::set<int> ids;
        for (size_t i = 0; i < menu->GetMenuItemCount(); ++i)
        {
            const auto *item = menu->FindItemByPosition(i);
            CHECK(item->GetItemLabelText() == MadSyntax::GetSyntaxTitle(i));
            const auto id = item->GetId();
            CHECK(ids.insert(id).second);
            if (i < 199) CHECK(id == menuSyntax1 + int(i));
            else CHECK(id < menuSyntax1 || id > menuSyntax199);
            if (i == 198 || i == 199 || i + 1 == menu->GetMenuItemCount())
            {
                wxCommandEvent event(wxEVT_MENU, id);
                CHECK(g_MainFrame->ProcessWindowEvent(event));
                CHECK(g_ActiveMadEdit->GetSyntaxTitle() == MadSyntax::GetSyntaxTitle(i));
            }
        }
        CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
        for (bool clipped : {false, true})
        {
            MadSessionTab tab;
            tab.document.path = wxGetCwd() + "/draft";
            tab.document.encoding = "UTF-8";
            const std::string source = clipped ? std::string(4082, '\n') + "#!/bin/python30" : "#!/usr/bin/env python3";
            tab.document.bytes.assign(source.begin(), source.end());
            g_MainFrame->OpenFile("", false);
            g_ActiveMadEdit->RestoreDraft(tab, false);
            CHECK(g_ActiveMadEdit->GetSyntaxTitle() == (clipped ? "Plain Text" : "Python"));
            CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
        }
        for (auto file : {"CMakeLists.txt", "mingw64.cmake"})
        {
            const auto path = wxGetCwd() + "/build-files/" + file;
            if (!wxFileExists(path)) continue;
            g_MainFrame->OpenFile(path, true);
            CHECK(g_ActiveMadEdit->GetFileName() == path && g_ActiveMadEdit->GetSyntaxTitle() == "CMake");
            CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
        }
        wxTextFile rows;
        CHECK(rows.Open("syntax-cases.tsv", wxConvUTF8));
        if (wxFileExists("binary.plist"))
        {
            g_MainFrame->OpenFile(wxGetCwd() + "/binary.plist", true);
            CHECK(g_ActiveMadEdit && g_ActiveMadEdit->GetSyntaxTitle() != "XML");
            CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
        }
        CHECK(wxMkdir("samples") && wxMkdir("saved"));
        for (size_t i = 0; i < rows.GetLineCount(); ++i)
        {
            if (rows[i].empty() || rows[i].StartsWith("#")) continue;
            auto fields = wxSplit(rows[i], '\t', 0);
            CHECK(fields.size() >= 3);
            auto name = fields[0], title = fields[1], text = fields[2];
            if (text == "<empty>") text.clear();
            text.Replace("\\n", "\n");
            text.Replace("\\t", "\t");
            const auto path = wxGetCwd() + "/samples/" + name;
            wxFile file(path, wxFile::write);
            CHECK(file.IsOpened() && (text.empty() || file.Write(text, wxConvUTF8)) && file.Close());
            g_MainFrame->OpenFile(path, true);
            auto &edit = *g_ActiveMadEdit;
            CHECK(edit.GetFileName() == path);
            if (edit.GetSyntaxTitle() != title)
                throw std::runtime_error((name + " expected " + title + ", got " + edit.GetSyntaxTitle()).ToStdString());

            auto verify = [&](MadEdit &view) {
                auto *syntax = view.GetSyntax();
                wxString actual;
                std::vector<wxColour> colors;
                std::vector<bool> bold;
                auto &lines = view.m_Lines->m_LineList;
                for (auto line = lines.begin(); line != lines.end(); ++line)
                {
                    if (line != lines.begin()) {
                        actual += '\n';
                        colors.emplace_back();
                        bold.push_back(false);
                    }
                    syntax->InitNextWord2(line, 0);
                    int width;
                    while (int count = syntax->NextWord(width))
                    {
                        for (int j = 0; j < count; ++j)
                            actual += wxChar(syntax->nw_Word[j]);
                        colors.insert(colors.end(), count, syntax->nw_Color);
                        bold.insert(bold.end(), count, syntax->nw_Font->GetWeight() == wxFONTWEIGHT_BOLD);
                    }
                }
                CHECK(actual == text);
                size_t start = 0;
                for (size_t j = 3; j < fields.size(); ++j)
                {
                    auto token = fields[j].Mid(2);
                    token.Replace("\\t", "\t");
                    const auto pos = text.find(token, start);
                    CHECK(!token.empty() && pos != wxString::npos);
                    const char type = fields[j][0];
                    const MadAttributes *attr = nullptr;
                    if (type == 'j')
                    {
                        static std::unique_ptr<MadSyntax> js(MadSyntax::GetSyntaxByTitle("JavaScript"));
                        attr = &js->m_CustomKeyword[0].m_Attr;
                    }
                    else if (type == 'k' || type == 'b')
                    {
                        auto id = type == 'k' ? MadEmbedded::Cpp : MadEmbedded::Python;
                        auto *child = syntax->m_Embedded->definitions[id].get();
                        CHECK(child);
                        attr = &child->m_CustomKeyword.at(0).m_Attr;
                    }
                    else if (type == 'y' || type == 'p')
                    {
                        auto id = type == 'y' ? MadEmbedded::TypeScript : MadEmbedded::CSS;
                        auto *child = syntax->m_Embedded->definitions[id].get();
                        CHECK(child);
                        attr = &child->m_CustomKeyword.at(type == 'y' ? 4 : 1).m_Attr;
                    }
                    else if (type >= '1' && type <= '9')
                        attr = &syntax->m_CustomKeyword.at(type - '1').m_Attr;
                    else
                    {
                        static const std::map<char, MadAttributeElement> styles = {
                            {'t', aeText}, {'s', aeString}, {'n', aeNumber}, {'a', aeSpecialWord},
                            {'h', aeDirective}, {'c', aeComment}, {'d', aeDelimiter}, {'w', aeSpace}
                        };
                        attr = syntax->GetAttributes(styles.at(type));
                    }
                    start = pos + token.size();
                    for (size_t k = pos; k < start; ++k)
                        if (colors[k] != attr->color ||
                            (text[k] != '\t' && bold[k] != bool(attr->style & fsBold)))
                            throw std::runtime_error((name + " wrong style for " + fields[j] +
                                " at " + wxString::Format("%zu", k)).ToStdString());
                }
            };
            verify(edit);
            if (name == "jsconfig.json")
            {
                edit.SetCaretPosition(0);
                edit.ProcessCommand(ecDelete);
                CHECK(edit.IsModified());
                verifyReopen(edit);
                edit.Undo();
                verifyReopen(edit);
                verify(edit);
            }
            edit.SetCaretPosition(0);
            edit.ProcessCommand('x');
            wxString changed;
            edit.GetText(changed);
            CHECK(edit.IsModified() && changed == "x" + text);
            edit.Undo();
            verify(edit);
            const wxString alternate = title == MadPlainTextTitle ? "C/C++" : MadPlainTextTitle;
            edit.SetSyntax(alternate);
            CHECK(edit.GetSyntaxTitle() == alternate);
            edit.SetSyntax(title);
            CHECK(edit.GetSyntaxTitle() == title);
            verify(edit);
            const auto saved = wxGetCwd() + "/saved/" + name;
            CHECK(edit.SaveToFile(saved));
            CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
            g_MainFrame->OpenFile(saved, true);
            CHECK(g_ActiveMadEdit->GetSyntaxTitle() == title);
            verify(*g_ActiveMadEdit);
            if (name.StartsWith("quoted."))
            {
                g_ActiveMadEdit->SetCaretPosition(0);
                CHECK(g_ActiveMadEdit->FindTextNext("alpha", false, true, true) == SR_YES);
            }
            wxString copy;
            g_ActiveMadEdit->GetText(copy);
            CHECK(copy == text && g_MainFrame->ExecuteCommand("menuCloseAll"));
        }
    }

    static void run()
    {
        for (auto ext : {"md", "markdown"})
            open(ext, "Markdown", L"# 標題\n```cpp\n\"中文\"\n```\nend\n~~~\ncode\n~~~\n",
                 {"hhh", "cccccc", "ssss", "ccc", "ttt", "ccc", "cccc", "ccc"});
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

static void checkIconPixels(const wxImage &actual, const wxImage &desktop)
{
    // XPM masks and RGBA images may use different RGB values for transparent pixels.
    CHECK(actual.IsOk() && actual.GetSize() == desktop.GetSize());
    for (int y = 0; y < desktop.GetHeight(); ++y)
        for (int x = 0; x < desktop.GetWidth(); ++x)
        {
            CHECK(actual.IsTransparent(x, y) == desktop.IsTransparent(x, y));
            if (desktop.IsTransparent(x, y)) continue;
            CHECK(actual.GetRed(x, y) == desktop.GetRed(x, y));
            CHECK(actual.GetGreen(x, y) == desktop.GetGreen(x, y));
            CHECK(actual.GetBlue(x, y) == desktop.GetBlue(x, y));
        }
}

static void testDesktopIcon()
{
    const wxBitmap launcher("madedit-nova.xpm", wxBITMAP_TYPE_XPM);
    CHECK(launcher.IsOk() && launcher.GetSize() == wxSize(48, 48));
    const wxImage desktop = launcher.ConvertToImage();
    CHECK(desktop.IsOk() && desktop.IsTransparent(0, 0) && !desktop.IsTransparent(24, 24));
    const wxIcon icon = g_MainFrame->GetIcons().GetIconOfExactSize(launcher.GetSize());
    CHECK(icon.IsOk());
    checkIconPixels(wxBitmap(icon).ConvertToImage(), desktop);
    MadAboutDialog about(g_MainFrame);
    checkIconPixels(about.WxStaticBitmap1->GetBitmap().ConvertToImage(), desktop);

    const wxBitmap menuIcon("madedit-nova-menu.xpm", wxBITMAP_TYPE_XPM);
    CHECK(menuIcon.IsOk() && menuIcon.GetSize() == wxSize(16, 15));
    const auto *item = g_MainFrame->GetMenuBar()->FindItem(menuAbout);
    CHECK(item && item->GetBitmap().IsOk());
    checkIconPixels(item->GetBitmap().ConvertToImage(), menuIcon.ConvertToImage());
}

static void testTasks()
{
    auto wait = [](MadRequest &request) {
        wxStopWatch timer;
        while (request.Pending() && timer.Time() < 3000)
        {
            wxTheApp->ProcessPendingEvents();
            wxMilliSleep(1);
        }
        CHECK(!request.Pending());
    };
    bool bad = false, complete = false;
    wxSemaphore started, release;
    MadTaskQueue queue(2, 3, 100);
    MadRequest current, blocked, queued;
    auto stale = [&](auto) { bad = true; };
    auto ok = [](const MadTask &) { return MadTaskStatus::Ok; };
    CHECK(queue.Submit(current, 101, ok, stale) == MadTaskStatus::Limit);
    auto slow = [&](const MadTask &task) {
        task.Progress(1);
        started.Post();
        release.WaitTimeout(3000);
        return MadTaskStatus::Failed;
    };
    CHECK(queue.Submit(current, 40, slow, stale, stale) == MadTaskStatus::Ok);
    auto id = current.Id();
    CHECK(started.WaitTimeout(3000) == wxSEMA_NO_ERROR);
    CHECK(queue.Submit(blocked, 61, ok, stale) == MadTaskStatus::Limit);
    size_t count = 0;
    CHECK(queue.Submit(current, 10, [](const MadTask &task) -> MadTaskStatus {
        task.Progress(7);
        throw std::runtime_error("test error");
    }, [&](MadTaskStatus status) {
        complete = wxIsMainThread() && status == MadTaskStatus::Failed;
    }, [&](size_t value) { if (wxIsMainThread()) count = value; }) == MadTaskStatus::Ok);
    CHECK(current.Id() && current.Id() != id);
    wait(current);
    CHECK(complete && count == 7 && !bad);
    release.Post();
    {
        MadRequest temporary;
        CHECK(queue.Submit(temporary, 5, ok, stale) == MadTaskStatus::Ok);
    }
    CHECK(queue.Submit(blocked, 5, ok, [](auto){}) == MadTaskStatus::Ok);
    wait(blocked);
    CHECK(!bad);
    queue.Shutdown();

    MadTaskQueue serial(1, 2);
    std::atomic<bool> ran{false}, stopped{false};
    CHECK(serial.Submit(blocked, 5, [&](const MadTask &task) {
        started.Post();
        while (!task.Cancelled()) wxMilliSleep(1);
        stopped = true;
        return MadTaskStatus::Cancelled;
    }, stale) == MadTaskStatus::Ok);
    CHECK(started.WaitTimeout(3000) == wxSEMA_NO_ERROR);
    CHECK(serial.Submit(queued, 5, [&](const MadTask &) {
        ran = true;
        return MadTaskStatus::Ok;
    }, stale) == MadTaskStatus::Ok);
    CHECK(serial.Submit(current, 5, ok, stale) == MadTaskStatus::Limit);
    serial.Shutdown();
    wxTheApp->ProcessPendingEvents();
    CHECK(stopped && !ran && !bad && !queued.Pending() && !blocked.Pending());

    using Priority = MadTaskPriority;
    std::vector<int> order;
    MadTaskQueue ordered(1, 5, 80);
    MadRequest low, high, first, second;
    auto record = [&](int id) { return [&, id](MadTaskStatus) { order.push_back(id); }; };
    CHECK(ordered.Submit(blocked, 1, slow, record(0)) == MadTaskStatus::Ok);
    CHECK(started.WaitTimeout(3000) == wxSEMA_NO_ERROR);
    CHECK(ordered.Submit(low, 71, ok, stale, {}, Priority::Background) == MadTaskStatus::Limit);
    CHECK(ordered.Submit(low, 70, ok, stale, {}, Priority::Background) == MadTaskStatus::Ok);
    CHECK(ordered.Submit(queued, 1, ok, stale, {}, Priority::Background) == MadTaskStatus::Limit);
    low.Cancel();
    CHECK(ordered.Submit(low, 70, ok, record(4), {}, Priority::Background) == MadTaskStatus::Ok);
    CHECK(ordered.Submit(first, 2, ok, record(2)) == MadTaskStatus::Ok);
    CHECK(ordered.Submit(second, 2, ok, record(3)) == MadTaskStatus::Ok);
    CHECK(ordered.Submit(high, 5, ok, record(1), {}, Priority::Interactive) == MadTaskStatus::Ok);
    release.Post();
    wait(low);
    CHECK(!bad && order == std::vector<int>({0, 1, 2, 3, 4}));
    CHECK(ordered.Submit(queued, 80, ok, record(5)) == MadTaskStatus::Ok);
    wait(queued);
    ordered.Shutdown();
    CHECK(ordered.Submit(queued, 1, ok, stale) == MadTaskStatus::Cancelled);
}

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
#ifdef __WXGTK__
    const int flags = wxACCEL_ALT | wxACCEL_SHIFT;
    const auto underscore = ShortCut(flags, '_');
    auto underscoreCommand = [&] {
        entries.clear();
        keys.BuildAccelEntries(true, entries);
        for (const auto &entry : entries)
            if (entry.GetKeyCode() == '_' && entry.GetFlags() == flags) return entry.GetCommand();
        return wxNOT_FOUND;
    };
    keys.SetMenuOverrides({{ShortCut(flags, '-'), menuNavigateForward}});
    CHECK(underscoreCommand() == menuNavigateForward);
    keys.SetMenuOverrides({});
    CHECK(underscoreCommand() == wxNOT_FOUND);
    keys.Add(underscore, true, menuWordCount, true);
    keys.SetMenuOverrides({{ShortCut(flags, '-'), menuNavigateForward}});
    CHECK(underscoreCommand() == menuWordCount);
    keys.SetMenuOverrides({});
    CHECK(underscoreCommand() == menuWordCount);
#endif
}

static MadCommandInfo lookup(const wxString &id)
{
    for (const auto &command : g_MainFrame->ListCommands())
        if (command.id == id)
            return command;
    throw std::runtime_error("Missing command " + id.ToStdString());
}

static void testMenuGroups()
{
    auto *bar = g_MainFrame->GetMenuBar();
    auto topMenu = [bar](const wxString &name) {
        const int index = bar->FindMenu(name);
        CHECK(index != wxNOT_FOUND);
        return bar->GetMenu(index);
    };
    auto checkItems = [](wxMenu *menu, std::initializer_list<int> ids) {
        for (int id : ids)
        {
            auto *item = menu->FindItem(id);
            CHECK(item && item->GetMenu() == menu);
        }
    };
    auto group = [](wxMenu *parent, int id) {
        auto *item = parent->FindItem(id);
        CHECK(item && item->GetMenu() == parent && item->GetSubMenu());
        return item->GetSubMenu();
    };

    auto *edit = topMenu("Edit");
    checkItems(edit, {menuUndo, menuRedo, menuCut, menuCopy, menuPaste, menuDelete, menuSelectAll});
    checkItems(group(edit, menuMultipleSelections), {menuSelectNext, menuSplitLines});
    checkItems(group(edit, menuLineOperations), {menuCutLine, menuDeleteLine, menuDuplicateLines, menuJoinLines});
    checkItems(group(edit, menuInsert), {menuInsertSnippet, menuInsertTabChar, menuInsertDateTime});
    checkItems(group(edit, menuIndentation), {menuTabAutoIndent, menuTabUseSpaces, menuTabWidth, menuIndentWidth,
                                             menuInheritIndentation, menuIndentOptions});
    checkItems(group(edit, menuFolding), {menuFold, menuUnfoldAll});
    checkItems(group(edit, menuChanges), {menuNextChange, menuRevertChange});
    checkItems(group(edit, menuMacros), {menuRecordMacro, menuDeleteMacro});

    auto *view = topMenu("View");
    checkItems(view, {menuEncoding, menuSyntax, menuFullScreen, menuTextMode, menuColumnMode, menuHexMode});
    checkItems(group(view, menuDocumentHighlighting), {menuHighlightInherit, menuHighlightBasic, menuHighlightFull, menuHighlightOff});
    checkItems(group(view, menuWordWrap), {menuNoWrap, menuWrapByWindow, menuWrapByColumn});
    checkItems(group(view, menuLineMarkers), {menuDisplayLineNumber, menuShowEndOfLine, menuShowTabChar,
                                             menuShowSpaceChar, menuMarkActiveLine, menuMarkBracePair});
    checkItems(group(view, menuChangeTracking), {menuIncrementalDiff, menuDiffDisk, menuDiffHead, menuDiffIndex});
    checkItems(group(view, menuAppearance), {menuDarkTheme, menuSideBar, menuMinimap, menuDisplayOptions});
    checkItems(group(view, menuViewGroups), {menuSplitView, menuAddView, menuSingleView, menuMergeGroups});
}

static void testCommands()
{
    std::set<wxString> ids;
    wxFile keymap("factory-keys.tsv", wxFile::write);
    CHECK(keymap.IsOpened());
    for (const auto &command : g_MainFrame->ListCommands())
    {
        CHECK(!command.id.empty() && !command.title.empty());
        CHECK(ids.insert(command.id).second);
        CHECK(keymap.Write(command.id + "\t" + wxJoin(command.keys, ',') + "\n", wxConvUTF8));
    }
    CHECK(keymap.Close());
    CHECK(!g_MainFrame->ExecuteCommand("missing"));
    CHECK(lookup("menuUserManual").keys[0] == "F1");
    const wxString root = wxGetCwd() + "/test 說明/";
    wxArrayString roots;
    roots.Add(root);
    const wxString english = root + "help/en/index.html";
    const wxString chinese = root + "help/zh-TW/index.html";
    CHECK(FindUserManual("en", roots).empty());
    for (const auto &file : {english, chinese})
    {
        CHECK(wxFileName::Mkdir(wxFileName(file).GetPath(), 0700, wxPATH_MKDIR_FULL));
        CHECK(wxFile(file, wxFile::write).IsOpened());
        CHECK(FindUserManual("zh_TW", roots) == file);
    }
    CHECK(FindUserManual("en_US", roots) == english);
    CHECK(FindUserManual("ja_JP", roots) == english);
    CHECK(FindUserManual("zh_HK", roots) == chinese);
    CHECK(FindUserManual("zh_CN", roots) == english);
    roots.Add(wxGetCwd() + "/");
    CHECK(FindUserManual("zh_TW", roots) == chinese);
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
    CHECK(lookup("menuPrint").keys.empty());
    CHECK(lookup("menuGotoAnything").keys[0] == "Ctrl-P");
    g_MainFrame->SetSublimeNavigation(false);
    CHECK(lookup("menuWrapByWindow").keys[0] == "Ctrl-W");

    auto checkDisplayOptions = [](bool enabled) {
        CHECK(g_ActiveMadEdit->GetDisplayLineNumber() == enabled);
        CHECK(g_ActiveMadEdit->GetShowEndOfLine() == enabled);
        CHECK(g_ActiveMadEdit->GetShowTabChar() == enabled);
        CHECK(g_ActiveMadEdit->GetShowSpaceChar() == enabled);
        auto *markers = g_MainFrame->GetMenuBar()->FindItem(menuLineMarkers)->GetSubMenu();
        markers->UpdateUI(g_MainFrame);
        for (int id : {menuDisplayLineNumber, menuShowEndOfLine, menuShowTabChar, menuShowSpaceChar})
            CHECK(markers->IsChecked(id) == enabled);
    };
    checkDisplayOptions(false);
    CHECK(g_MainFrame->ExecuteCommand("menuDisplayLineNumber"));
    CHECK(g_MainFrame->ExecuteCommand("menuShowEndOfLine"));
    CHECK(g_MainFrame->ExecuteCommand("menuShowTabChar"));
    CHECK(g_MainFrame->ExecuteCommand("menuShowSpaceChar"));
    checkDisplayOptions(true);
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
    checkDisplayOptions(true);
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
    if (MadSyntax::DarkTheme()) CHECK(input->GetBackgroundColour().GetLuminance() < 0.2);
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

static void testDocument()
{
    auto *frame = g_MainFrame;
    const auto draft = g_ActiveMadEdit->Document().Id();
    frame->OpenFile("", false);
    auto *editor = g_ActiveMadEdit;
    auto &doc = editor->Document();
    const auto id = doc.Id();
    CHECK(id != draft && frame->FindDocument(id) == editor);
    frame->CloseFile(0);
    CHECK(!frame->FindDocument(draft) && frame->FindDocument(id) == editor);

    auto changes = std::make_shared<std::vector<MadDocumentChange>>();
    doc.Observe([changes](const auto &event) { changes->push_back(event); });
    editor->SetEncoding("UTF-8");
    editor->SetRecordCaretMovements(false);
    editor->SetText(L"a中a");
    editor->SetCaretPosition(1);
    editor->SetEditMode(emColumnMode);
    editor->SetEditMode(emHexMode);
    editor->SetEditMode(emTextMode);
    const auto version = doc.Version();
    CHECK(changes->back().edits.at(0).inserted == 5);
    MadDocumentSnapshot copy;
    CHECK(editor->ReadSnapshot(4, copy) == MadReadResult::TooLarge);
    CHECK(editor->ReadSnapshot(5, copy) == MadReadResult::Success);
    CHECK(copy.id == id && copy.version == version && copy.bytes.size() == 5);
    CHECK(editor->ReplaceTextAll("a", "ab", false, true, false) == 2);
    CHECK(doc.Version() == version + 1);
    CHECK(changes->back().edits.size() == 2);
    CHECK(changes->back().edits[0].position == 4 && changes->back().edits[1].position == 0);
    editor->Undo();
    CHECK(changes->back().edits.size() == 2 && changes->back().edits[0].removed == 2);
    CHECK(editor->GetFileSize() == 5);
    editor->Redo();
    CHECK(changes->back().edits.size() == 2 && changes->back().edits[0].inserted == 2);
    CHECK(editor->GetFileSize() == 7 && doc.Version() == version + 3);
    CHECK(frame->ExecuteCommand("ecReturn"));
    CHECK(changes->back().before == version + 3 && changes->back().after == version + 4);
    editor->ConvertEncoding("UTF-16LE", cefNone);
    CHECK(changes->back().reset && doc.Version() == version + 5);
    CHECK(copy.bytes[4] == 'a');
    const auto path = wxGetCwd() + "/sample.txt";
    CHECK(wxMkdir("other"));
    const auto other = wxGetCwd() + "/other/sample.txt";
    CHECK(editor->SaveToFile(other) && doc.Id() == id);
    CHECK(editor->LoadFromFile(other, "UTF-16LE") && changes->back().reset);
    CHECK(doc.Version() == version + 6);
    frame->OpenFile(path, true);
    CHECK(g_ActiveMadEdit->Document().Id() != id && frame->FindDocument(id) == editor);
    frame->CloseFile(0);
    wxTheApp->ProcessPendingEvents();
    CHECK(!frame->FindDocument(id) && changes->back().closed);
    frame->OpenFile(other, true);
    CHECK(g_ActiveMadEdit->Document().Id() != id);
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testAnchors()
{
    MadAnchor left{0, MadAffinity::Left}, right{0};
    left.Apply({0, 0, 3});
    right.Apply({0, 0, 3});
    CHECK(left.pos == 0 && right.pos == 3);
    right.Apply({1, 5, 0});
    CHECK(right.pos == 1);
    MadDirectedRegion reverse{{2, 8}, true};
    reverse.range.Apply({8, 0, 2});
    reverse.range.Apply({0, 0, 3});
    CHECK(reverse.Start() == 13 && reverse.Finish() == 5);
    reverse.range.Apply({4, 10, 0});
    CHECK(reverse.Start() == reverse.Finish() && reverse.Start() == 4);
}

class MadRegionTest
{
public:
    static void edits()
    {
        g_MainFrame->OpenFile("", false);
        auto &edit = *g_ActiveMadEdit;
        edit.SetEncoding("UTF-8");
        edit.SetInsertNewLineType(nltDOS);
        edit.SetRecordCaretMovements(true);
        const auto text = [&] { wxString s; edit.GetText(s); return s; };
        const wxString original = L"中 a bb";
        edit.SetText(original);
        const MadSelectionSet group{{{{0, 3}, false}, {{4, 5}, true}, {{6, 8}, false}}, 1};
        CHECK(edit.SetSelections(group));
        const auto version = edit.Document().Version();
        edit.SetReadOnly(true);
        edit.ProcessCommand('q');
        edit.Delete();
        CHECK(edit.Document().Version() == version && text() == original);
        edit.SetReadOnly(false);

#if defined(__WXGTK__) && __has_include(<wx/private/textinput.h>)
        auto *client = wxFindTextInputClient(&edit);
        CHECK(client && client->IsTextInputEnabled());
        CHECK(client->UpdateComposition(L"輸", 1));
        CHECK(client->HasActiveComposition());
        client->CancelComposition();
        CHECK(!client->HasActiveComposition());
        CHECK(client->UpdateComposition(L"輸入", 2));
        CHECK(edit.Document().Version() == version && text() == original);
        CHECK(client->CommitComposition(L"輸入"));
        CHECK(!client->HasActiveComposition());
#else
        CHECK(edit.CommitText(L"輸入"));
#endif
        CHECK(edit.Document().Version() == version + 1 && text() == L"輸入 輸入 輸入");
        CHECK(edit.GetCaretPosition() == 13 && !edit.IsSelected());
        CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items.size() == 3);
        CHECK(edit.MultipleSelections()->primary == 1);
        for (size_t i = 0; i < 3; ++i)
            CHECK(edit.MultipleSelections()->items[i].Finish() == wxFileOffset(6 + 7 * i));
        edit.Undo();
        CHECK(text() == original && edit.GetCaretPosition() == 4 && edit.IsSelected());
        CHECK(edit.MultipleSelections() && edit.MultipleSelections()->primary == 1);
        for (size_t i = 0; i < 3; ++i)
        {
            CHECK(edit.MultipleSelections()->items.at(i).Start() == group.items[i].Start());
            CHECK(edit.MultipleSelections()->items.at(i).Finish() == group.items[i].Finish());
        }
        edit.Redo();
        CHECK(text() == L"輸入 輸入 輸入" && edit.GetCaretPosition() == 13);
        CHECK(edit.MultipleSelections() && edit.MultipleSelections()->primary == 1);
        edit.ProcessCommand('!');
        CHECK(text() == L"輸入! 輸入! 輸入!");
        edit.ProcessCommand(ecBackSpace);
        CHECK(text() == L"輸入 輸入 輸入");
        edit.Undo();
        edit.Undo();
        edit.Undo();
        CHECK(text() == original && edit.MultipleSelections());
        CHECK(edit.PutTextToClipboard(L"甲\n乙"));
        CHECK(g_MainFrame->ExecuteCommand("menuPaste"));
        CHECK(text() == L"甲\r\n乙 甲\r\n乙 甲\r\n乙" && !edit.CanRedo());
        edit.Undo();
        CHECK(g_MainFrame->ExecuteCommand("menuDelete"));
        CHECK(text() == "  " && edit.GetCaretPosition() == 1);
        edit.Undo();
        CHECK(text() == original);
        edit.Redo();
        CHECK(text() == "  " && edit.MultipleSelections());
        edit.Delete(); // adjacent deletions and a no-op at EOF
        CHECK(text().empty() && !edit.MultipleSelections());
        edit.Undo();
        CHECK(text() == "  " && edit.MultipleSelections()->items.size() == 3);

        edit.SetText(L"甲\r\n乙");
        edit.ToggleBOM();
        CHECK(edit.SetSelections({{{{3, 3}, false}, {{8, 8}, false}, {{11, 11}, false}}, 2}));
        edit.ProcessCommand(ecBackSpace);
        CHECK(text() == L"甲" && edit.GetFileSize() == 6);
        edit.Undo();
        CHECK(text() == L"甲\r\n乙" && edit.GetFileSize() == 11);
        edit.Delete();
        CHECK(text() == "\r\n" && edit.GetFileSize() == 5);

        edit.SetEncoding("BIG5");
        edit.SetText(L"甲乙");
        CHECK(edit.SetSelections({{{{0, 2}, false}, {{2, 4}, true}}, 1}));
        const auto big5 = edit.Document().Version();
        CHECK(edit.CommitText(L"中文\U0001f600"));
        CHECK(edit.PutTextToClipboard(L"中文\U0001f600"));
        edit.PasteFromClipboard();
        CHECK(edit.Document().Version() == big5 && text() == L"甲乙" && edit.MultipleSelections());
        CHECK(edit.CommitText(L"中文"));
        CHECK(text() == L"中文中文" && edit.GetFileSize() == 8);
        edit.Undo();
        CHECK(text() == L"甲乙" && edit.MultipleSelections()->primary == 1);

        edit.CollapseSelections();
        edit.SetRecordCaretMovements(false);
        edit.SetEncoding("UTF-8");
        wxString sparse = "a\n";
        for (int i = 0; i < 2200; ++i) sparse += wxString('x', 1000) + "\n";
        sparse += "b\nc";
        edit.SetText(sparse);
        const auto size = edit.GetFileSize();
        CHECK(edit.SetSelections({{{{0, 1}, true}, {{size - 2, size - 1}, false},
                                   {{size - 1, size}, false}}, 2}));
        edit.ProcessCommand('!');
        CHECK(edit.GetFileSize() == size && edit.GetLineCount() == 2202);
        CHECK(edit.MultipleSelections() && edit.GetCaretPosition() == size);
        edit.Undo();
        CHECK(edit.GetFileSize() == size && edit.GetLineCount() == 2203);
        CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items.front().reversed);
        edit.Redo();
        CHECK(edit.GetLineCount() == 2202 && edit.MultipleSelections()->primary == 2);
        wxString last;
        CHECK(edit.GetLine(last, 2201) && last == "b!!");
        // Deletion joins two separate line endings into a single CRLF.
        edit.SetText("a\rxx\nb xx");
        CHECK(edit.SetSelections({{{{2, 4}, false}, {{7, 9}, false}}}));
        edit.Delete();
        CHECK(text() == "a\r\nb ");
        CHECK(edit.GetLineCount() == 2);
        CHECK(edit.MultipleSelections());
        CHECK(edit.GetCaretPosition() == 1 && edit.MultipleSelections()->items.at(1).Finish() == 5);
        edit.Undo();
        CHECK(text() == "a\rxx\nb xx" && edit.GetLineCount() == 3);
        CHECK(edit.IsSelected() && edit.MultipleSelections()->items.at(1).Finish() == 9);
        edit.Redo();
        CHECK(text() == "a\r\nb " && edit.GetLineCount() == 2);
        CHECK(edit.MultipleSelections() && edit.GetCaretPosition() == 1);
        edit.ProcessCommand('!');
        CHECK(text() == "a!\r\nb !");
        // A later caret inside a coalesced UTF-16 write needs the same
        // adjustment, without losing primary direction on undo.
        edit.SetEncoding("UTF-16LE");
        edit.SetText("a xxX\rxx\nb");
        CHECK(edit.SetSelections({{{{4, 8}, false}, {{12, 16}, true}}, 1}));
        edit.Delete();
        CHECK(text() == "a X\r\nb" && edit.GetCaretPosition() == 6);
        CHECK(edit.MultipleSelections() && edit.MultipleSelections()->primary == 1);
        edit.Undo();
        CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items.at(1).reversed);
        edit.Redo();
        edit.ProcessCommand('!');
        CHECK(text() == "a !X!\r\nb");
        edit.SetEncoding("UTF-8");
        edit.SetText("ab\ncd");
        edit.SetCaretPosition(1);
        edit.ProcessCommand('q');
        CHECK(text() == "aqb\ncd");
        edit.Undo();
        CHECK(text() == "ab\ncd" && !edit.MultipleSelections());
        edit.SetEditMode(emColumnMode);
        edit.SetCaretPosition(4, 1, 4);
        edit.ProcessCommand('!');
        CHECK(text() == "a!b\nc!d");
        edit.Undo();
        CHECK(text() == "ab\ncd" && !edit.MultipleSelections());
        edit.SetEditMode(emHexMode);
        edit.SetCaretPosition(0, 0, 1);
        edit.Delete();
        CHECK(text() == "b\ncd");
        edit.Undo();
        CHECK(text() == "ab\ncd" && !edit.MultipleSelections());
        edit.SetEditMode(emTextMode);
        CHECK(edit.LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
        CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
    }

    static void run()
    {
        g_MainFrame->OpenFile("", false);
        auto &editor = *g_ActiveMadEdit;
        editor.SetDisplayLineNumber(true);
        editor.SetRecordCaretMovements(false);
        for (auto encoding : {"BIG5", "UTF-8"})
        {
            editor.SetEncoding(encoding);
            const bool unicode = editor.GetEncodingName() == "UTF-8";
            const int bytes = unicode ? 3 : 2;
            editor.SetText(L"ab中cdefghijklmnopqrst\r\n第二行");
            if (unicode) editor.ToggleBOM();
            const int start = unicode ? 3 : 0;
            CHECK(editor.LineStart(0) == start);
            const auto second = editor.LineStart(1);
            CHECK(editor.GetLineByPos(second - 1) == 0 && editor.GetLineByPos(second) == 1);
            editor.SetMaxColumns(8);
            editor.SetWordWrapMode(wwmWrapByColumn);
            editor.SetCaretPosition(second);
            CHECK(editor.m_CaretPos.rowid > 1);
            editor.SetCaretPosition(start + 2 + bytes, start + 2, start + 2 + bytes);
            const int x = editor.GetUCharWidth('a') + editor.GetUCharWidth('b') + editor.GetUCharWidth(L'中');
            const int scroll = editor.GetUCharWidth('a');
            editor.m_DrawingXPos = scroll;
            editor.SetGutterMarks({{0}, {second}});
            editor.SetTextMarks({{{start + 2, start + 2 + bytes}, {second, second + bytes}}, 0});
            editor.m_LineNumberAreaWidth = 30;
            wxBitmap bitmap(500, editor.m_RowHeight);
            wxMemoryDC dc(bitmap);
            dc.SetBackground(*wxWHITE_BRUSH);
            dc.Clear();
            editor.PaintMarks(dc, wxRect(0, 0, 500, editor.m_RowHeight), 0, 1);
            wxColour pixel;
            CHECK(dc.GetPixel(2, editor.m_RowHeight / 2, &pixel) && pixel != *wxWHITE);
            const int end = 30 + editor.m_LeftMarginWidth + x - scroll;
            CHECK(dc.GetPixel(end - 3, editor.m_RowHeight - 2, &pixel) && pixel.Red() > pixel.Green());
            CHECK(dc.GetPixel(end + 3, editor.m_RowHeight - 2, &pixel) && pixel == *wxWHITE);
            editor.SetTextMarks({});
            CHECK(editor.GutterMarks().size() == 2 && editor.GetSelectionSize() == bytes);
            const MadSelectionSet group{{{{start + 2, start + 2 + bytes}, false},
                                         {{start + 2 + bytes, second + bytes}, true},
                                         {{second + bytes, second + bytes}, false}}, 1};
            CHECK(editor.SetSelections(group));
            const auto saved = editor.CaptureView();
            CHECK(saved.selections && saved.selections->primary == 1);
            CHECK(saved.selection->reversed && saved.caret.pos == start + 2 + bytes);
            editor.m_DrawingXPos = scroll;
            editor.m_LineNumberAreaWidth = 30;
            dc.Clear();
            editor.PaintMarks(dc, wxRect(0, 0, 500, editor.m_RowHeight), 0, 1);
            CHECK(dc.GetPixel(end - 3, editor.m_RowHeight / 2, &pixel) && pixel != *wxWHITE);
            CHECK(dc.GetPixel(end + 3, editor.m_RowHeight / 2, &pixel) && pixel == *wxWHITE);
            dc.Clear();
            editor.m_DrawingXPos = 0;
            editor.PaintMarks(dc, wxRect(0, 0, 500, editor.m_RowHeight), editor.m_SelectionEnd->rowid, 1);
            const int caret = 30 + editor.m_LeftMarginWidth + editor.GetUCharWidth(L'第');
            CHECK(dc.GetPixel(caret, editor.m_RowHeight / 2, &pixel) && pixel != *wxWHITE);
            const auto version = editor.Document().Version();
            editor.ProcessCommand(ecDeleteLine);
            editor.ProcessCommand(ecIncreaseIndent);
            editor.ToUpperCase();
            CHECK(!g_MainFrame->ExecuteCommand("menuCutLine"));
            CHECK(editor.Document().Version() == version && editor.MultipleSelections());
            CHECK(!editor.SetSelections({{{{start + 3, second}, false}}})); // middle of 中
            CHECK(!editor.SetSelections({{{{second - 1, second}, false}}})); // CRLF
            CHECK(!editor.SetSelections({{{{start, editor.GetFileSize() + 1}, false}}}));
            CHECK(editor.MultipleSelections() == saved.selections);
            wxKeyEvent escape(wxEVT_KEY_DOWN);
            escape.m_keyCode = WXK_ESCAPE;
            editor.ProcessWindowEvent(escape);
            CHECK(!editor.MultipleSelections() && !editor.IsSelected());
            CHECK(editor.GetCaretPosition() == saved.caret.pos);
            for (auto mode : {emColumnMode, emHexMode})
            {
                editor.Visit(saved);
                CHECK(editor.MultipleSelections() && editor.MultipleSelections()->items.size() == 3);
                CHECK(editor.MultipleSelections()->items[1].reversed && editor.GetCaretPosition() == saved.caret.pos);
                editor.SetEditMode(mode);
                CHECK(!editor.MultipleSelections() && !editor.IsSelected());
                CHECK(editor.GetCaretPosition() == saved.caret.pos && !editor.SetSelections(group));
                editor.SetEditMode(emTextMode);
                CHECK(!editor.MultipleSelections());
            }
            editor.SetTextMarks({{{second, second + bytes}}});
            CHECK(editor.ReplaceTextAll("a", "aaa", false, true, false) == 1);
            CHECK(editor.TextMarks().ranges.empty() && editor.GutterMarks()[1].pos == second + 2);
            editor.Undo();
            CHECK(editor.GutterMarks()[1].pos == second);
            editor.SetWordWrapMode(wwmNoWrap);
        }
        CHECK(editor.LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
        CHECK(editor.GutterMarks().empty());
        CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
    }
};

static void testHistory()
{
    CHECK(MadParseLine(" 0x2A ") == 42 && MadParseLine("042") == 42);
    CHECK(!MadParseLine("99999999999999999999") && !MadParseLine("1x"));
    MadHistory history;
    MadViewState a, b, c, d;
    a.id = 1;
    b.id = 2;
    c.id = 3;
    d.id = 4;
    a.caret.pos = b.caret.pos = c.caret.pos = d.caret.pos = 1;
    history.Record(a, a);
    CHECK(!history.CanVisit(true));
    history.Record(a, b);
    history.Record(b, c);
    history.OnChange({2, 0, 1, false, false, {{0, 0, 3}}}, "");
    CHECK(history.Revisit(true, c, [](MadViewState t) { return t.id == 2 && t.caret.pos == 4; }));
    CHECK(history.CanVisit(false));
    history.Record(b, d);
    CHECK(!history.CanVisit(false));
    history.OnChange({2, 1, 1, false, true, {}}, "");
    CHECK(history.Revisit(true, d, [](MadViewState t) { return t.id == 1; }));
    CHECK(!history.CanVisit(true));
}

static void testNavigation()
{
    auto *frame = g_MainFrame;
    CHECK(lookup("menuGoToLine").keys[0] == "Ctrl-G");
    CHECK(lookup("menuGoToPosition").keys[0] == "Ctrl-Shift-G");
    for (bool record : {true, false})
    {
        std::vector<MadEdit *> editors;
        for (int i = 0; i < 4; ++i)
        {
            frame->OpenFile("", false);
            auto *editor = g_ActiveMadEdit;
            editor->SetRecordCaretMovements(record);
            editor->SetText("a\nb\nc");
            editors.push_back(editor);
        }
        auto go = [&](int index, int line, MadVisit visit = MadVisit::Confirm) {
            MadViewState state;
            state.id = editors[index]->Document().Id();
            state.line = line;
            CHECK(frame->Navigate(state, visit));
            CHECK(g_ActiveMadEdit == editors[index]);
        };
        go(0, 2, MadVisit::Preview);
        const auto original = g_ActiveMadEdit->CaptureView();
        go(1, 3, MadVisit::Preview);
        CHECK(frame->Navigate(original, MadVisit::Preview));
        CHECK(g_ActiveMadEdit->GetCaretPosition() == 2);
        CHECK(!lookup("menuNavigateBack").enabled);
        go(1, 999);
        CHECK(g_ActiveMadEdit->GetCaretPosition() == 4);
        go(2, 1);
        CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editors[1]);
        CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editors[0]);
        CHECK(g_ActiveMadEdit->GetCaretPosition() == 2 && !lookup("menuNavigateBack").enabled);
        CHECK(frame->ExecuteCommand("menuNavigateForward") && g_ActiveMadEdit == editors[1]);
        CHECK(frame->ExecuteCommand("menuNavigateForward") && g_ActiveMadEdit == editors[2]);
        CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editors[1]);
        go(3, 1);
        CHECK(!lookup("menuNavigateForward").enabled);
        CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editors[1]);
        CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editors[0]);
        for (auto *editor : editors)
        {
            CHECK(editor->GetRecordCaretMovements() == record && editor->GetFileSize() == 5);
            editor->Undo();
            CHECK(editor->GetFileSize() == 0 && !editor->IsModified());
        }
        CHECK(frame->ExecuteCommand("menuCloseAll"));
    }
}

static void testGoto()
{
    auto drive = MadGotoQuery::Parse(L" C:\\專案 檔\\B.txt:42 ");
    CHECK(drive.valid && drive.file == L"C:\\專案 檔\\B.txt" && drive.line == 42);
    CHECK(MadGotoQuery::Parse("D:\\path").file == "D:\\path");
    CHECK(MadGotoQuery::Parse("B:42").line == 42);
    CHECK(MadGotoQuery::Parse(":0x2A").line == 42);
    for (auto input : {"name:bad", "name:", ":0", ":-1", ":9999999999999999999"})
        CHECK(!MadGotoQuery::Parse(input).valid);

    auto *frame = g_MainFrame;
    const auto dir = wxGetCwd() + "/";
    const auto path = dir + "target.txt";
    const auto recent = dir + "recent-only.txt";
    for (auto name : {path, recent})
    {
        wxFile file(name, wxFile::write);
        CHECK(file.Write("first\nsecond\nthird") && file.Close());
        frame->OpenFile(name, true);
    }
    frame->CloseFile(1);
    auto *target = g_ActiveMadEdit;
    target->SetRecordCaretMovements(true);
    target->SetText("unsaved\n2\n3");
    const auto version = target->Document().Version();
    frame->OpenFile("", false);
    auto *original = g_ActiveMadEdit;
    original->SetRecordCaretMovements(false);
    original->SetText(wxString('a', 300) + "\n" + wxString('\n', 100));
    original->SetCaretPosition(299, 299, 260);
    original->SetRecordCaretMovements(true);
    const auto view = original->CaptureView();
    CHECK(view.selection && view.selection->reversed);
    const auto mru = frame->m_RecentFiles->GetHistoryFile(0);
    CHECK(mru == recent);
    auto checkOriginal = [&] {
        CHECK(g_ActiveMadEdit == original && frame->OpenedFileCount() == 2);
        auto now = original->CaptureView();
        CHECK(now.caret.pos == view.caret.pos && now.horizontal == view.horizontal && now.top == view.top);
        CHECK(now.selection && now.selection->Start() == 299 && now.selection->Finish() == 260);
        CHECK(frame->m_RecentFiles->GetHistoryFile(0) == mru);
        CHECK(target->IsModified() && target->Document().Version() == version);
    };
    for (bool accept : {false, true})
    {
        MadGotoSource source(*frame);
        MadQuickPanel panel(frame, "Goto Anything", source);
        auto *input = wxDynamicCast(panel.FindWindow("QuickPanelInput"), wxTextCtrl);
        CHECK(input);
        panel.CallAfter([&] {
            input->SetValue(":42");
            CHECK(g_ActiveMadEdit == original && original->GetCaretPosition() == original->LineStart(41));
            input->SetValue("target.txt:2");
            CHECK(g_ActiveMadEdit == target && target->GetCaretPosition() == 8);
            input->SetValue("recent-only.txt:2");
            CHECK(g_ActiveMadEdit->GetFileName() == recent && g_ActiveMadEdit->GetCaretPosition() == 6);
            input->SetValue("NoName");
            checkOriginal();
            input->SetValue("target.txt:3");
            CHECK(g_ActiveMadEdit == target && target->GetCaretPosition() == 10);
            if (accept)
            {
                wxCommandEvent event(wxEVT_TEXT_ENTER, input->GetId());
                input->ProcessWindowEvent(event);
            }
            else panel.EndModal(wxID_CANCEL);
        });
        panel.Run();
        if (accept)
        {
            CHECK(g_ActiveMadEdit == target && target->GetCaretPosition() == 10);
            CHECK(frame->ExecuteCommand("menuNavigateBack"));
        }
        checkOriginal();
        CHECK(!lookup("menuNavigateBack").enabled);
    }
    CHECK(frame->ExecuteCommand("menuNavigateForward") && g_ActiveMadEdit == target);
    target->Undo();
    original->Undo();
    CHECK(!target->IsModified() && !original->IsModified());
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testRecentPreviews()
{
    auto *frame = g_MainFrame;
    const auto first = wxGetCwd() + "/target.txt";
    const auto second = wxGetCwd() + "/other/target.txt";
    wxFile file(second, wxFile::write);
    CHECK(file.Write("other text") && file.Close());
    frame->m_RecentFiles->AddFileToHistory(second);
    {
        MadGotoSource source(*frame);
        auto items = source.Query("target.txt").items;
        auto sameName = std::find_if(items.begin(), items.end(), [&](const auto &item) {
            return item.alias == first;
        });
        CHECK(sameName != items.end() && items[0].title == sameName->title);
        CHECK(items[0].alias == second);
        source.Preview(items[0].id);
        CHECK(frame->OpenedFileCount() == 1 && g_ActiveMadEdit->GetFileName() == second);
        source.Cancel();
        CHECK(frame->OpenedFileCount() == 0 && !g_ActiveMadEdit);
    }
    wxTheApp->ProcessPendingEvents();
    frame->OpenFile(first, true);
    auto *original = g_ActiveMadEdit;
    const auto time = original->GetModificationTime();
    CHECK(time > 0);
    struct RejectReload : wxModalDialogHook
    {
        int prompts = 0;
        int Enter(wxDialog *) override { ++prompts; return wxID_NO; }
    } hook;
    hook.Register();
    {
        MadGotoSource source(*frame);
        const wxDateTime changed(time + 10);
        CHECK(wxFileName(first).SetTimes(nullptr, &changed, nullptr));
        wxActivateEvent activate(wxEVT_ACTIVATE, true);
        frame->ProcessWindowEvent(activate);
        CHECK(original->GetModificationTime() == time);
        source.Query("target");
        source.Preview("file:" + second);
        CHECK(g_ActiveMadEdit->GetFileName() == second);
        source.Cancel();
        CHECK(g_ActiveMadEdit == original && original->GetModificationTime() == time);
    }
    wxTheApp->ProcessPendingEvents();
    wxActivateEvent activate(wxEVT_ACTIVATE, true);
    frame->ProcessWindowEvent(activate);
    CHECK(original->GetModificationTime() == time + 10 && hook.prompts == 1);
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void writeSample(const wxString &path, const wxString &text = "one\ntwo\nthree")
{
    wxFile file(path, wxFile::write);
    CHECK(file.Write(text, wxConvUTF8) && file.Close());
}

static std::string diskBytes(const wxString &path)
{
    wxFile file(path);
    CHECK(file.IsOpened() && file.Length() >= 0);
    std::string bytes(size_t(file.Length()), ' ');
    CHECK(file.Read(bytes.data(), bytes.size()) == wxFileOffset(bytes.size()));
    return bytes;
}

static void testTrimOnSave()
{
    using Mode = MadEdit::TrimMode;
    MadEdit edit(g_MainFrame, wxID_ANY, wxPoint(-1024, -1024));
    edit.SetStorePropertiesToGlobalConfig(false);
    edit.SetRecordCaretMovements(false);
    const auto path = wxGetCwd() + "/trim.txt";
    auto load = [&](const wxString &text) {
        writeSample(path, text);
        CHECK(edit.LoadFromFile(path, "UTF-8"));
    };
    auto save = [&](const std::string &expected) {
        CHECK(edit.SaveToFile(path) && !edit.IsModified());
        CHECK(diskBytes(path) == expected);
        MadDocumentSnapshot snapshot;
        CHECK(edit.ReadSnapshot(1024, snapshot) == MadReadResult::Success);
        CHECK(std::string(snapshot.bytes.begin(), snapshot.bytes.end()) == expected);
    };
    auto change = [&](wxFileOffset start, wxFileOffset end, std::string_view replacement) {
        CHECK(edit.RestoreChange(edit.Document().Version(), {start, end}, replacement));
    };
    load("keep \t\r\nchange  \nlast\t");
    edit.ProcessCommand('x');
    save("xkeep \t\r\nchange  \nlast\t");
    edit.SetTrimOnSave(Mode::ModifiedLines);
    change(edit.LineStart(2), edit.LineStart(2), "more ");
    change(edit.LineStart(1), edit.LineStart(1), "add  \n");
    save("xkeep \t\r\nadd\nchange  \nmore last");
    edit.Undo();
    CHECK(edit.IsModified() && edit.GetFileSize() == wxFileOffset(diskBytes(path).size() + 3));
    edit.Redo();
    CHECK(!edit.IsModified());
    const auto clean = edit.Document().Version();
    save("xkeep \t\r\nadd\nchange  \nmore last");
    CHECK(edit.Document().Version() == clean);

    // Deleting a complete line must not touch its successor. A join does.
    change(edit.LineStart(1), edit.LineStart(2), "");
    save("xkeep \t\r\nchange  \nmore last");
    change(edit.LineStart(1) - 2, edit.LineStart(1), "");
    save("xkeep \tchange\nmore last");
    load("abc \ndef \nghi ");
    CHECK(edit.ReplaceTextAll("a", "xyz", false, true, false) == 1);
    edit.Undo();
    change(edit.LineStart(2), edit.LineStart(2) + 1, "");
    save("abc \ndef \nhi");
    // Failed saves keep the pending edits. A reload and turning the option
    // off both drop them, even if the same byte positions still exist.
    load("first  \nsecond  ");
    change(0, 0, "x");
    {
        wxLogNull quiet;
        CHECK(!edit.SaveToFile(wxGetCwd() + "/no-such-folder/file.txt"));
    }
    CHECK(edit.IsModified());
    save("xfirst\nsecond  ");
    change(0, 0, "y");
    load("first  \nsecond  ");
    change(edit.LineStart(1), edit.LineStart(1), "z");
    edit.SetTrimOnSave(Mode::Off);
    change(0, 0, "x");
    edit.SetTrimOnSave(Mode::ModifiedLines);
    save("xfirst  \nzsecond  ");

    load("a  \nb  \na  ");
    CHECK(edit.ReplaceTextAll("a", "abc", false, true, false) == 2);
    CHECK(edit.SetSelections({{{{0, 3}, true}, {{10, 15}, false}}, 1}));
    save("abc\nb  \nabc");
    CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items[1].Finish() == 11);
    edit.Undo();
    CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items[1].Finish() == 15);
    edit.Redo();
    CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items[0].reversed);

    load(L"\ufeff一  \r\n\t\r二\t \nthree\u00a0 \t");
    edit.SetTrimOnSave(Mode::WholeDocument);
    const auto original = diskBytes(path);
    edit.SetReadOnly(true);
    save(original);
    edit.SetEditMode(emHexMode);
    save(original);
    edit.SetEditMode(emTextMode);
    save(u8"\ufeff一\r\n\r二\nthree\u00a0");
    edit.Undo();
    CHECK(edit.IsModified() && edit.GetFileSize() == wxFileOffset(original.size()));
    edit.SetTrimOnSave(Mode::Off);
    save(original);
    edit.TrimTrailingSpaces();
    save(u8"\ufeff一\r\n\r二\nthree\u00a0");

    for (auto encoding : {"BIG5", "UTF-16LE", "UTF-16BE", "UTF-32LE", "UTF-32BE"})
    {
        edit.SetEncoding(encoding);
        edit.SetText(L"中  \r\n字\t");
        edit.SetTrimOnSave(Mode::WholeDocument);
        CHECK(edit.SaveToFile(path));
        wxString text;
        edit.GetText(text);
        CHECK(text == L"中\r\n字");
        edit.Undo();
        text.clear();
        edit.GetText(text);
        CHECK(text == L"中  \r\n字\t");
    }
}

static void click(wxDialog *dialog, const wxString &label)
{
    auto *button = wxWindow::FindWindowByLabel(label, dialog);
    CHECK(button && button->IsEnabled());
    wxCommandEvent click(wxEVT_BUTTON, button->GetId());
    button->ProcessWindowEvent(click);
}

static wxString comparison(wxDialog *dialog, const wxString &expected)
{
    auto *status = dialog->FindWindow("DiffStatus");
    CHECK(status);
    wxStopWatch timer;
    while (status->GetLabel() == "Comparing..." && timer.Time() < 5000)
    {
        wxTheApp->ProcessPendingEvents();
        wxMilliSleep(1);
    }
    if (!status->GetLabel().Contains(expected))
        throw std::runtime_error("Unexpected comparison status " + status->GetLabel().ToStdString());
    auto *view = dynamic_cast<MadEdit *>(dialog->FindWindow("DiffView"));
    CHECK(view && view->IsReadOnly() && !view->IsModified() && view->GetSyntaxTitle() == "diff/patch");
    wxString text;
    view->GetText(text);
    return text;
}

struct CompareHook : wxModalDialogHook
{
    wxString left, right;
    bool tabs = false;
    std::function<void(wxDialog *)> run;
    int comparisons = 0;
    CompareHook() { Register(); }
    int Enter(wxDialog *dialog) override
    {
        auto title = dialog->GetTitle();
        if (auto *file = dynamic_cast<wxFileDialog *>(dialog)) title = file->GetMessage();
        if (title == "Diff Files")
        {
            ++comparisons;
            dialog->CallAfter([this, dialog] { run(dialog); });
            return wxID_NONE;
        }
        if (title == "Command Palette" || title.StartsWith("Diff Files - "))
        {
            const auto name = title.EndsWith("Left") ? left : right;
            if (auto *file = dynamic_cast<wxFileDialog *>(dialog))
            {
                if (name.empty()) return wxID_CANCEL;
                file->SetPath(name);
                wxStopWatch timer;
                while (file->GetPath() != name && timer.Time() < 2000)
                {
                    wxTheApp->Yield();
                    wxMilliSleep(1);
                }
                CHECK(file->GetPath() == name);
                return wxID_OK;
            }
            auto *input = wxDynamicCast(dialog->FindWindow("QuickPanelInput"), wxTextCtrl);
            CHECK(input);
            dialog->CallAfter([=] {
                input->SetValue(title == "Command Palette" ? "Diff Files" :
                                tabs ? wxFileName(name).GetFullName() : wxString("Choose File"));
                wxCommandEvent enter(wxEVT_TEXT_ENTER, input->GetId());
                input->ProcessWindowEvent(enter);
            });
            return wxID_NONE;
        }
        throw std::runtime_error("Unexpected dialog " + title.ToStdString() + " " + typeid(*dialog).name());
    }
};

static void testSymbols()
{
    auto *frame = g_MainFrame;
    const auto path = wxGetCwd() + "/local.cpp";
    writeSample(path, L"\ufeff//中文\r\nvoid stored() {}");
    frame->OpenFile(path, true);
    auto *editor = g_ActiveMadEdit;
    {
        MadGotoSource source(*frame);
        auto list = source.Query("@");
        CHECK(list.items.size() == 1 && list.items.front().title == "stored");
        source.Preview(list.items.front().id);
        CHECK(editor->GetCaretPosition() == wxFileOffset(diskBytes(path).find("stored")));
        source.Cancel();
        editor->SetText("void unsaved() {}\n// stored()");
        editor->SetCaretPosition(1);
        source.Preview(list.items.front().id);
        CHECK(editor->GetCaretPosition() != 5);
    }
    editor->SetCaretPosition(1, 1, 0);
    {
        MadGotoSource source(*frame);
        MadQuickPanel panel(frame, "Goto Anything", source);
        auto *input = wxDynamicCast(panel.FindWindow("QuickPanelInput"), wxTextCtrl);
        panel.CallAfter([&] {
            input->SetValue("@unsaved");
            CHECK(editor->GetCaretPosition() == 5);
            wxKeyEvent escape(wxEVT_CHAR_HOOK);
            escape.m_keyCode = WXK_ESCAPE;
            panel.ProcessWindowEvent(escape);
        });
        panel.Run();
        CHECK(editor->GetCaretPosition() == 1 && editor->IsSelected() && editor->IsModified());
    }
    editor->Undo();
    CHECK(!editor->IsModified());
    editor->SetSyntax("Plain Text");
    {
        MadGotoSource source(*frame);
        CHECK(source.Query("@").items.empty() && source.Status().Contains("C/C++"));
    }
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testDiff()
{
    auto *frame = g_MainFrame;
    CHECK(frame->OpenedFileCount() == 0 && frame->Workspace().Root().empty());
    CompareHook hook;
    const auto root = wxGetCwd() + "/compare";
    CHECK(wxMkdir(root));
    hook.left = root + "/first.txt";
    hook.right = root + "/second.txt";
    const wxString sample = L"繁體中文測試，台灣文字。這是一份中文檔案。\n";
    writeSample(hook.left, sample + "before\nsame\nlast\n");
    auto big5 = [&](const wxString &text) {
        wxFile file(hook.right, wxFile::write);
        CHECK(file.Write(text, wxCSConv("BIG5")) && file.Close());
    };
    big5(sample + "before\nsame\nlast\n");
    const auto original = diskBytes(hook.left);
    const auto encoded = diskBytes(hook.right);
    CHECK(original != encoded);
    hook.run = [&](wxDialog *dialog) {
        CHECK(comparison(dialog, "identical").empty());
        CHECK(frame->OpenedFileCount() == 0);
        dialog->EndModal(wxID_CANCEL);
    };
    CHECK(frame->ExecuteCommand("menuCommandPalette"));
    CHECK(hook.comparisons == 1 && diskBytes(hook.left) == original && diskBytes(hook.right) == encoded);
    big5(sample + "after\nsame\nlast\r\n");
    const auto changed = diskBytes(hook.right);
    wxString expected;
    hook.run = [&](wxDialog *dialog) {
        expected = comparison(dialog, "1 of 2");
        CHECK(expected.Contains("before") && expected.Contains("after") && expected.Contains("[CRLF]"));
        click(dialog, "Next");
        CHECK(comparison(dialog, "2 of 2") == expected);
        click(dialog, "Previous");
        CHECK(comparison(dialog, "1 of 2") == expected);
        dialog->EndModal(wxID_CANCEL);
    };
    CHECK(frame->ExecuteCommand("menuDiffFiles"));
    CHECK(frame->OpenedFileCount() == 0 && !expected.empty());
    frame->OpenFile(hook.left, true);
    auto *left = g_ActiveMadEdit;
    frame->OpenFile(hook.right, true);
    auto *right = g_ActiveMadEdit;
    CHECK(right->GetEncodingName() == "BIG5");
    hook.tabs = true;
    hook.run = [&](wxDialog *dialog) {
        CHECK(comparison(dialog, "1 of 2") == expected);
        click(dialog, "Go to Left");
    };
    CHECK(frame->ExecuteCommand("menuDiffFiles"));
    CHECK(g_ActiveMadEdit == left && left->GetCaretPosition() == left->LineStart(1));
    CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == right);
    CHECK(frame->OpenedFileCount() == 2);
    left->SetText(sample + "unsaved\nsame\nlast\n");
    const auto version = left->Document().Version();
    hook.run = [&](wxDialog *dialog) {
        CHECK(comparison(dialog, "1 of 2").Contains("unsaved"));
        CHECK(left->Document().Version() == version);
        left->SetText(sample + "newer\nsame\nlast\n");
        click(dialog, "Go to Right");
        CHECK(comparison(dialog, "Source changed").empty());
        click(dialog, "Recompare");
        CHECK(comparison(dialog, "1 of 2").Contains("newer"));
        dialog->EndModal(wxID_CANCEL);
    };
    CHECK(frame->ExecuteCommand("menuDiffFiles"));
    CHECK(left->IsModified() && !right->IsModified());
    left->Undo();
    left->Undo();
    CHECK(!left->IsModified() && frame->ExecuteCommand("menuCloseAll"));
    CHECK(diskBytes(hook.left) == original && diskBytes(hook.right) == changed);

    hook.tabs = false;
    const auto second = hook.right;
    hook.right.clear();
    const int count = hook.comparisons;
    CHECK(frame->ExecuteCommand("menuDiffFiles") && hook.comparisons == count);
    hook.right = second;
    hook.run = [&](wxDialog *dialog) {
        CHECK(!comparison(dialog, "1 of 2").empty());
        CHECK(wxRemoveFile(second));
        click(dialog, "Go to Right");
        CHECK(comparison(dialog, "Source changed").empty());
        click(dialog, "Recompare");
        CHECK(comparison(dialog, "Cannot read").empty());
        dialog->EndModal(wxID_CANCEL);
    };
    CHECK(frame->ExecuteCommand("menuDiffFiles"));
    CHECK(!wxFileExists(second) && diskBytes(hook.left) == original);
    wxFile binary(second, wxFile::write);
    CHECK(binary.Write("\0\1\0\2\0\3", 6) == 6 && binary.Close());
    const auto bytes = diskBytes(second);
    hook.run = [&](wxDialog *dialog) {
        CHECK(comparison(dialog, "binary").empty());
        dialog->EndModal(wxID_CANCEL);
    };
    CHECK(frame->ExecuteCommand("menuDiffFiles"));
    const auto limit = frame->m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000);
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", 2L);
    hook.run = [&](wxDialog *dialog) {
        CHECK(comparison(dialog, "too large").empty());
        dialog->EndModal(wxID_CANCEL);
    };
    CHECK(frame->ExecuteCommand("menuDiffFiles"));
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", limit);
    CHECK(diskBytes(hook.left) == original && diskBytes(second) == bytes);
    hook.Unregister();
}

static void waitFolder()
{
    auto &folder = g_MainFrame->Workspace();
    wxStopWatch timer;
    while (folder.Scanning() && timer.Time() < 5000)
    {
        wxTheApp->ProcessPendingEvents();
        wxMilliSleep(1);
    }
    CHECK(!folder.Scanning() && folder.Status() == MadTaskStatus::Ok);
}

static void testWorkspace()
{
    auto *frame = g_MainFrame;
    auto &folder = frame->Workspace();
    const auto first = wxGetCwd() + "/old";
    const auto root = wxGetCwd() + L"/專案";
    CHECK(!lookup("menuRefreshFolder").enabled && lookup("menuOpenFolder").enabled);
    CHECK(wxMkdir(first) && wxMkdir(root));
    for (int i = 0; i < 600; ++i)
        writeSample(first + wxString::Format("/stale%d", i));
    CHECK(wxMkdir(root + "/.git") && wxMkdir(root + "/src"));
    for (auto rel : {L"/.git/hidden", L"/src/同名.txt", L"/同名.txt", L"/remove", L"/skip.tmp"})
        writeSample(root + rel);
    CHECK(symlink(root.utf8_str(), (root + "/src/loop").utf8_str()) == 0);
    frame->m_Config->Write("/MadEdit/WorkspaceExclude", ".git;*.tmp");
    frame->OpenFolder(first);
    CHECK(folder.Scanning());
    frame->OpenFile(wxGetCwd() + "/target.txt", true);
    auto *original = g_ActiveMadEdit;
    const auto recent = frame->m_RecentFiles->GetHistoryFile(0);
    frame->OpenFolder(root);
    CHECK(folder.Scanning() && folder.Paths().empty());
    {
        MadGotoSource source(*frame);
        source.Query("src");
        CHECK(source.Pending());
        waitFolder();
        CHECK(source.Changed());
        const auto result = source.Query("src");
        CHECK(!source.Pending());
        for (const auto &item : result.items)
            CHECK(!item.title.Contains("stale"));
        source.Cancel();
    }
    CHECK(folder.Paths() == std::vector<wxString>({"remove", L"src/同名.txt", L"同名.txt"}));
    CHECK(wxRemoveFile(root + "/remove"));
    CHECK(wxRenameFile(root + L"/同名.txt", root + "/renamed"));
    writeSample(root + "/added");
    CHECK(frame->ExecuteCommand("menuRefreshFolder"));
    waitFolder();
    CHECK(folder.Paths() == std::vector<wxString>({"added", "renamed", L"src/同名.txt"}));
    {
        CHECK(frame->ExecuteCommand("menuRefreshFolder"));
        MadGotoSource source(*frame);
        MadQuickPanel panel(frame, "Goto Anything", source);
        auto *input = wxDynamicCast(panel.FindWindow("QuickPanelInput"), wxTextCtrl);
        CHECK(input);
        panel.CallAfter([&] {
            CHECK(panel.FindWindowByLabel("Scanning folder...", &panel));
            waitFolder();
            panel.RefreshItems();
            CHECK(!panel.FindWindowByLabel("Scanning folder...", &panel));

            // Simulate moving down the previous batch before the poll timer.
            input->SetValue("added");
            CHECK(g_ActiveMadEdit->IsReadOnly());
            auto preview = g_ActiveMadEdit->Document().Id();
            panel.RefreshItems();
            CHECK(g_ActiveMadEdit->Document().Id() == preview);
            CHECK(frame->ExecuteCommand("menuRefreshFolder"));
            source.Preview("file:" + root + "/added");
            CHECK(source.RetryPreview() && g_ActiveMadEdit == original);
            waitFolder();
            panel.RefreshItems();
            CHECK(!source.RetryPreview() && g_ActiveMadEdit->GetFileName() == root + "/added");
            panel.EndModal(wxID_CANCEL);
        });
        panel.Run();
    }
    for (bool accept : {false, true})
    {
        MadGotoSource source(*frame);
        MadQuickPanel panel(frame, "Goto Anything", source);
        auto *input = wxDynamicCast(panel.FindWindow("QuickPanelInput"), wxTextCtrl);
        CHECK(input);
        panel.CallAfter([&] {
            input->SetValue(L"同名.txt:2");
            CHECK(g_ActiveMadEdit->IsReadOnly() && g_ActiveMadEdit->GetCaretPosition() == 4);
            CHECK(g_ActiveMadEdit->GetFileName() == root + L"/src/同名.txt");
            if (accept)
            {
                wxCommandEvent enter(wxEVT_TEXT_ENTER, input->GetId());
                input->ProcessWindowEvent(enter);
            }
            else
            {
                wxKeyEvent esc(wxEVT_CHAR_HOOK);
                esc.m_keyCode = WXK_ESCAPE;
                panel.ProcessWindowEvent(esc);
            }
        });
        panel.Run();
        if (!accept)
        {
            CHECK(g_ActiveMadEdit == original && frame->OpenedFileCount() == 1);
            CHECK(frame->m_RecentFiles->GetHistoryFile(0) == recent);
        }
        else
        {
            CHECK(!g_ActiveMadEdit->IsReadOnly() && g_ActiveMadEdit->GetCaretPosition() == 4);
            CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == original);
        }
    }
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static wxTreeItemId child(wxTreeCtrl *tree, wxTreeItemId parent, const wxString &name)
{
    wxTreeItemIdValue cookie;
    auto item = tree->GetFirstChild(parent, cookie);
    while (item.IsOk() && tree->GetItemText(item) != name)
        item = tree->GetNextChild(parent, cookie);
    CHECK(item.IsOk());
    return item;
}

static void sendKey(wxWindow *window, int code)
{
    wxKeyEvent key(wxEVT_KEY_DOWN);
    key.m_keyCode = code;
    window->ProcessWindowEvent(key);
}

static void testSideBar()
{
    auto *frame = g_MainFrame;
    auto *bar = frame->SideBar();
    const auto root = wxGetCwd() + "/tree";
    CHECK(wxMkdir(root) && wxMkdir(root + "/src"));
    for (auto name : {L"/同名.txt", L"/src/同名.txt", L"/added", L"/renamed", L"/skip.tmp"})
        writeSample(root + name);
    frame->OpenFolder(root);
    waitFolder();
    CHECK(frame->m_AuiManager.GetPane(bar).IsShown());
    CHECK(frame->ExecuteCommand("menuFocusSideBar"));
    auto *tree = wxDynamicCast(bar->FindWindow("WorkspaceTree"), wxTreeCtrl);
    auto *preview = wxDynamicCast(bar->FindWindow("WorkspacePreview"), wxTextCtrl);
    CHECK(tree && preview && !preview->IsEditable());
    auto top = tree->GetRootItem();
    CHECK(tree->GetChildrenCount(top, false) == 4);
    auto dir = child(tree, top, "src");
    CHECK(tree->ItemHasChildren(dir) && !tree->GetChildrenCount(dir, false));
    tree->SetFocusedItem(dir);
    sendKey(tree, WXK_RIGHT);
    CHECK(tree->IsExpanded(dir));
    sendKey(tree, WXK_LEFT);
    CHECK(!tree->IsExpanded(dir));
    sendKey(tree, WXK_RIGHT);
    auto file = child(tree, dir, L"同名.txt");
    tree->UnselectAll();
    tree->SelectItem(file);
    tree->SetFocusedItem(file);
    sendKey(tree, WXK_SPACE);
    CHECK(preview->IsShown() && preview->GetValue() == "one\ntwo\nthree");
    CHECK(frame->OpenedFileCount() == 0);
    sendKey(tree, WXK_RETURN);
    CHECK(frame->OpenedFileCount() == 1);
    auto *editor = g_ActiveMadEdit;
    CHECK(editor->GetFileName() == root + L"/src/同名.txt");
    editor->SetText(L"未儲存");
    const auto version = editor->Document().Version();
    CHECK(frame->ExecuteCommand("menuFocusSideBar"));
    sendKey(tree, WXK_SPACE);
    CHECK(preview->GetValue() == L"未儲存");
    sendKey(tree, WXK_RETURN);
    CHECK(g_ActiveMadEdit == editor && frame->OpenedFileCount() == 1);

    wxMenu single;
    bar->FileMenu(single);
    CHECK(!single.IsEnabled(menuDiffFiles));
    tree->SelectItem(child(tree, top, L"同名.txt"));
    CHECK(bar->SelectedFiles().size() == 2);
    const auto first = diskBytes(root + L"/同名.txt");
    const auto second = diskBytes(root + L"/src/同名.txt");
    {
        wxMenu menu;
        bar->FileMenu(menu);
        CHECK(menu.IsEnabled(menuDiffFiles));
        CompareHook hook;
        hook.run = [&](wxDialog *dialog) {
            CHECK(comparison(dialog, "1 of 1").Contains(L"未儲存"));
            dialog->EndModal(wxID_CANCEL);
        };
        wxCommandEvent command(wxEVT_MENU, menuDiffFiles);
        CHECK(menu.ProcessEvent(command) && hook.comparisons == 1);
        hook.run = [&](wxDialog *dialog) { dialog->EndModal(wxID_CANCEL); };
        CHECK(menu.ProcessEvent(command) && hook.comparisons == 2);
        hook.Unregister();
        wxTheApp->ProcessPendingEvents();
        CHECK(g_ActiveMadEdit == editor && editor->Document().Version() == version);
        CHECK(frame->OpenedFileCount() == 1 && editor->IsModified());
        CHECK(diskBytes(root + L"/同名.txt") == first && diskBytes(root + L"/src/同名.txt") == second);
    }
    auto extra = child(tree, top, "added");
    tree->SelectItem(extra);
    wxMenu three;
    bar->FileMenu(three);
    CHECK(!three.IsEnabled(menuDiffFiles));
    tree->SelectItem(extra, false);
    CHECK(frame->ExecuteCommand("menuRefreshFolder"));
    waitFolder();
    CHECK(tree->IsExpanded(child(tree, tree->GetRootItem(), "src")));
    auto files = bar->SelectedFiles();
    CHECK(files.size() == 2 && files[0] != files[1]);
    frame->OpenFile(root + "/renamed", true);
    auto *book = wxDynamicCast(frame->FindWindow(MadEditFrame::ID_NOTEBOOK), wxAuiNotebook);
    CHECK(book && book->GetPageCount() == 2);
    book->Split(1, wxRIGHT);
    auto *active = g_ActiveMadEdit;
    auto groups = book->GetAllTabCtrls();
    CHECK(groups.size() == 2 && groups[0]->GetPageCount() == 1 && groups[1]->GetPageCount() == 1);
    CHECK(frame->ExecuteCommand("menuShowFindInFilesResults"));
    const bool results = frame->m_AuiManager.GetPane(frame->m_InfoNotebook).IsShown();
    CHECK(frame->ExecuteCommand("menuSideBar") && !frame->m_AuiManager.GetPane(bar).IsShown());
    CHECK(frame->ExecuteCommand("menuSideBar") && frame->m_AuiManager.GetPane(bar).IsShown());
    CHECK(results == frame->m_AuiManager.GetPane(frame->m_InfoNotebook).IsShown());
    CHECK(frame->ExecuteCommand("menuShowFindInFilesResults"));
    sendKey(tree, WXK_ESCAPE);
    CHECK(groups == book->GetAllTabCtrls() && groups[0]->GetPageCount() == 1 && groups[1]->GetPageCount() == 1);
    CHECK(active == g_ActiveMadEdit && book->GetCurrentPage() == active->GetParent() &&
          frame->EditorAt(book->GetSelection()) == active);
    frame->OpenFile(root + "/added", true);
    CHECK(bar->SelectedFiles() == std::vector<wxString>{root + "/added"});
    CHECK(editor->IsModified() && editor->Document().Version() == version);
    editor->Undo();
    CHECK(!editor->IsModified() && frame->ExecuteCommand("menuCloseAll"));
}

static void testTreeDiff()
{
    auto *frame = g_MainFrame;
    CompareHook hook;
    const auto root = wxGetCwd() + "/pair";
    CHECK(wxMkdir(root));
    hook.left = root + "/left.txt";
    hook.right = root + "/right.txt";
    const wxString shared = L"繁體中文測試，台灣文字。這是一份中文檔案。\n";
    writeSample(hook.left, shared + "before\n");
    wxFile file(hook.right, wxFile::write);
    CHECK(file.Write(shared + "after\n", wxCSConv("BIG5")) && file.Close());
    const auto a = diskBytes(hook.left), b = diskBytes(hook.right);
    frame->OpenFolder(root);
    waitFolder();
    frame->OpenFile("", false);
    auto *draft = g_ActiveMadEdit;
    auto *bar = frame->SideBar();
    auto *tree = wxDynamicCast(bar->FindWindow("WorkspaceTree"), wxTreeCtrl);
    CHECK(tree);
    tree->UnselectAll();
    tree->SelectItem(child(tree, tree->GetRootItem(), "left.txt"));
    tree->SelectItem(child(tree, tree->GetRootItem(), "right.txt"));
    wxString diskDiff;
    hook.run = [&](wxDialog *dialog) {
        diskDiff = comparison(dialog, "1 of 1");
        CHECK(diskDiff.Contains("@@ -2,1 +2,1 @@"));
        click(dialog, "Go to Right");
    };
    wxMenu menu;
    bar->FileMenu(menu);
    wxCommandEvent command(wxEVT_MENU, menuDiffFiles);
    CHECK(menu.ProcessEvent(command) && !diskDiff.empty());
    CHECK(g_ActiveMadEdit->GetFileName() == hook.right && g_ActiveMadEdit->GetCaretPosition() == g_ActiveMadEdit->LineStart(1));
    CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == draft);
    frame->OpenFile(hook.left, true, true);
    hook.tabs = true;
    hook.run = [&](wxDialog *dialog) {
        CHECK(comparison(dialog, "1 of 1") == diskDiff);
        dialog->EndModal(wxID_CANCEL);
    };
    CHECK(frame->ExecuteCommand("menuDiffFiles") && hook.comparisons == 2);
    CHECK(frame->OpenedFileCount() == 3 && diskBytes(hook.left) == a && diskBytes(hook.right) == b);
    CHECK(frame->ExecuteCommand("menuCloseAll"));
    hook.Unregister();
}

static void waitIndex()
{
    waitFolder();
    wxStopWatch timer;
    while (g_MainFrame->SymbolIndex().Pending() && timer.Time() < 5000)
    {
        wxTheApp->ProcessPendingEvents();
        wxMilliSleep(1);
    }
    CHECK(!g_MainFrame->SymbolIndex().Pending());
}

static void testSymbolIndex()
{
    auto *frame = g_MainFrame;
    auto &index = frame->SymbolIndex();
    const auto root = wxGetCwd() + "/symbols";
    const auto a = root + "/same.cpp", b = root + "/sub/same.cpp";
    CHECK(wxMkdir(root) && wxMkdir(root + "/sub") && wxMkdir(root + "/.git"));
    writeSample(a, L"\ufeff//前綴\nvoid run() { run(); }");
    wxFile legacy(b, wxFile::write);
    CHECK(legacy.Write(L"/*繁體中文測試，台灣文字。*/ void run() {}", wxCSConv("BIG5")) && legacy.Close());
    writeSample(root + "/.git/omit.cpp", "void ignored(){}");
    writeSample(root + "/oversize.cpp", "void ignored(){}" + wxString(' ', 300));
    wxFile binary(root + "/binary.h", wxFile::write);
    CHECK(binary.Write("void ignored(){}\0", 17) == 17 && binary.Close());
    const auto limit = frame->m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000);
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", 256L);
    frame->ApplyPerformance(frame->Performance());
    auto lookupName = [&](const std::string &name) { return index.Lookup(*frame, nullptr, name); };
    frame->OpenFolder(root);
    CHECK(index.Pending() && index.Status().Contains("incomplete"));
    waitIndex();
    auto both = lookupName("run");
    CHECK(both.size() == 2 && both[0].file->path == a && both[1].file->path == b);
    CHECK(both[0].symbol->begin == diskBytes(a).find("run"));
    CHECK(both[1].symbol->begin == diskBytes(b).find("run"));
    CHECK(index.Lookup(*frame, nullptr, "run", true).size() == 1);
    CHECK(lookupName("ignored").empty() && index.Status().Contains("Skipped 2"));
    frame->RefreshSymbols();
    CHECK(frame->ExecuteCommand("menuCancelIndex") && index.Status().Contains("cancelled"));
    CHECK(lookupName("run").empty());
    frame->RefreshSymbols();
    waitIndex();
    CHECK(lookupName("run").size() == 2);
    frame->OpenFile("", false);
    auto *draft = g_ActiveMadEdit;
    {
        MadGotoSource source(*frame);
        auto result = source.Query("sub/same@run");
        CHECK(result.items.size() == 1 && result.items[0].subtitle.Contains("sub/same.cpp"));
        source.Preview(result.items[0].id);
        CHECK(g_ActiveMadEdit->GetFileName() == b &&
              g_ActiveMadEdit->GetCaretPosition() == wxFileOffset(diskBytes(b).find("run")));
        source.Cancel();
        CHECK(g_ActiveMadEdit == draft && frame->OpenedFileCount() == 1);
    }
    struct Hook : wxModalDialogHook
    {
        int Enter(wxDialog *dialog) override
        {
            if (dialog->GetTitle() != "Goto Symbol in Project") return wxID_NO;
            dialog->CallAfter([dialog] {
                auto *input = wxDynamicCast(dialog->FindWindow("QuickPanelInput"), wxTextCtrl);
                input->SetValue("run");
                wxCommandEvent event(wxEVT_TEXT_ENTER, input->GetId());
                input->ProcessWindowEvent(event);
            });
            return wxID_NONE;
        }
    } hook;
    hook.Register();
    CHECK(frame->ExecuteCommand("menuProjectSymbols") && g_ActiveMadEdit->GetFileName() == a);
    auto *editor = g_ActiveMadEdit;
    editor->SetText("void edited() {}");
    CHECK(lookupName("run").size() == 1 && lookupName("edited").size() == 1);
    frame->CloseFile(1);
    CHECK(lookupName("run").size() == 2 && lookupName("edited").empty());
    hook.Unregister();
    auto stable = lookupName("run")[1].file;
    frame->OpenFile(a, true, true);
    editor = g_ActiveMadEdit;
    editor->SetText("void saved() {}");
    CHECK(editor->SaveToFile(a));
    frame->CloseFile(1);
    waitIndex();
    CHECK(lookupName("saved").size() == 1 && lookupName("run")[0].file == stable);
    const auto renamed = root + "/renamed.cpp";
    CHECK(wxRenameFile(a, renamed) && wxRemoveFile(b));
    CHECK(frame->ExecuteCommand("menuRefreshFolder"));
    waitIndex();
    auto incremental = lookupName("saved");
    CHECK(incremental.size() == 1 && incremental[0].file->path == renamed && lookupName("run").empty());
    frame->RefreshSymbols();
    frame->OpenFolder(wxGetCwd() + "/pair");
    waitIndex();
    CHECK(lookupName("saved").empty());
    frame->OpenFolder(root);
    waitIndex();
    auto rebuilt = lookupName("saved");
    CHECK(rebuilt.size() == 1 && rebuilt[0].file->path == incremental[0].file->path &&
          rebuilt[0].symbol->begin == incremental[0].symbol->begin);
    CHECK(frame->ExecuteCommand("menuCloseAll"));
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", limit);
    frame->ApplyPerformance(frame->Performance());
}

static void testDefinition()
{
    auto *frame = g_MainFrame;
    const auto root = wxGetCwd() + "/definitions";
    CHECK(wxMkdir(root));
    const auto path = root + "/calls.cpp";
    const auto impl = root + "/A.cpp";
    const auto other = root + "/B.cpp";
    const std::string calls = "void missing();\nvoid test(){ A::run(); B::run(); run(); }";
    writeSample(path, wxString::FromUTF8(calls));
    writeSample(root + "/types.h", "struct A { static void run(); }; struct B { static void run(); };");
    writeSample(impl, L"\ufeff//中文\nvoid A::run() {}");
    writeSample(other, "void B::run() {}");
    frame->OpenFolder(root);
    frame->OpenFile(path, true);
    auto *editor = g_ActiveMadEdit;
    CHECK(lookup("menuGotoDefinition").keys[0] == "F12");
    const wxFileOffset pos = calls.find("run") + 1;
    editor->SetCaretPosition(pos);
    {
        MadGotoSource source(*frame, MadGotoSource::Mode::Definition);
        source.Query({});
        CHECK(source.Status().Contains("incomplete"));
    }
    waitIndex();
    CHECK(frame->ExecuteCommand("menuGotoDefinition"));
    auto *target = g_ActiveMadEdit;
    CHECK(target->GetFileName() == impl && target->GetCaretPosition() == wxFileOffset(diskBytes(impl).find("run")));
    CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editor && editor->GetCaretPosition() == pos);
    CHECK(frame->ExecuteCommand("menuNavigateForward") && g_ActiveMadEdit == target);
    target->SetText("void A::renamed() {}");
    CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editor);
    {
        MadGotoSource source(*frame, MadGotoSource::Mode::Definition);
        CHECK(source.Query({}).items.empty() && source.Status().Contains("declarations"));
    }
    target->SetText("\n\nvoid A::run() {}");
    CHECK(frame->ExecuteCommand("menuGotoDefinition") && g_ActiveMadEdit == target && target->GetCaretPosition() == 10);
    CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editor);
    editor->SetCaretPosition(calls.rfind("run"));
    {
        MadGotoSource source(*frame, MadGotoSource::Mode::Definition);
        auto list = source.Query({});
        CHECK(list.items.size() == 2 && list.items[0].title == "A::run" && list.items[1].title == "B::run");
        CHECK(list.items[0].subtitle == "3  A.cpp");
        MadQuickPanel panel(frame, "Goto Definition", source);
        panel.CallAfter([&] {
            CHECK(g_ActiveMadEdit == target);
            auto *input = wxDynamicCast(panel.FindWindow("QuickPanelInput"), wxTextCtrl);
            input->SetValue("B::run");
            CHECK(g_ActiveMadEdit->GetFileName() == other);
            writeSample(other, "void B::alt() {}");
            wxCommandEvent enter(wxEVT_TEXT_ENTER, input->GetId());
            input->ProcessWindowEvent(enter);
            CHECK(panel.IsModal());
            waitIndex();
            panel.RefreshItems();
            CHECK(g_ActiveMadEdit == editor && source.Query({}).items.size() == 1);
            panel.EndModal(wxID_CANCEL);
        });
        panel.Run();
        CHECK(g_ActiveMadEdit == editor && editor->GetCaretPosition() == wxFileOffset(calls.rfind("run")));
    }
    CHECK(frame->ExecuteCommand("menuNavigateForward") && g_ActiveMadEdit == target);
    target->Undo();
    target->Undo();
    CHECK(!target->IsModified());
    frame->SetPageFocus(0);
    editor->SetText("void test(){ unknown(); }");
    editor->SetCaretPosition(15);
    {
        MadGotoSource missing(*frame, MadGotoSource::Mode::Definition);
        CHECK(missing.Query({}).items.empty() && missing.Status().Contains("No definition"));
    }
    editor->Undo();
    editor->SetSyntax("Plain Text");
    MadGotoSource unsupported(*frame, MadGotoSource::Mode::Definition);
    CHECK(unsupported.Query({}).items.empty() && unsupported.Status().Contains("C/C++"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testQualifiedMethods()
{
    auto *frame = g_MainFrame;
    const auto root = wxGetCwd() + "/scope";
    CHECK(wxMkdir(root));
    const auto globals = root + "/globals.hh";
    const auto local = root + "/local.hxx";
    const auto calls = root + "/calls.cpp";
    writeSample(globals, "struct A { static int run() { return 1; } };");
    writeSample(local, "namespace n { struct A { static int run() { return 2; } }; }");
    const std::string code = "namespace n { void go(){ A::run(); ::A::run(); } }";
    writeSample(calls, wxString::FromUTF8(code));
    frame->OpenFolder(root);
    frame->OpenFile(calls, true);
    waitIndex();
    auto *caller = g_ActiveMadEdit;
    for (bool global : {false, true})
    {
        caller->SetCaretPosition(global ? code.rfind("run") : code.find("run"));
        CHECK(frame->ExecuteCommand("menuGotoDefinition"));
        CHECK(g_ActiveMadEdit->GetFileName() == (global ? globals : local));
        CHECK(g_ActiveMadEdit->GetSyntaxTitle() == "C/C++");
        {
            MadGotoSource source(*frame, MadGotoSource::Mode::References);
            auto items = source.Query({}).items;
            CHECK(items.size() == 1);
            source.Preview(items[0].id);
            CHECK(g_ActiveMadEdit == caller &&
                  caller->GetCaretPosition() == wxFileOffset(global ? code.rfind("run") : code.find("run")));
            source.Cancel();
        }
        CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == caller);
    }
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testReferences()
{
    auto *frame = g_MainFrame;
    const auto root = wxGetCwd() + "/references";
    CHECK(wxMkdir(root));
    const auto caller = root + "/calls.cpp", methods = root + "/methods.cpp";
    const auto other = root + "/other.cpp";
    writeSample(methods, "void A::run() {}\nvoid B::run() {}\nvoid alone() {}");
    writeSample(caller, "void test(){ A a; B b; a.run(); b.run(); b.runner();\n"
                        "  // A::run()\n  const char *s = \"A::run()\"; }");
    wxFile legacy(other, wxFile::write);
    CHECK(legacy.Write(L"//繁體中文測試，台灣文字。這是一份中文檔案。\n"
                       "void more(){ /*中文*/ A::run(); }", wxCSConv("BIG5")) && legacy.Close());
    const auto original = diskBytes(caller);
    frame->OpenFolder(root);
    waitIndex();
    CHECK(frame->ExecuteCommand("menuFocusSideBar"));
    auto *tree = wxDynamicCast(frame->SideBar()->FindWindow("WorkspaceTree"), wxTreeCtrl);
    tree->SetFocusedItem(child(tree, tree->GetRootItem(), "calls.cpp"));
    sendKey(tree, WXK_RETURN);
    auto *calls = g_ActiveMadEdit;
    CHECK(calls->GetFileName() == caller);
    calls->SetCaretPosition(original.find("run"));
    CHECK(frame->ExecuteCommand("menuGotoDefinition") && g_ActiveMadEdit->GetFileName() == methods);
    auto *definition = g_ActiveMadEdit;
    CHECK(definition->GetCaretPosition() == 8);
    CHECK(lookup("menuGotoReferences").keys[0] == "Shift-F12");
    {
        MadGotoSource source(*frame, MadGotoSource::Mode::References);
        auto list = source.Query({});
        CHECK(list.items.size() == 2 && list.items[0].subtitle == "1  calls.cpp");
        CHECK(list.items[1].subtitle == "2  other.cpp" && list.items[1].title.Contains(L"中文"));
    }
    struct ReferencesHook : wxModalDialogHook
    {
        bool accept = false;
        int Enter(wxDialog *dialog) override
        {
            if (!dialog->FindWindow("QuickPanelInput")) return wxID_YES;
            dialog->CallAfter([this, dialog] {
                auto *input = wxDynamicCast(dialog->FindWindow("QuickPanelInput"), wxTextCtrl);
                CHECK(g_ActiveMadEdit->GetFileName().EndsWith("calls.cpp"));
                wxKeyEvent arrow(wxEVT_CHAR);
                arrow.m_keyCode = WXK_DOWN;
                input->ProcessWindowEvent(arrow);
                const auto path = g_ActiveMadEdit->GetFileName();
                CHECK(path.EndsWith("other.cpp") && g_ActiveMadEdit->IsReadOnly());
                CHECK(g_ActiveMadEdit->GetCaretPosition() == wxFileOffset(diskBytes(path).find("run")));
                if (accept)
                {
                    arrow.m_keyCode = WXK_UP;
                    input->ProcessWindowEvent(arrow);
                    wxCommandEvent enter(wxEVT_TEXT_ENTER, input->GetId());
                    input->ProcessWindowEvent(enter);
                }
                else dialog->EndModal(wxID_CANCEL);
            });
            return wxID_NONE;
        }
    } hook;
    hook.Register();
    CHECK(frame->ExecuteCommand("menuGotoReferences"));
    CHECK(g_ActiveMadEdit == definition && definition->GetCaretPosition() == 8);
    CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == calls);
    CHECK(frame->ExecuteCommand("menuNavigateForward") && g_ActiveMadEdit == definition);
    calls->SetText(L"//改名\nvoid test(){B::run();}\n/*中文*/ void use(){ A::run(); }");
    MadDocumentSnapshot unsaved;
    CHECK(calls->ReadSnapshot(4096, unsaved) == MadReadResult::Success);
    const auto raw = std::string(unsaved.bytes.begin(), unsaved.bytes.end());
    {
        MadGotoSource source(*frame, MadGotoSource::Mode::References);
        auto list = source.Query({});
        CHECK(list.items.size() == 2 && list.items[0].subtitle == "3  calls.cpp");
        CHECK(list.items[0].title.Contains(L"中文"));
    }
    hook.accept = true;
    CHECK(frame->ExecuteCommand("menuGotoReferences") && g_ActiveMadEdit == calls);
    CHECK(calls->GetCaretPosition() == wxFileOffset(raw.rfind("run")));
    CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == definition);
    CHECK(wxRemoveFile(other));
    {
        MadGotoSource source(*frame, MadGotoSource::Mode::References);
        auto items = source.Query({}).items;
        CHECK(items.size() == 1);
        source.Preview(items[0].id);
        calls->SetText("void foo(){ unknown.run(); }");
        source.Confirm(items[0].id);
        CHECK(g_ActiveMadEdit == definition);
        auto updated = source.Query({}).items;
        CHECK(updated.size() == 1 && updated[0].subtitle.Contains("Candidate"));
        source.Cancel();
    }
    waitIndex();
    definition->SetCaretPosition(diskBytes(methods).find("alone"));
    {
        MadGotoSource source(*frame, MadGotoSource::Mode::References);
        CHECK(source.Query({}).items.empty() && source.Status().Contains("No references"));
    }
    calls->Undo();
    calls->Undo();
    CHECK(!calls->IsModified() && diskBytes(caller) == original);
    definition->SetSyntax("Plain Text");
    CHECK(frame->ExecuteCommand("menuGotoReferences") && g_SearchDialog->IsShown());
    g_SearchDialog->Hide();
    hook.Unregister();
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testBookmarks()
{
    auto line = [](wxFileOffset pos) { return int(pos / 3); };
    std::vector<MadAnchor> marks;
    CHECK(MadBookmarkLine(marks, 0, true, line) == -1);
    marks = {{0}, {3}, {6}};
    CHECK(MadBookmarkLine(marks, 0, true, line) == 2);
    CHECK(MadBookmarkLine(marks, 2, false, line) == 0);
    for (auto &mark : marks) mark.Apply({2, 1, 0});
    MadMergeBookmarks(marks, line);
    CHECK(marks.size() == 2 && marks[1].pos == 5);

    auto *frame = g_MainFrame;
    frame->SetSublimeNavigation(true);
    CHECK(lookup("menuToggleBookmark").keys[0] == "Ctrl-F2");
    CHECK(lookup("menuNextBookmark").keys[0] == "F2");
    CHECK(lookup("menuPreviousBookmark").keys[0] == "Shift-F2");
    const auto path = wxGetCwd() + "/bookmarks.txt";
    wxFile file(path, wxFile::write);
    CHECK(file.Write("012345678901234567890123456789\nnext\nlast") && file.Close());
    frame->OpenFile(path, true);
    auto *editor = g_ActiveMadEdit;
    editor->SetRecordCaretMovements(false);
    editor->SetMaxColumns(8);
    editor->SetWordWrapMode(wwmWrapByColumn);
    editor->SetCaretPosition(25);
    CHECK(!frame->ExecuteCommand("menuNextBookmark") && editor->GetCaretPosition() == 25);
    CHECK(frame->ExecuteCommand("menuToggleBookmark") && editor->GutterMarks().front().pos == 0);
    editor->GoToLine(3);
    CHECK(frame->ExecuteCommand("menuToggleBookmark") && !editor->IsModified());
    CHECK(frame->ExecuteCommand("menuNextBookmark") && editor->GetCaretPosition() == 0);
    CHECK(frame->ExecuteCommand("menuNavigateBack") && editor->GetCaretPosition() == editor->LineStart(2));
    editor->GoToLine(1);
    CHECK(frame->ExecuteCommand("menuPreviousBookmark") && editor->GetCaretPosition() == editor->LineStart(2));
    editor->GoToLine(1);
    CHECK(frame->ExecuteCommand("ecReturn"));
    CHECK(editor->GutterMarks()[0].pos == editor->LineStart(1) && editor->GutterMarks()[1].pos == editor->LineStart(3));
    editor->Undo();
    CHECK(editor->GutterMarks()[0].pos == 0 && editor->GutterMarks()[1].pos == editor->LineStart(2));
    editor->Redo();
    CHECK(editor->GutterMarks()[0].pos == editor->LineStart(1));
    editor->Undo();
    frame->OpenFile("", false);
    CHECK(g_ActiveMadEdit->GutterMarks().empty());
    frame->CloseFile(1);
    CHECK(g_ActiveMadEdit == editor && editor->GutterMarks().size() == 2);
    editor->SetCaretPosition(editor->LineStart(2), editor->LineStart(1) - 1, editor->LineStart(2));
    editor->Delete();
    CHECK(editor->GutterMarks().size() == 1);
    editor->Undo();
    CHECK(frame->ExecuteCommand("menuClearBookmarks") && editor->GutterMarks().empty());
    editor->SetEditMode(emHexMode);
    CHECK(!lookup("menuToggleBookmark").enabled);
    editor->SetEditMode(emTextMode);
    editor->SetWordWrapMode(wwmNoWrap);
    frame->SetSublimeNavigation(false);
    CHECK(lookup("menuToggleBookmark").keys.empty());
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testSearchScan()
{
    g_MainFrame->OpenFile("", false);
    auto *editor = g_ActiveMadEdit;
    editor->SetEncoding("UTF-8");
    editor->SetRecordCaretMovements(false);
    editor->SetText(L"中中a\nAb ab abc\n中");
    editor->ToggleBOM();
    auto scan = [editor](MadQuery query) {
        MadMatchScan result(query);
        int attempts = 0;
        do
        {
            CHECK(!result.CompleteMatches(editor->Document()));
            editor->FindTextAll(result, 1);
            CHECK(++attempts < 50);
        }
        while (result.state == MadScanState::Pending);
        CHECK(result.CompleteMatches(editor->Document()));
        return result.marks.ranges;
    };
    auto adjacent = scan({L"中"});
    CHECK(adjacent.size() == 3 && adjacent[0].begin == 3 && adjacent[0].end == adjacent[1].begin);
    CHECK(scan({"ab"}).size() == 3);
    CHECK(scan({"ab", false, true}).size() == 2);
    CHECK(scan({"ab", false, false, true}).size() == 2);
    CHECK(scan({"ab", false, false, true, 11, 13}).size() == 1);
    CHECK(scan({L"中a\nA"}).at(0).begin == 6);
    CHECK(scan({L"中a\\nA", true}).at(0).begin == 6);
    CHECK(scan({L"(?=中)", true}).size() == 3);
    CHECK(scan({"^", true}).size() == 3);
    CHECK(scan({"$", true}).size() == 3);
    CHECK(scan({"(?<=A)b", true}).at(0).begin == 12);
    std::vector<wxFileOffset> begins, ends;
    CHECK(editor->FindTextAll(L"(?=中)", true, false, false, false, &begins, &ends) == 3);
    CHECK(begins == ends);
    MadMatchScan invalid({"[", true});
    editor->FindTextAll(invalid);
    CHECK(invalid.state == MadScanState::Invalid);
    MadMatchScan cancelled({L"中"});
    editor->FindTextAll(cancelled, 1);
    CHECK(cancelled.state == MadScanState::Pending && !cancelled.marks.ranges.empty());
    editor->ToggleBOM();
    editor->FindTextAll(cancelled);
    CHECK(cancelled.state == MadScanState::Stale && cancelled.marks.ranges.empty());
    editor->SetEncoding("BIG5");
    editor->SetText(L"甲乙甲");
    auto big5 = scan({L"甲"});
    CHECK(big5.size() == 2 && big5.back().begin == 4 && big5.back().end == 6);
    editor->SetEncoding("UTF-8");
    editor->SetText(wxString('z', 40000));
    MadMatchScan many({"z"});
    editor->FindTextAll(many, 100, 20);
    CHECK(many.state == MadScanState::TooMany && !many.CompleteMatches(editor->Document()));
    editor->SetText("word");
    CHECK(editor->FindTextPrevious("$", true, true, false, 4) == SR_YES);
    CHECK(editor->ReplaceTextAll("$", "!", true, true, false) == 1);
    CHECK(editor->GetFileSize() == 5);
    CHECK(editor->LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(g_MainFrame->ExecuteCommand("menuCloseAll"));
}

static void testLiveSearch()
{
    auto *frame = g_MainFrame;
    frame->OpenFile("", false);
    auto *editor = g_ActiveMadEdit;
    editor->SetEncoding("UTF-8");
    editor->SetRecordCaretMovements(false);
    editor->SetText(L"中 a 中 b 中\n" + wxString('\n', 200) + "end");
    CHECK(frame->ExecuteCommand("menuToggleBookmark"));
    CHECK(frame->ExecuteCommand("menuFind"));
    wxTheApp->Yield(true);
    auto *dialog = g_SearchDialog;
    CHECK(dialog && dialog->IsShown());
    dialog->WxCheckBoxMoveFocus->SetValue(false);
    dialog->WxCheckBoxRegex->SetValue(false);
    dialog->WxCheckBoxSearchInSelection->SetValue(false);
    dialog->WxCheckBoxFindHex->SetValue(false);
    auto *field = dialog->m_FindText;
    auto *status = wxDynamicCast(dialog->FindWindow("SearchMatches"), wxStaticText);
    CHECK(status);
    auto wait = [dialog] {
        wxStopWatch timeout;
        while (dialog->Scan().state == MadScanState::Pending && timeout.Time() < 3000)
        {
            wxMilliSleep(5);
            wxTheApp->Yield(true);
        }
        CHECK(dialog->Scan().state != MadScanState::Pending);
    };
    editor->SetCaretPosition(0, 9, 0);
    dialog->WxCheckBoxSearchInSelection->SetValue(true);
    dialog->UpdateSearchInSelection(true);
    field->SetText("no match");
    field->SetText(L"中");
    wait();
    CHECK(editor->TextMarks().ranges.size() == 2 && editor->GetSelectionSize() == 9);
    CHECK(editor->CaptureView().selection->reversed && editor->GutterMarks().size() == 1);
    dialog->WxCheckBoxSearchInSelection->SetValue(false);
    dialog->WxCheckBoxRegex->SetValue(true);
    field->SetText("[");
    wait();
    CHECK(editor->TextMarks().ranges.empty() && status->GetLabel().Contains("Invalid"));
    dialog->WxCheckBoxRegex->SetValue(false);
    field->SetText(L"中");
    wait();
    CHECK(editor->TextMarks().ranges.size() == 3);
    MadViewState start;
    start.caret.pos = 0;
    editor->Visit(start);
    CHECK(frame->ExecuteCommand("menuFindNext"));
    CHECK(editor->TextMarks().current == 0 && status->GetLabel() == "1 / 3");
    CHECK(frame->ExecuteCommand("menuFindNext"));
    CHECK(editor->TextMarks().current == 1 && status->GetLabel() == "2 / 3");
    CHECK(frame->ExecuteCommand("menuFindPrevious"));
    CHECK(editor->TextMarks().current == 0 && editor->TextMarks().ranges.size() == 3);

    const auto original = editor->CaptureView();
    const auto version = editor->Document().Version();
    {
        MadGotoSource source(*frame);
        MadQuickPanel panel(frame, "Goto Anything", source);
        auto *input = wxDynamicCast(panel.FindWindow("QuickPanelInput"), wxTextCtrl);
        CHECK(input);
        panel.CallAfter([&] {
            input->SetValue("#end");
            CHECK(editor->GetCaretPosition() == editor->GetFileSize() && editor->TextMarks().ranges.size() == 1);
            CHECK(editor->CaptureView().top > original.top);
            input->SetValue(L"#中");
            CHECK(editor->TextMarks().ranges.size() == 3 && editor->TextMarks().current == 0);
            wxKeyEvent down(wxEVT_CHAR);
            down.m_keyCode = WXK_DOWN;
            input->ProcessWindowEvent(down);
            CHECK(editor->TextMarks().current == 1 && editor->GetSelectionBeginPos() == 6);
            CHECK(editor->GutterMarks().size() == 1);
            panel.EndModal(wxID_CANCEL);
        });
        panel.Run();
    }
    CHECK(editor->CaptureView().SamePosition(original) && editor->CaptureView().top == original.top);
    CHECK(editor->GetSelectionBeginPos() == 0 && editor->GetSelectionEndPos() == 3);
    CHECK(editor->TextMarks().ranges.size() == 3 && editor->TextMarks().current == 0);
    CHECK(editor->Document().Version() == version && dialog->Scan().query.text == L"中");
    CHECK(editor->GutterMarks().size() == 1 && status->GetLabel() == "1 / 3");

    // Confirming a search replaces both the query and the displayed results.
    {
        MadGotoSource source(*frame);
        const auto result = source.Query("#end");
        CHECK(result.items.size() == 1);
        source.Preview(result.items[0].id);
        source.Confirm(result.items[0].id);
    }
    wxString text;
    field->GetText(text);
    CHECK(text == "end" && dialog->Scan().query.text == "end");
    CHECK(editor->TextMarks().ranges.size() == 1 && status->GetLabel() == "1 / 1");
    CHECK(frame->ExecuteCommand("menuNavigateBack") && editor->GetCaretPosition() == 0);
    field->SetText("");
    CHECK(frame->ExecuteCommand("menuFindNext"));
    CHECK(editor->TextMarks().ranges.empty() && status->GetLabel().empty());
    CHECK(!dialog->Scan().CompleteMatches(editor->Document()));

    field->SetText(L"中");
    wait();
    {
        MadGotoSource source(*frame);
        auto result = source.Query("recent-only.txt");
        auto found = std::find_if(result.items.begin(), result.items.end(), [](const auto &item) {
            return item.title == "recent-only.txt";
        });
        CHECK(found != result.items.end());
        source.Preview(found->id);
        source.Confirm(found->id);
        CHECK(g_ActiveMadEdit != editor && editor->TextMarks().ranges.empty());
        CHECK(!dialog->Scan().CompleteMatches(editor->Document()) && status->GetLabel().empty());
    }
    wxTheApp->ProcessPendingEvents();
    CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == editor);
    editor->SetText(wxString('z', 50000));
    CHECK(editor->TextMarks().ranges.empty());
    field->SetText("z");
    CHECK(dialog->SearchText() && dialog->Scan().state == MadScanState::Pending);
    CHECK(!dialog->Scan().CompleteMatches(editor->Document()));
    field->SetText("x");
    wait();
    CHECK(editor->TextMarks().ranges.empty());
    field->SetText("z");
    wait();
    CHECK(editor->TextMarks().ranges.size() == 50000);
    {
        MadGotoSource source(*frame);
        CHECK(source.Query("#z").items.empty() && source.Pending());
        source.Cancel();
        CHECK(!source.Pending() && editor->TextMarks().ranges.size() == 50000);
    }
    dialog->Show(false);
    CHECK(editor->TextMarks().ranges.empty() && editor->GutterMarks().size() == 1);
    CHECK(editor->LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testFindAll()
{
    auto *frame = g_MainFrame;
    frame->OpenFile("", false);
    auto *editor = g_ActiveMadEdit;
    editor->SetEncoding("UTF-8");
    editor->SetRecordCaretMovements(true);
    const auto text = [&] { wxString s; editor->GetText(s); return s; };
    auto *dialog = g_SearchDialog;
    auto *button = dialog->FindWindow(MadSearchDialog::ID_WXBUTTONFINDALL);
    CHECK(button);
    const auto show = [&](const wxString &query, bool regex = false) {
        CHECK(frame->ExecuteCommand("menuFind"));
        wxTheApp->Yield(true);
        dialog->WxCheckBoxRegex->SetValue(regex);
        dialog->WxCheckBoxWholeWord->SetValue(false);
        dialog->WxCheckBoxCaseSensitive->SetValue(false);
        dialog->WxCheckBoxSearchInSelection->SetValue(false);
        dialog->WxCheckBoxFindHex->SetValue(false);
        dialog->m_FindText->SetText(query);
        CHECK(dialog->SearchText());
    };
    const auto findAll = [&] {
        wxCommandEvent click(wxEVT_BUTTON, button->GetId());
        click.SetEventObject(button);
        CHECK(button->ProcessWindowEvent(click));
    };
    const auto wait = [](auto done) {
        wxStopWatch timer;
        while (!done() && timer.Time() < 5000)
        {
            wxMilliSleep(5);
            wxTheApp->Yield(true);
        }
        CHECK(done());
    };

    const wxString original = L"中 甲 中 中";
    editor->SetText(original);
    editor->SetCaretPosition(0);
    show(L"中");
    CHECK(editor->TextMarks().ranges.size() == 3);
    CHECK(frame->ExecuteCommand("menuFindNext") && frame->ExecuteCommand("menuFindNext"));
    CHECK(editor->TextMarks().current == 1);
    findAll();
    CHECK(!dialog->IsShown() && editor->TextMarks().ranges.empty());
    wxTheApp->Yield(true);
    CHECK(wxWindow::FindFocus() == editor);
    CHECK(editor->MultipleSelections() && editor->MultipleSelections()->items.size() == 3);
    CHECK(editor->MultipleSelections()->primary == 1 && editor->GetCaretPosition() == 11);
    wxKeyEvent input(wxEVT_CHAR);
    input.m_uniChar = L'華';
    CHECK(editor->ProcessWindowEvent(input));
    CHECK(text() == L"華 甲 華 華");
    CHECK(frame->ExecuteCommand("menuUndo") && text() == original);
    CHECK(editor->MultipleSelections() && editor->MultipleSelections()->primary == 1);
    size_t i = 0;
    for (const auto begin : {0, 8, 12})
    {
        const auto &hit = editor->MultipleSelections()->items.at(i++);
        CHECK(hit.Start() == begin && hit.Finish() == begin + 3);
    }
    CHECK(frame->ExecuteCommand("menuRedo") && text() == L"華 甲 華 華");
    CHECK(editor->MultipleSelections() && editor->MultipleSelections()->items.size() == 3);
    wxKeyEvent escape(wxEVT_KEY_DOWN);
    escape.m_keyCode = WXK_ESCAPE;
    CHECK(editor->ProcessWindowEvent(escape));
    CHECK(!editor->IsSelected() && !editor->MultipleSelections() && editor->GetCaretPosition() == 11);

    editor->SetText("aaab a ab");
    show("a+|b", true);
    CHECK(editor->TextMarks().ranges.size() == 5);
    findAll();
    CHECK(editor->MultipleSelections() && editor->MultipleSelections()->items.size() == 5);
    editor->ProcessCommand('x');
    CHECK(text() == "xx x xx");
    editor->SetText("aa");
    show("(?=a)|$", true);
    CHECK(editor->TextMarks().ranges.size() == 3);
    findAll();
    CHECK(editor->MultipleSelections() && editor->MultipleSelections()->items.size() == 3);
    editor->ProcessCommand('x');
    CHECK(text() == "xaxax");
    editor->Undo();
    CHECK(text() == "aa" && editor->MultipleSelections()->items.size() == 3);

    editor->SetText("ab Ab abc ab ab");
    editor->SetCaretPosition(0, 12, 0);
    show("missing");
    findAll();
    CHECK(dialog->IsShown() && editor->CaptureView().selection->reversed && !editor->MultipleSelections());
    dialog->m_FindText->SetText("ab");
    CHECK(dialog->SearchText() && editor->TextMarks().ranges.size() == 5);
    editor->SetReadOnly(true);
    findAll();
    CHECK(dialog->IsShown() && editor->GetSelectionSize() == 12 && !editor->MultipleSelections());
    editor->SetReadOnly(false);
    // SetValue does not emit checkbox events. The click must recheck the
    // options and range even if a cached scan is already complete.
    dialog->WxCheckBoxCaseSensitive->SetValue(true);
    dialog->WxCheckBoxWholeWord->SetValue(true);
    dialog->WxCheckBoxSearchInSelection->SetValue(true);
    dialog->UpdateSearchInSelection(true);
    CHECK(dialog->SearchText() && editor->TextMarks().ranges.size() == 2);
    dialog->WxEditFrom->ChangeValue("3");
    dialog->WxEditTo->ChangeValue("15");
    findAll();
    CHECK(editor->MultipleSelections() && editor->MultipleSelections()->items.size() == 2);
    editor->ProcessCommand('X');
    CHECK(text() == "ab Ab abc X X");

    editor->SetText(wxString('z', 70000));
    editor->SetCaretPosition(1, 4, 1);
    show("z");
    findAll();
    CHECK(dialog->Scan().state == MadScanState::Pending && !editor->MultipleSelections());
    CHECK(editor->GetSelectionSize() == 3 && editor->CaptureView().selection->reversed);
    dialog->Show(false);
    CHECK(!editor->MultipleSelections() && editor->GetSelectionSize() == 3);
    show("z");
    findAll();
    CHECK(dialog->Scan().state == MadScanState::Pending && !editor->MultipleSelections());
    editor->SetText("zz");
    wait([&] { return dialog->Scan().state == MadScanState::Complete; });
    CHECK(editor->TextMarks().ranges.size() == 2 && !editor->MultipleSelections());
    CHECK(dialog->Scan().Current(editor->Document()));
    editor->SetText(wxString('z', 50000));
    findAll();
    CHECK(dialog->Scan().state == MadScanState::Pending && !editor->MultipleSelections());
    wait([&] { return !dialog->IsShown(); });
    CHECK(editor->MultipleSelections() && editor->MultipleSelections()->items.size() == 50000);
    editor->SetRecordCaretMovements(false);
    CHECK(editor->LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testSelectionLines()
{
    auto *frame = g_MainFrame;
    frame->OpenFile("", false);
    auto &edit = *g_ActiveMadEdit;
    edit.SetEncoding("UTF-8");
    edit.SetRecordCaretMovements(false);
    auto text = [&] { wxString s; edit.GetText(s); return s; };
    edit.SetText("cat cat cat");
    edit.SetCaretPosition(1);
    CHECK(frame->ExecuteCommand("menuSelectNext") && edit.GetSelectionSize() == 3);
    CHECK(frame->ExecuteCommand("menuSelectNext") && edit.MultipleSelections());
    CHECK(frame->ExecuteCommand("menuSkipNext") && edit.GetSelectionBeginPos() == 8);
    CHECK(!lookup("menuJoinLines").enabled);
    edit.ProcessCommand('x');
    CHECK(text() == "x cat x");
    edit.Undo();
    CHECK(frame->ExecuteCommand("menuSelectNext") && edit.MultipleSelections()->items.size() == 3);
    CHECK(frame->ExecuteCommand("menuRemoveSelection") && edit.MultipleSelections()->items.size() == 2);
    edit.SetText(L"甲\r\n乙\n丙");
    edit.ToggleBOM();
    CHECK(edit.SetSelections({{{{3, edit.GetFileSize()}, true}}}));
    CHECK(frame->ExecuteCommand("menuSplitLines"));
    CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items.size() == 3);
    CHECK(edit.MultipleSelections()->primary == 0);
    edit.ProcessCommand('q');
    CHECK(text() == "q\r\nq\nq");
    edit.Undo();
    edit.CollapseSelections();
    edit.SetCaretPosition(edit.GetFileSize());
    CHECK(frame->ExecuteCommand("menuMoveLinesUp"));
    CHECK(text() == L"甲\r\n丙\n乙" && edit.GetCaretPosition() == 11);
    CHECK(frame->ExecuteCommand("menuMoveLinesDown") && text() == L"甲\r\n乙\n丙");
    edit.SetInsertNewLineType(nltDOS);
    CHECK(frame->ExecuteCommand("menuDuplicateLines"));
    CHECK(text() == L"甲\r\n乙\n丙\r\n丙");
    edit.Undo();
    edit.Redo();
    CHECK(edit.GetCaretPosition() == edit.GetFileSize());
    edit.Undo();
    edit.SetCaretPosition(3);
    CHECK(frame->ExecuteCommand("menuJoinLines") && text() == L"甲 乙\n丙");
    edit.Undo();
    CHECK(text() == L"甲\r\n乙\n丙" && edit.GetFileSize() == 15);
    edit.SetSyntax("C/C++");
    CHECK(frame->ExecuteCommand("menuToggleComment") && text().StartsWith("//"));
    CHECK(frame->ExecuteCommand("menuToggleComment") && text() == L"甲\r\n乙\n丙");
    edit.SetEditMode(emHexMode);
    CHECK(!lookup("menuSelectNext").enabled && !lookup("menuMoveLinesUp").enabled);
    edit.SetEditMode(emTextMode);
    CHECK(edit.LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testTemplates()
{
    auto *frame = g_MainFrame;
    frame->OpenFile("", false);
    auto &edit = *g_ActiveMadEdit;
    edit.SetEncoding("UTF-8");
    edit.SetRecordCaretMovements(false);
    auto text = [&] { wxString s; edit.GetText(s); return s; };
    edit.SetText("alpha alphabet alp");
    edit.SetCaretPosition(edit.GetFileSize());
    wxFileOffset from;
    auto words = edit.Completions(false, from);
    CHECK(from == 15 && words.size() == 2 && words.count("alpha"));
    CHECK(edit.ExpandTemplate(from, words.at("alpha"), false) && text() == "alpha alphabet alpha");
    edit.Undo();
    CHECK(text() == "alpha alphabet alp");
    edit.SetText("def");
    edit.SetCaretPosition(3);
    auto snippets = edit.Completions(true, from);
    CHECK(from == 0 && snippets.size() == 1);
    CHECK(!edit.ExpandTemplate(from, "${1:x}${1:y}", true) && text() == "def");
    CHECK(edit.ExpandTemplate(from, snippets.at("def"), true));
    auto selected = [&] { wxString s; edit.GetSelText(s); return s; };
    CHECK(selected() == "name");
    edit.ProcessCommand(L'甲');
    edit.ProcessCommand('X');
    edit.ProcessCommand('Y');
    edit.ProcessCommand(ecTab);
    CHECK(selected() == "args");
    edit.ProcessCommand(ecDecreaseIndent);
    CHECK(selected() == L"甲XY");
    edit.ProcessCommand(ecTab);
    edit.ProcessCommand(ecTab);
    CHECK(selected() == "pass");
    edit.ProcessCommand(ecTab);
    CHECK(!edit.IsSelected() && edit.GetCaretPosition() == edit.GetFileSize());
    edit.SetText("");
    CHECK(edit.ExpandTemplate(0, "v=${1:val};$0", true));
    wxKeyEvent esc(wxEVT_KEY_DOWN);
    esc.m_keyCode = WXK_ESCAPE;
    edit.ProcessWindowEvent(esc);
    CHECK(!edit.IsSelected() && text() == "v=val;");
    edit.Undo();
    CHECK(text().empty());
    edit.SetReadOnly(true);
    CHECK(!edit.ExpandTemplate(0, "abc", true) && !lookup("menuInsertSnippet").enabled);
    edit.SetReadOnly(false);
    CHECK(edit.LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testFolds()
{
    auto *frame = g_MainFrame;
    frame->OpenFile("", false);
    auto &edit = *g_ActiveMadEdit;
    edit.SetEncoding("UTF-8");
    edit.SetRecordCaretMovements(false);
    auto text = [&] { wxString s; edit.GetText(s); return s; };
    const wxString original = L"first {\n  甲\n  乙\n}\nnext:\n  body\nend";
    edit.SetText(original);
    edit.SetCaretPosition(0);
    const auto v = edit.Document().Version();
    CHECK(frame->ExecuteCommand("menuFold"));
    CHECK(edit.HasFolds() && edit.VisibleRow(3) == 1 && edit.DocumentRow(1) == 3);
    edit.Update();
    edit.ProcessCommand(ecDown);
    CHECK(edit.GetCaretPosition() == edit.LineStart(3));
    edit.ProcessCommand(ecUp);
    CHECK(edit.GetCaretPosition() == 0);
    edit.GoToLine(5);
    CHECK(edit.FoldBlock() && edit.DocumentRow(3) == 6);
    CHECK(text() == original && edit.Document().Version() == v);
    edit.Unfold(false);
    CHECK(edit.HasFolds() && edit.DocumentRow(3) == 5);
    edit.GoToLine(2);
    CHECK(!edit.HasFolds() && edit.GetCaretPosition() == edit.LineStart(1));
    edit.SetCaretPosition(edit.LineStart(3), 0, edit.LineStart(3));
    CHECK(edit.FoldBlock() && edit.DocumentRow(1) == 3);
    edit.ProcessCommand('X');
    CHECK(text() == "X" + original);
    edit.Undo();
    CHECK(text() == original);
    CHECK(frame->ExecuteCommand("menuUnfoldAll") && !edit.HasFolds());
    edit.GoToLine(1);
    CHECK(edit.FoldBlock());
    edit.SetEditMode(emColumnMode);
    CHECK(!edit.HasFolds() && !lookup("menuFold").enabled);
    edit.SetEditMode(emTextMode);
    CHECK(edit.LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testMacros()
{
    auto *frame = g_MainFrame;
    frame->OpenFile("", false);
    auto &edit = *g_ActiveMadEdit;
    edit.SetEncoding("UTF-8");
    edit.SetRecordCaretMovements(false);
    auto text = [&] { wxString s; edit.GetText(s); return s; };
    edit.SetText("ab");
    edit.SetCaretPosition(0);
    CHECK(frame->ExecuteCommand("menuRecordMacro"));
    CHECK(!frame->ExecuteCommand("menuReplayMacro"));
    edit.ProcessCommand(ecRight);
    edit.ProcessCommand(ecDelete);
    edit.ProcessCommand(L'好');
    CHECK(frame->ExecuteCommand("menuDuplicateLines"));
    CHECK(frame->ExecuteCommand("menuRecordMacro"));
    CHECK(text().StartsWith(L"a好"));
    CHECK(edit.LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    frame->OpenFile("", false);
    auto &other = *g_ActiveMadEdit;
    other.SetEncoding("UTF-8");
    other.SetText("cd");
    other.SetCaretPosition(0);
    other.SetInsertNewLineType(nltUNIX);
    other.SetReadOnly(true);
    CHECK(!frame->ExecuteCommand("menuReplayMacro") && other.GetFileSize() == 2);
    other.SetReadOnly(false);
    CHECK(frame->ExecuteCommand("menuReplayMacro"));
    wxString result;
    other.GetText(result);
    CHECK(result == L"c好\nc好");
    CHECK(frame->ExecuteCommand("menuRecordMacro"));
    CHECK(frame->ExecuteCommand("menuRecordMacro"));
    CHECK(!lookup("menuReplayMacro").enabled);
    CHECK(other.LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(edit.LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testScriptNavigation()
{
    auto *frame = g_MainFrame;
    const auto root = wxGetCwd() + "/scripts";
    CHECK(wxMkdir(root));
    writeSample(root + "/lib.cpp", "void compute() {}");
    writeSample(root + "/lib.py", "def compute(v):\n    return v\n");
    writeSample(root + "/call.py", "compute(1) # compute()\n");
    writeSample(root + "/lib.ts", "export function compute(v: number) { return v; }\n");
    writeSample(root + "/view.tsx", "export function showPanel() { return <Panel/>; }\n");
    writeSample(root + "/call.jsx", "showPanel();\n");
    writeSample(root + "/call.js", "compute(1); // compute()\n");
    frame->OpenFolder(root);
    waitIndex();
    for (const auto &pair : std::map<wxString, wxString>{
             {"call.py", "lib.py"}, {"call.js", "lib.ts"}, {"call.jsx", "view.tsx"}})
    {
        const auto caller = root + "/" + pair.first;
        const auto target = root + "/" + pair.second;
        frame->OpenFile(caller, true);
        auto *origin = g_ActiveMadEdit;
        origin->SetCaretPosition(2);
        MadGotoSource lookup(*frame, MadGotoSource::Mode::Definition);
        auto items = lookup.Query({}).items;
        CHECK(items.size() == 1 && items.front().subtitle.Contains(pair.second));
        lookup.Confirm(items[0].id);
        auto *dest = g_ActiveMadEdit;
        CHECK(dest != origin && dest->GetFileName() == target);
        const auto pos = dest->GetCaretPosition();
        MadGotoSource refs(*frame, MadGotoSource::Mode::References);
        CHECK(refs.Query({}).items.size() == 1);
        dest->SetCaretPosition(0);
        dest->ProcessCommand(' ');
        CHECK(frame->ExecuteCommand("menuNavigateBack") && g_ActiveMadEdit == origin);
        origin->SetCaretPosition(1);
        CHECK(frame->ExecuteCommand("menuGotoDefinition"));
        CHECK(g_ActiveMadEdit == dest && dest->GetCaretPosition() == pos + 1);
        dest->Undo();
        CHECK(frame->ExecuteCommand("menuCloseAll"));
    }
}

static void testWorkspaceMonitor()
{
    auto *frame = g_MainFrame;
    auto &workspace = frame->Workspace();
    const auto root = wxGetCwd() + "/watched";
    const auto other = wxGetCwd() + "/elsewhere";
    CHECK(wxMkdir(root) && wxMkdir(other) && wxMkdir(root + "/.git"));
    frame->OpenFile("", false);
    auto *draft = g_ActiveMadEdit;
    draft->ProcessCommand('a');
    frame->OpenFolder(root);
    waitIndex();
    auto waitChange = [&](uint64_t before) {
        wxStopWatch timer;
        while (before == workspace.Version() && timer.Time() < 7000)
        {
            wxTheApp->Yield(true);
            wxMilliSleep(10);
        }
        CHECK(before != workspace.Version());
        waitIndex();
    };
    auto version = workspace.Version();
    writeSample(root + "/.git/hidden.py", "def hidden(): pass");
    writeSample(root + "/module.py", "def original(): pass");
    writeSample(root + "/remove");
    waitChange(version);
    CHECK(workspace.Paths() == std::vector<wxString>({"module.py", "remove"}));
    auto count = [&](const std::string &name) {
        return frame->SymbolIndex().Lookup(*frame, nullptr, name).size();
    };
    CHECK(count("original") == 1 && count("hidden") == 0);
    auto *tree = wxDynamicCast(frame->SideBar()->FindWindow("WorkspaceTree"), wxTreeCtrl);
    CHECK(tree && child(tree, tree->GetRootItem(), "module.py").IsOk());

    version = workspace.Version();
    writeSample(root + "/module.py", "def modified_function(): pass");
    waitChange(version);
    CHECK(count("original") == 0 && count("modified_function") == 1);
    CHECK(frame->ExecuteCommand("menuWatchWorkspace"));
    version = workspace.Version();
    CHECK(wxRemoveFile(root + "/remove"));
    CHECK(wxRenameFile(root + "/module.py", root + "/renamed.py"));
    CHECK(frame->ExecuteCommand("menuWatchWorkspace"));
    waitChange(version);
    CHECK(workspace.Paths() == std::vector<wxString>({"renamed.py"}));
    CHECK(child(tree, tree->GetRootItem(), "renamed.py").IsOk());

    MadTaskQueue queue;
    workspace.Poll(queue);
    frame->OpenFolder(other);
    waitIndex();
    CHECK(workspace.Paths().empty() && count("modified_function") == 0);
    struct Switch : wxModalDialogHook
    {
        int Enter(wxDialog *dialog) override
        {
            if (dialog->GetTitle() != "Switch Workspace") return wxID_NO;
            dialog->CallAfter([dialog] {
                auto *input = wxDynamicCast(dialog->FindWindow("QuickPanelInput"), wxTextCtrl);
                input->SetValue("watched");
                wxCommandEvent event(wxEVT_TEXT_ENTER, input->GetId());
                input->ProcessWindowEvent(event);
            });
            return wxID_NONE;
        }
    } hook;
    hook.Register();
    CHECK(frame->ExecuteCommand("menuSwitchWorkspace"));
    hook.Unregister();
    waitIndex();
    CHECK(workspace.Root() == root && count("modified_function") == 1);
    CHECK(g_ActiveMadEdit == draft && draft->IsModified() && draft->GetFileSize() == 1);
    draft->Undo();
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testSplitView()
{
    auto *frame = g_MainFrame;
    auto path = wxGetCwd() + "/views.txt";
    const wxString sample = "alpha\r\nbeta\ngamma\n" + wxString('\n', 100);
    writeSample(path, sample);
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    edit->SetRecordCaretMovements(false);
    const auto id = edit->Document().Id();
    const auto version = edit->Document().Version();
    auto text = [&] { wxString s; edit->GetText(s); return s; };
    auto swap = [&] {
        CHECK(frame->ExecuteCommand("menuOtherView"));
        CHECK(frame->FindDocument(id) == edit && g_ActiveMadEdit == edit);
    };
    CHECK(!lookup("menuOtherView").enabled && frame->ExecuteCommand("menuSplitView"));
    CHECK(edit->IsSplit() && !lookup("menuSplitView").enabled && frame->OpenedFileCount() == 1);
    auto second = edit->CaptureView();
    second.top = 50;
    second.caret.pos = 70;
    edit->Visit(second);
    swap();
    CHECK(edit->CaptureView().top == 0);
    edit->SetCaretPosition(11, 7, 11);
    swap();
    CHECK(edit->CaptureView().top == 50 && edit->GetCaretPosition() == 70);
    CHECK(version == edit->Document().Version() && !edit->IsModified());
    edit->SetCaretPosition(0);
    edit->ProcessCommand('A');
    swap();
    CHECK(edit->GetSelectionBeginPos() == 8 && edit->GetSelectionEndPos() == 12);
    edit->ProcessCommand('B');
    CHECK(text() == "Aalpha\r\nB\ngamma\n" + wxString('\n', 100));
    swap();
    CHECK(edit->GetCaretPosition() == 1 && !edit->IsSelected());
    CHECK(frame->ExecuteCommand("menuUndo") && text() == "A" + sample);
    CHECK(frame->ExecuteCommand("menuRedo") && frame->ExecuteCommand("menuSave"));
    CHECK(!edit->IsModified() && diskBytes(path) == text().utf8_string());
    CHECK(edit->SetSelections({{{{0, 1}, false}, {{2, 3}, true}}, 1}));
    swap();
    edit->GoToLine(3);
    edit->ProcessCommand('X');
    swap();
    CHECK(edit->MultipleSelections() && edit->MultipleSelections()->primary == 1);
    CHECK(frame->ExecuteCommand("menuSingleView") && !edit->IsSplit() && edit->IsModified());
    edit->Undo();
    CHECK(!edit->IsModified());
    CHECK(frame->ExecuteCommand("menuSplitView"));
    frame->OpenFile("", false);
    CHECK(!g_ActiveMadEdit->IsSplit() && frame->OpenedFileCount() == 2);
    frame->OpenFile(path, true);
    CHECK(g_ActiveMadEdit == edit && edit->IsSplit() && frame->OpenedFileCount() == 2);
    CHECK(frame->ExecuteCommand("menuHexMode") && !edit->IsSplit() && !lookup("menuSplitView").enabled);
    CHECK(frame->ExecuteCommand("menuTextMode") && frame->ExecuteCommand("menuSplitView"));
    CHECK(frame->ExecuteCommand("menuCloseAll") && frame->OpenedFileCount() == 0);
    CHECK(!frame->FindDocument(id));
}

static void waitForUI(const std::function<bool()> &ready)
{
    wxStopWatch timer;
    while (!ready() && timer.Time() < 8000)
    {
        wxTheApp->Yield(true);
        wxMilliSleep(10);
    }
    CHECK(ready());
}

static void testGitStatus()
{
    const auto root = wxGetCwd() + "/git-project";
    if (!wxDirExists(root)) return;
    auto *frame = g_MainFrame;
    auto *bar = frame->GetStatusBar();
    auto expect = [&](const wxString &value) {
        waitForUI([&] { return bar->GetFieldsCount() == 8 && bar->GetStatusText(7).Contains(value); });
    };
    frame->OpenFolder(root);
    waitIndex();
    frame->OpenFile(root + "/versions.txt", true);
    expect("feature  5  MM");
    frame->OpenFile(root + "/conflict.txt", true);
    frame->OpenFile(root + "/example.log", true);
    expect("Ignored");
    frame->OpenFile(root + "/clean.txt", true);
    expect("Clean");
    CHECK(frame->ExecuteCommand("menuGitStatus"));
    CHECK(bar->GetFieldsCount() == 7 && !lookup("menuRefreshGit").enabled);
    CHECK(frame->ExecuteCommand("menuGitStatus"));
    expect("feature  5  Clean");
    writeSample(root + "/external.txt");
    expect("feature  6  Clean");
    CHECK(wxRemoveFile(root + "/external.txt"));
    CHECK(frame->ExecuteCommand("menuRefreshGit"));
    expect("feature  5  Clean");
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testGitSidebar()
{
    auto *frame = g_MainFrame;
    const auto root = wxGetCwd() + "/git-project";
    if (!wxDirExists(root)) return;
    auto *bar = frame->SideBar();
    auto *tree = wxDynamicCast(bar->FindWindow("WorkspaceTree"), wxTreeCtrl);
    auto top = [&] { return tree->GetRootItem(); };
    auto image = [&](const wxString &name) { return tree->GetItemImage(child(tree, top(), name)); };
    CHECK(tree && image("clean.txt") < 0);
    CHECK(image("versions.txt") == 1 && image(L"新 file.txt") == 3);
    CHECK(image("example.log") == 4 && image("conflict.txt") == 5);
    auto nested = child(tree, top(), "nested");
    tree->Expand(nested);
    auto gone = child(tree, nested, "deleted.txt");
    CHECK(tree->GetItemImage(gone) == 2 && tree->GetItemImage(child(tree, nested, "added.txt")) == 0);
    tree->UnselectAll();
    tree->SelectItem(gone);
    tree->SetFocusedItem(gone);
    sendKey(tree, WXK_RETURN);
    CHECK(frame->OpenedFileCount() == 0 && bar->SelectedFiles().empty());
    CHECK(!wxFileExists(root + "/nested/deleted.txt"));
    tree->UnselectAll();
    tree->SelectItem(child(tree, nested, "added.txt"));
    CHECK(frame->ExecuteCommand("menuGitStatus"));
    CHECK(image("versions.txt") < 0);
    CHECK(bar->SelectedFiles() == std::vector<wxString>{root + "/nested/added.txt"});
    CHECK(frame->ExecuteCommand("menuGitStatus"));
    waitForUI([&] { return image("versions.txt") == 1; });
    CHECK(tree->IsExpanded(child(tree, top(), "nested")));
    const auto exclude = frame->m_Config->Read("/MadEdit/WorkspaceExclude", "");
    frame->m_Config->Write("/MadEdit/WorkspaceExclude", ".git;deleted.txt");
    frame->OpenFolder(root + "/nested");
    waitFolder();
    waitForUI([&] { return image("added.txt") == 0; });
    CHECK(tree->GetChildrenCount(top(), false) == 1);
    frame->m_Config->Write("/MadEdit/WorkspaceExclude", exclude);
    frame->OpenFolder(root);
    waitIndex();
}

static void testIncrementalDiff()
{
    auto *frame = g_MainFrame;
    const auto path = wxGetCwd() + "/changes.txt";
    writeSample(path, L"\ufeff首行\nkeep\nremoved\nend\n");
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    edit->SetRecordCaretMovements(false);
    CHECK(frame->ExecuteCommand("menuSplitView"));
    edit->SetText(L"\ufeffchanged\nkeep\nend\nnew\n");
    using K = MadDiffKind;
    auto marked = [&](size_t line, K kind) {
        return edit->DiffMarks().size() > line && edit->DiffMarks()[line] == kind;
    };
    waitForUI([&] { return marked(0, K::Replace); });
    CHECK(marked(1, K::Equal) && marked(2, K::Delete) && marked(3, K::Insert));
    CHECK(frame->ExecuteCommand("menuOtherView") && marked(3, K::Insert));
    CHECK(frame->ExecuteCommand("menuIncrementalDiff") && edit->DiffMarks().empty());
    CHECK(frame->ExecuteCommand("menuDiffDisk"));
    waitForUI([&] { return marked(2, K::Delete); });
    CHECK(frame->ExecuteCommand("menuSave"));
    waitForUI([&] { return edit->DiffMarks().empty(); });
    CHECK(diskBytes(path).substr(0, 3) == "\xef\xbb\xbf");
    writeSample(path, L"\ufeffchanged\nother\nend\nnew\n");
    waitForUI([&] { return marked(1, K::Replace); });
    edit->ProcessCommand('x');
    CHECK(edit->DiffMarks().empty());
    edit->Undo();
    const auto limit = frame->m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000);
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", 1L);
    frame->ApplyPerformance(frame->Performance());
    CHECK(frame->ExecuteCommand("menuDiffDisk"));
    waitForUI([&] { return frame->GetStatusBar()->GetStatusText().Contains("limit"); });
    CHECK(edit->DiffMarks().empty());
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", limit);
    frame->ApplyPerformance(frame->Performance());
    CHECK(frame->ExecuteCommand("menuCloseAll"));

    const auto git = wxGetCwd() + "/git-project/versions.txt";
    if (!wxFileExists(git)) return;
    frame->OpenFile(git, true);
    edit = g_ActiveMadEdit;
    CHECK(frame->ExecuteCommand("menuDiffHead"));
    waitForUI([&] { return marked(0, K::Replace); });
    edit->SetText("index\nsame\n");
    CHECK(frame->ExecuteCommand("menuDiffIndex"));
    CHECK(frame->ExecuteCommand("menuDiffHead"));
    waitForUI([&] { return marked(0, K::Replace); });
    edit->Undo();
    CHECK(frame->ExecuteCommand("menuDiffIndex"));
    waitForUI([&] { return marked(0, K::Replace); });
    CHECK(frame->ExecuteCommand("menuDiffDisk"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testChangeActions()
{
    auto *frame = g_MainFrame;
    auto path = wxGetCwd() + "/hunks.txt";
    const wxString input = L"\ufeff舊\r\nkeep\nremoved\nend\n";
    writeSample(path, input);
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    edit->SetRecordCaretMovements(false);
    auto contents = [&] { wxString text; edit->GetText(text, false); return text; };
    auto line = [&] { return edit->GetLineByPos(edit->GetCaretPosition()); };
    auto ready = [&] { return !edit->DiffMarks().empty(); };
    auto revert = [&] {
        waitForUI(ready);
        auto version = edit->Document().Version();
        CHECK(frame->ExecuteCommand("menuRevertChange"));
        waitForUI([&] { return edit->Document().Version() != version; });
    };
    edit->SetText(L"\ufeffnew\nkeep\nend\nextra\n");
    waitForUI(ready);
    edit->SetCaretPosition(3);
    CHECK(frame->ExecuteCommand("menuNextChange") && line() == 2);
    CHECK(frame->ExecuteCommand("menuPreviousChange") && line() == 0);
    CHECK(frame->ExecuteCommand("menuPreviousChange") && line() == 3);
    CHECK(frame->ExecuteCommand("menuNextChange") && line() == 0);
    edit->SetReadOnly(true);
    CHECK(!lookup("menuRevertChange").enabled && lookup("menuPreviewChange").enabled);
    edit->SetReadOnly(false);
    struct Preview : wxModalDialogHook
    {
        bool seen = false;
        int Enter(wxDialog *dialog) override
        {
            if (dialog->GetTitle() != "Preview Change") return wxID_CANCEL;
            auto *original = dynamic_cast<MadEdit *>(dialog->FindWindow("OriginalLines"));
            auto *edited = dynamic_cast<MadEdit *>(dialog->FindWindow("EditedLines"));
            wxString a, b;
            CHECK(original && original->IsReadOnly() && edited && edited->IsReadOnly());
            original->GetText(a);
            edited->GetText(b);
            CHECK(a == L"舊\r\n" && b == "new\n");
            seen = true;
            return wxID_CANCEL;
        }
    } preview;
    preview.Register();
    CHECK(frame->ExecuteCommand("menuPreviewChange") && preview.seen);
    preview.Unregister();
    revert();
    CHECK(contents() == L"\ufeff舊\r\nkeep\nend\nextra\n");
    edit->Undo();
    CHECK(contents() == L"\ufeffnew\nkeep\nend\nextra\n");
    edit->Redo();
    edit->GoToLine(3);
    revert();
    CHECK(contents() == input + "extra\n");
    edit->GoToLine(5);
    revert();
    CHECK(contents() == input && diskBytes(path) == input.utf8_string());

    edit->GoToLine(1);
    edit->ProcessCommand('x');
    waitForUI(ready);
    auto unsaved = contents();
    writeSample(path, "outside\n");
    CHECK(frame->ExecuteCommand("menuRevertChange"));
    waitForUI([&] { return frame->GetStatusBar()->GetStatusText().Contains("out of date"); });
    CHECK(contents() == unsaved && diskBytes(path) == "outside\n");
    CHECK(edit->LoadFromFile(path, "UTF-8"));
    edit->SetText("");
    revert();
    CHECK(contents() == "outside\n");
    CHECK(edit->LoadFromFile(path, "UTF-8"));
    CHECK(frame->ExecuteCommand("menuCloseAll"));

    auto git = wxGetCwd() + "/git-project/versions.txt";
    if (!wxFileExists(git)) return;
    frame->OpenFile(git, true);
    edit = g_ActiveMadEdit;
    edit->SetCaretPosition(0);
    CHECK(frame->ExecuteCommand("menuDiffIndex"));
    revert();
    CHECK(contents() == "index\nsame\n" && diskBytes(git) == "disk\nsame\n");
    CHECK(frame->ExecuteCommand("menuDiffHead"));
    revert();
    CHECK(contents() == "before\nsame\n");
    edit->Undo();
    edit->Undo();
    CHECK(!edit->IsModified() && contents() == "disk\nsame\n");
    CHECK(frame->ExecuteCommand("menuDiffDisk") && frame->ExecuteCommand("menuCloseAll"));
}

static void testVersionComparison()
{
    auto *frame = g_MainFrame;
    const auto root = wxGetCwd() + "/git-project";
    if (!wxDirExists(root)) return;
    const auto path = root + "/versions.txt";
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    edit->SetRecordCaretMovements(false);
    edit->SetText("buffer\nsame\n");
    edit->GoToLine(2);
    const auto id = edit->Document().Id();
    const auto version = edit->Document().Version();
    struct Versions : wxModalDialogHook
    {
        std::function<void(wxDialog *, wxChoice *, wxChoice *)> run;
        int seen = 0;
        int Enter(wxDialog *dialog) override
        {
            if (dialog->GetTitle() != "Compare Versions") return wxID_CANCEL;
            ++seen;
            dialog->CallAfter([this, dialog] {
                auto *left = wxDynamicCast(dialog->FindWindow("LeftVersion"), wxChoice);
                auto *right = wxDynamicCast(dialog->FindWindow("RightVersion"), wxChoice);
                CHECK(left && right && left->GetStringSelection() == "Disk" &&
                      right->GetStringSelection() == "Current Buffer");
                run(dialog, left, right);
            });
            return wxID_NONE;
        }
    } hook;
    auto choose = [](wxChoice *control, const wxString &label) {
        CHECK(control->SetStringSelection(label));
        wxCommandEvent event(wxEVT_CHOICE, control->GetId());
        event.SetEventObject(control);
        control->ProcessWindowEvent(event);
    };
    hook.Register();
    hook.run = [&](wxDialog *dialog, wxChoice *left, wxChoice *right) {
        const wxString labels[] = {"Disk", "Git HEAD", "Git Index", "Current Buffer"};
        const wxString expected[] = {"disk", "before", "index", "buffer"};
        for (int i = 0; i < 3; ++i)
            for (int j = i + 1; j < 4; ++j)
            {
                choose(left, labels[i]);
                choose(right, labels[j]);
                auto patch = comparison(dialog, "1 of 1");
                CHECK(patch.Contains(expected[i] + "  [LF]") && patch.Contains(expected[j] + "  [LF]"));
                CHECK(!wxWindow::FindWindowByLabel("Go to Left", dialog)->IsEnabled());
                CHECK(wxWindow::FindWindowByLabel("Go to Right", dialog)->IsEnabled() == (j == 3));
            }
        choose(left, "Current Buffer");
        CHECK(comparison(dialog, "different versions").empty());
        choose(right, "Disk");
        CHECK(comparison(dialog, "1 of 1").Contains("disk  [LF]"));
        writeSample(path, "outside\nsame\n");
        auto *status = dialog->FindWindow("DiffStatus");
        waitForUI([&] { return status->GetLabel().Contains("Source changed"); });
        click(dialog, "Recompare");
        CHECK(comparison(dialog, "1 of 1").Contains("outside  [LF]"));
        writeSample(path, "disk\nsame\n");
        click(dialog, "Go to Left");
    };
    CHECK(frame->ExecuteCommand("menuCompareVersions") && hook.seen == 1);
    CHECK(g_ActiveMadEdit == edit && edit->Document().Id() == id && edit->Document().Version() == version);
    CHECK(edit->GetCaretPosition() == 0 && edit->IsModified() && diskBytes(path) == "disk\nsame\n");
    edit->Undo();
    CHECK(!edit->IsModified());
    frame->OpenFile(root + L"/新 file.txt", true);
    hook.run = [&](wxDialog *dialog, wxChoice *left, wxChoice *) {
        choose(left, "Git HEAD");
        CHECK(comparison(dialog, "Git HEAD version unavailable").empty());
        choose(left, "Disk");
        CHECK(comparison(dialog, "identical").empty());
        dialog->EndModal(wxID_CANCEL);
    };
    CHECK(frame->ExecuteCommand("menuCompareVersions") && hook.seen == 2);
    hook.Unregister();
    CHECK(frame->ExecuteCommand("menuCloseAll") && !lookup("menuCompareVersions").enabled);
}

static void testMinimap()
{
    auto *frame = g_MainFrame;
    auto &pane = frame->m_AuiManager.GetPane("minimap");
    CHECK(pane.IsOk() && !pane.IsShown() && frame->ExecuteCommand("menuMinimap"));
    CHECK(frame->m_Config->ReadBool("/MadEdit/Minimap", false) && !pane.IsShown());
    const wxString path = wxGetCwd() + "/overview.cpp";
    wxString sample;
    for (int i = 0; i < 1500; ++i) sample += L"\tint count = 42; // 測試\n";
    writeSample(path, sample);
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    auto *map = pane.window;
    waitForUI([&] { return map->IsShownOnScreen() && map->GetClientSize().y > 100; });
    CHECK(frame->ExecuteCommand("menuSplitView"));
    edit->SetRecordCaretMovements(false);
    edit->SetCaretPosition(4, 1, 4);
    const auto version = edit->Document().Version();
    auto mouse = [&](wxEventType type, int y) {
        wxMouseEvent e(type);
        e.SetEventObject(map);
        e.SetPosition(wxPoint(10, y));
        e.SetLeftDown(type != wxEVT_LEFT_UP);
        map->GetEventHandler()->ProcessEvent(e);
    };
    int middle = map->GetClientSize().y / 2;
    mouse(wxEVT_LEFT_DOWN, middle);
    int scroll = edit->CaptureView().top;
    CHECK(scroll > 0 && map->HasCapture());
    mouse(wxEVT_MOTION, middle + 75);
    mouse(wxEVT_LEFT_UP, middle + 75);
    CHECK(!map->HasCapture() && edit->CaptureView().top > scroll);
    CHECK(edit->GetSelectionBeginPos() == 1 && edit->GetSelectionEndPos() == 4);
    CHECK(edit->Document().Version() == version && !edit->IsModified());
    CHECK(frame->ExecuteCommand("menuOtherView") && edit->CaptureView().top == 0);
    edit->ProcessCommand('B');
    map->Refresh();
    map->Update();
    edit->Undo();
    CHECK(!edit->IsModified() && frame->ExecuteCommand("menuHexMode"));
    waitForUI([&] { return !map->IsShown(); });
    CHECK(frame->ExecuteCommand("menuTextMode"));
    waitForUI([&] { return map->IsShown(); });
    CHECK(frame->ExecuteCommand("menuMinimap") && !map->IsShown());
    CHECK(!frame->m_Config->ReadBool("/MadEdit/Minimap", true));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testColourMinimap()
{
    auto &frame = *g_MainFrame;
    auto &display = frame.Display();
    auto previous = frame.Performance();
    auto &pane = frame.m_AuiManager.GetPane("minimap");
    CHECK(!pane.IsShown() && !display.CachedRows());
    auto path = wxGetCwd() + "/colour.cpp";
    wxString source = L"int value = 42; // 中文\n    /* one\n     two */\nreturn 7;\n";
    for (int i = 0; i < 800; ++i) source += "return 2;\n";
    writeSample(path, source);
    frame.OpenFile(path, true);
    auto &edit = *g_ActiveMadEdit;
    auto attr = [&](MadAttributeElement kind) { return edit.GetSyntax()->DisplayAttributes(kind)->color; };
    frame.ToggleFeature(MadFeature::ColourMinimap);
    CHECK(!pane.IsShown() && !display.CachedRows());
    CHECK(frame.ExecuteCommand("menuMinimap"));
    CHECK(display.CachedRows() <= 64);
    waitForUI([&] { return display.CachedRows() >= 65; });
    CHECK(display.HasColour(0, attr(aeNumber)) && display.HasColour(0, attr(aeComment)));
    CHECK(display.HasColour(2, attr(aeComment)));
    CHECK(frame.ExecuteCommand("menuAddView") && frame.ExecuteCommand("menuAddView"));
    edit.SetCaretPosition(0);
    CHECK(edit.FoldBlock());
    waitForUI([&] { return !display.HasColour(2, attr(aeComment)) && display.HasColour(3, attr(aeNumber)); });
    CHECK(frame.ExecuteCommand("menuUnfoldAll"));
    waitForUI([&] { return display.HasColour(2, attr(aeComment)); });
    CHECK(frame.ExecuteCommand("menuOtherView"));
    const auto original = attr(aeNumber);
    CHECK(frame.ExecuteCommand("menuHighContrast"));
    CHECK(MadSyntax::HighContrast() && frame.m_Config->ReadBool("/MadEdit/HighContrast", false));
    CHECK(attr(aeText) == *wxWHITE && attr(aeNumber) != original);
    waitForUI([&] { return display.HasColour(0, attr(aeNumber)); });
    CHECK(!display.HasColour(0, original));
    CHECK(frame.ExecuteCommand("menuHighContrast") && attr(aeNumber) == original);
    edit.SetCaretPosition(0);
    edit.ProcessCommand('/');
    edit.ProcessCommand('/');
    waitForUI([&] { return display.HasColour(0, attr(aeComment)) && !display.HasColour(0, original); });
    for (int i = 0; edit.IsModified() && i < 2; ++i) edit.Undo();
    CHECK(!edit.IsModified());
    waitForUI([&] { return display.HasColour(0, original); });
    CHECK(frame.ExecuteCommand("menuHexMode"));
    waitForUI([&] { return !pane.IsShown() && !display.CachedRows(); });
    CHECK(frame.ExecuteCommand("menuTextMode"));
    waitForUI([&] { return pane.IsShown() && display.CachedRows(); });
    const long limit = frame.m_Config->ReadLong("/MadEdit/MaxTextFileSize", 10000000);
    frame.m_Config->Write("/MadEdit/MaxTextFileSize", long(edit.GetFileSize()));
    frame.ApplyPerformance(frame.Performance());
    CHECK(pane.IsShown() && !display.CachedRows());
    frame.m_Config->Write("/MadEdit/MaxTextFileSize", limit);
    frame.ApplyPerformance(frame.Performance());
    waitForUI([&] { return display.CachedRows() > 0; });
    CHECK(frame.ExecuteCommand("menuMinimap") && !display.CachedRows());
    CHECK(frame.ExecuteCommand("menuMinimap"));
    waitForUI([&] { return display.CachedRows() > 0; });
    frame.ApplyPerformance(previous);
    CHECK(pane.IsShown() && !display.CachedRows());
    CHECK(frame.ExecuteCommand("menuMinimap") && frame.ExecuteCommand("menuCloseAll"));
}

static void testDarkTheme()
{
    auto *frame = g_MainFrame;
    auto path = wxGetCwd() + "/theme.cpp";
    writeSample(path, "int number = 2; // comment\n");
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    CHECK(frame->ExecuteCommand("menuSplitView"));
    auto *syntax = edit->GetSyntax();
    auto original = *syntax->GetAttributes(aeText);
    wxColour paper("#FEF5DA");
    syntax->GetAttributes(aeText)->bgcolor = paper;
    auto *tree = frame->FindWindow("WorkspaceTree");
    CHECK(tree && !MadSyntax::DarkTheme());
    auto version = edit->Document().Version();
    CHECK(frame->ExecuteCommand("menuDarkTheme"));
    CHECK(frame->m_Config->ReadBool("/MadEdit/DarkTheme", false) && MadSyntax::DarkTheme());
    CHECK(edit->IsSplit() && tree->GetBackgroundColour().GetLuminance() < 0.2);
    CHECK(tree->GetForegroundColour().GetLuminance() > 0.6);
    CHECK(syntax->GetAttributes(aeText)->bgcolor == paper);
    auto dark = syntax->DisplayAttributes(aeText)->bgcolor;
    CHECK(dark.GetLuminance() < 0.2);
    for (auto attr : {aeText, aeNumber, aeString, aeComment, aeLineNumber, aeDirective})
        CHECK(syntax->DisplayAttributes(attr)->color.GetLuminance() > 0.25);
    MadSyntaxTest::checkPrinting(syntax, paper);
    CHECK(frame->ExecuteCommand("menuHighContrast"));
    CHECK(MadSyntax::HighContrast() && tree->GetBackgroundColour() == *wxBLACK);
    CHECK(syntax->DisplayAttributes(aeText)->bgcolor == *wxBLACK);
    CHECK(syntax->GetAttributes(aeText)->bgcolor == paper);
    MadSyntaxTest::checkPrinting(syntax, paper);
    CHECK(frame->ExecuteCommand("menuHighContrast") && !MadSyntax::HighContrast());
    CHECK(syntax->DisplayAttributes(aeText)->bgcolor == dark);
    testQuickPanel();
    frame->OpenFile("", false);
    CHECK(g_ActiveMadEdit->GetSyntax()->DisplayAttributes(aeText)->bgcolor == dark);
    CHECK(frame->ExecuteCommand("menuHexMode"));
    wxTheApp->Yield(true);
    CHECK(frame->ExecuteCommand("menuTextMode") && frame->ExecuteCommand("menuDarkTheme"));
    CHECK(!frame->m_Config->ReadBool("/MadEdit/DarkTheme", true) && !MadSyntax::DarkTheme());
    CHECK(syntax->DisplayAttributes(aeText)->bgcolor == paper);
    CHECK(edit->IsSplit() && !edit->IsModified() && edit->Document().Version() == version);
    *syntax->GetAttributes(aeText) = original;
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testFullScreen()
{
    auto *frame = g_MainFrame;
    CHECK(lookup("menuFullScreen").keys[0] == "F11");
    CHECK(!frame->IsFullScreen());
    auto path = wxGetCwd() + "/screen.txt";
    writeSample(path, "one\ntwo\n");
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    bool side = frame->m_AuiManager.GetPane("workspace").IsShown();
    wxTheApp->Yield(true);
    auto size = frame->GetSize();
    CHECK(frame->ExecuteCommand("menuFullScreen") && frame->IsFullScreen());
    wxTheApp->Yield(true);
    CHECK(frame->GetMenuBar()->IsShown() && frame->GetToolBar()->IsShown());
    CHECK(frame->GetStatusBar()->IsShown() && frame->m_AuiManager.GetPane("workspace").IsShown() == side);
    CHECK(frame->ExecuteCommand("menuFind") && g_SearchDialog->IsShown());
    wxTheApp->Yield(true);
    sendKey(edit, WXK_ESCAPE);
    wxTheApp->Yield(true);
    CHECK(!g_SearchDialog->IsShown() && frame->IsFullScreen());
    CHECK(edit->SetSelections({{{{0, 1}, false}, {{4, 5}, false}}, 1}));
    CHECK(edit->MultipleSelections());
    sendKey(edit, WXK_ESCAPE);
    CHECK(!edit->MultipleSelections());
    CHECK(frame->IsFullScreen());
    sendKey(edit, WXK_ESCAPE);
    CHECK(!frame->IsFullScreen() && !edit->IsModified());
    waitForUI([&] { return frame->GetSize() == size; });
    CHECK(frame->ExecuteCommand("menuCloseAll"));
    CHECK(frame->ExecuteCommand("menuFullScreen") && frame->IsFullScreen());
    CHECK(frame->ExecuteCommand("menuFullScreen") && !frame->IsFullScreen());
}

static void testFocusMode()
{
    auto *frame = g_MainFrame;
    auto *book = wxDynamicCast(frame->FindWindow(MadEditFrame::ID_NOTEBOOK), wxAuiNotebook);
    auto &manager = frame->m_AuiManager;
    auto sidebar = [&] { return manager.GetPane("workspace").IsShown(); };
    auto results = [&] { return manager.GetPane(frame->m_InfoNotebook).IsShown(); };
    auto minimap = [&] { return manager.GetPane("minimap").IsShown(); };
    CHECK(!lookup("menuFocusMode").enabled && lookup("menuFocusMode").keys[0] == "Shift-F11");
    auto path = wxGetCwd() + "/focus.txt";
    writeSample(path, "first\nsecond\nthird\n");
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    auto version = edit->Document().Version();
    auto height = book->GetTabCtrlHeight();
    bool hadSide = sidebar(), hadResults = results();
    manager.GetPane("workspace").Show();
    manager.GetPane(frame->m_InfoNotebook).Show();
    CHECK(frame->ExecuteCommand("menuMinimap"));
    waitForUI([&] { return sidebar() && results() && minimap(); });
    edit->SetCaretPosition(5, 0, 5);
    auto enter = [&] {
        CHECK(frame->ExecuteCommand("menuFocusMode"));
        wxTheApp->Yield(true);
        CHECK(frame->IsFullScreen() && frame->InFocusMode());
        CHECK(!frame->GetMenuBar()->IsShown() && !frame->GetToolBar()->IsShown());
        CHECK(!frame->GetStatusBar()->IsShown() && book->GetTabCtrlHeight() == 0);
        CHECK(!sidebar() && !results() && !minimap());
        CHECK(!lookup("menuMinimap").enabled && !lookup("menuSideBar").enabled);
        CHECK(frame->m_Config->ReadBool("/MadEdit/Minimap", false));
    };
    enter();
    CHECK(edit->GetSelectionBeginPos() == 0 && edit->GetSelectionEndPos() == 5);
    CHECK(frame->ExecuteCommand("menuSplitView") && frame->ExecuteCommand("menuOtherView"));
    CHECK(frame->ExecuteCommand("menuFocusMode"));
    CHECK(!frame->InFocusMode() && !frame->IsFullScreen() && edit->IsSplit());
    CHECK(frame->GetMenuBar()->IsShown() && frame->GetToolBar()->IsShown() && frame->GetStatusBar()->IsShown());
    CHECK(sidebar() && results() && minimap() && book->GetTabCtrlHeight() == height);
    CHECK(frame->ExecuteCommand("menuSingleView"));
    manager.GetPane("workspace").Hide();
    manager.GetPane(frame->m_InfoNotebook).Hide();
    manager.Update();
    CHECK(frame->ExecuteCommand("menuFullScreen"));
    enter();
    frame->OpenFile("", false);
    CHECK(frame->InFocusMode() && frame->OpenedFileCount() == 2);
    wxTheApp->Yield(true);
    CHECK(frame->IsFullScreen());
    CHECK(frame->ExecuteCommand("menuFind") && g_SearchDialog->IsShown());
    wxTheApp->Yield(true);
    sendKey(g_ActiveMadEdit, WXK_ESCAPE);
    CHECK(frame->InFocusMode() && !g_SearchDialog->IsShown());
    CHECK(!g_ActiveMadEdit->MultipleSelections());
    CHECK(wxGetTopLevelParent(g_ActiveMadEdit) == frame);
    sendKey(g_ActiveMadEdit, WXK_ESCAPE);
    CHECK(!frame->InFocusMode());
    CHECK(frame->IsFullScreen());
    CHECK(!sidebar() && !results() && minimap());
    CHECK(frame->ExecuteCommand("menuFullScreen") && !frame->IsFullScreen());
    CHECK(frame->ExecuteCommand("menuMinimap") && !minimap());
    CHECK(edit->Document().Version() == version && !edit->IsModified());
    CHECK(frame->ExecuteCommand("menuFocusMode"));
    CHECK(frame->ExecuteCommand("menuCloseAll") && frame->InFocusMode());
    CHECK(frame->ExecuteCommand("menuFocusMode") && !frame->IsFullScreen());
    CHECK(!minimap());
    manager.GetPane("workspace").Show(hadSide);
    manager.GetPane(frame->m_InfoNotebook).Show(hadResults);
    manager.Update();
}

static void testPerformanceLifecycle()
{
    auto *frame = g_MainFrame;
    auto options = frame->Performance();
    options.Select(MadPerformanceMode::Light);
    frame->ApplyPerformance(options);
    auto &index = frame->SymbolIndex();
    auto &workspace = frame->Workspace();
    auto *changes = frame->Changes();
    const auto root = wxGetCwd() + "/manual";
    const auto path = root + "/manual.cpp";
    CHECK(wxMkdir(root));
    writeSample(path, "void manual() {}\n");
    frame->OpenFolder(root);
    waitFolder();
    CHECK(workspace.Paths().size() == 1 && !frame->Watching() && !changes->Active());
    CHECK(!index.Pending() && index.Lookup(*frame, nullptr).empty());
    frame->OpenFile(path, true);
    auto *editor = g_ActiveMadEdit;
    CHECK(!changes->Active());
    {
        MadGotoSource request(*frame, MadGotoSource::Mode::Project);
        request.Query("manual");
        CHECK(request.Pending());
        waitIndex();
        CHECK(request.Query("manual").items.size() == 1);
    }
    wxTheApp->ProcessPendingEvents();
    CHECK(!index.Pending() && index.Lookup(*frame, nullptr).empty());
    for (int i = 0; i < 3; ++i)
    {
        frame->ToggleFeature(MadFeature::BackgroundIndex);
        CHECK(index.Pending() && !frame->Watching());
        frame->ToggleFeature(MadFeature::BackgroundIndex);
        CHECK(!index.Pending() && index.Status().empty());
        CHECK(frame->ExecuteCommand("menuWatchWorkspace") && frame->Watching());
        CHECK(frame->ExecuteCommand("menuWatchWorkspace") && !frame->Watching());
    }
    frame->ToggleFeature(MadFeature::BackgroundIndex);
    waitForUI([&] { return !index.Pending(); });
    CHECK(index.Lookup(*frame, nullptr, "manual").size() == 1);
    frame->ToggleFeature(MadFeature::BackgroundIndex);
    CHECK(!index.Pending() && index.Lookup(*frame, nullptr).empty());
    CHECK(frame->ExecuteCommand("menuIncrementalDiff"));
    CHECK(changes->Active());
    editor->ProcessCommand('x');
    waitForUI([&] { return !editor->DiffMarks().empty(); });
    CHECK(frame->ExecuteCommand("menuHexMode"));
    CHECK(!changes->Active() && editor->DiffMarks().empty());
    CHECK(frame->Performance().Selected(MadFeature::IncrementalDiff));
    CHECK(frame->ExecuteCommand("menuTextMode"));
    waitForUI([&] { return !editor->DiffMarks().empty(); });
    const auto limit = frame->m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000);
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", long(editor->GetFileSize()));
    frame->ApplyPerformance(frame->Performance());
    CHECK(!changes->Active() && editor->DiffMarks().empty());
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", limit);
    frame->ApplyPerformance(frame->Performance());
    CHECK(changes->Active());
    frame->ApplyPerformance(options);
    editor->Undo();
    wxTheApp->ProcessPendingEvents();
    CHECK(!changes->Active() && !index.Pending() && !frame->Watching());
    CHECK(!lookup("menuRefreshGit").enabled && editor->DiffMarks().empty());
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

// Require an explicit response and verify the actual native dialog flags.
struct ConfirmHook : wxModalDialogHook
{
    wxString message;
    int count = 0;
    bool accept = false;
    int Enter(wxDialog *dialog) override
    {
        auto *prompt = dynamic_cast<wxMessageDialog *>(dialog);
        if (!prompt || prompt->GetCaption() != "Confirm changes") return wxID_NONE;
        CHECK(prompt->GetMessageDialogStyle() & wxCANCEL_DEFAULT);
        CHECK(prompt->GetMessageDialogStyle() & wxCANCEL);
        message = prompt->GetMessage();
        ++count;
        return accept ? wxID_OK : wxID_CANCEL;
    }
};

// Run the actual dialog event loop. Returning Cancel from a modal hook
// would bypass user dismissal events entirely.
struct SettingsCloseHook : wxModalDialogHook
{
    int prompts = 0;
    int answer = wxID_CANCEL;
    bool nested = false;
    std::function<void(wxDialog *)> run;
    int Enter(wxDialog *dialog) override
    {
        if (auto *prompt = dynamic_cast<wxMessageDialog *>(dialog))
        {
            if (prompt->GetCaption() != "Unsaved settings") return wxID_NONE;
            CHECK(prompt->GetMessageDialogStyle() & wxCANCEL_DEFAULT);
            CHECK(prompt->GetMessageDialogStyle() & wxYES_NO);
            CHECK(prompt->GetMessage().Contains("in Options") == nested);
            ++prompts;
            return answer;
        }
        CHECK(run);
        dialog->CallAfter([this, dialog] { run(dialog); });
        return wxID_NONE;
    }
};

static void pressDialogButton(wxDialog *dialog, int id)
{
    auto *button = dialog->FindWindow(id);
    CHECK(button && button->IsEnabled());
    wxCommandEvent click(wxEVT_BUTTON, id);
    click.SetEventObject(button);
    button->ProcessWindowEvent(click);
}

static void clickSetting(wxWindow *dialog, const wxString &name)
{
    auto *button = dialog->FindWindow(name);
    CHECK(button && button->IsEnabled());
    wxCommandEvent click(wxEVT_BUTTON, button->GetId());
    button->ProcessWindowEvent(click);
}

static void chooseSetting(wxWindow *dialog, const wxString &name, int index)
{
    auto *choice = wxDynamicCast(dialog->FindWindow(name), wxChoice);
    CHECK(choice && choice->IsEnabled());
    choice->SetSelection(index);
    wxCommandEvent change(wxEVT_CHOICE, choice->GetId());
    choice->ProcessWindowEvent(change);
}

static void testSchemeReview()
{
    auto &frame = *g_MainFrame;
    CHECK(frame.ExecuteCommand("menuNew"));
    SettingsCloseHook hook;
    hook.answer = wxID_NO;
    hook.run = [](wxDialog *dialog) {
        auto *colors = dynamic_cast<MadHighlightingDialog *>(dialog);
        CHECK(colors);
        wxActivateEvent activate(wxEVT_ACTIVATE, true);
        colors->MadHighlightingDialogActivate(activate);
        const wxString name = "ReviewScheme";
        colors->WxComboBoxScheme->SetValue(name);
        ConfirmHook confirm;
        confirm.Register();
        wxCommandEvent event;
        colors->WxButtonSaveClick(event);
        bool builtIn;
        const auto path = MadSyntax::GetSchemeFileByName(name, nullptr, builtIn);
        CHECK(confirm.count == 0 && !builtIn && wxFileExists(path));
        const auto bytes = diskBytes(path);
        colors->WxButtonLoadClick(event);
        CHECK(confirm.count == 1 && confirm.message.Contains(name));
        colors->WxButtonSaveClick(event);
        CHECK(confirm.count == 2 && confirm.message.Contains("Overwrite") && diskBytes(path) == bytes);
        colors->WxButtonDeleteClick(event);
        CHECK(confirm.count == 3 && confirm.message.Contains("delete") && diskBytes(path) == bytes);
        confirm.accept = true;
        colors->WxButtonSaveClick(event);
        CHECK(confirm.count == 4 && wxFileExists(path));
        colors->WxButtonDeleteClick(event);
        CHECK(confirm.count == 5 && !wxFileExists(path));
        CHECK(MadSyntax::GetSchemeFileByName(name, nullptr, builtIn).empty());
        dialog->Close();
    };
    hook.Register();
    CHECK(frame.ExecuteCommand("menuHighlighting") && hook.prompts == 0);

    auto *preview = g_ActiveMadEdit->GetSyntax()->GetAttributes(aeText);
    const auto original = preview->style;
    bool revert = true;
    hook.run = [&](wxDialog *dialog) {
        auto *colors = dynamic_cast<MadHighlightingDialog *>(dialog);
        CHECK(colors);
        wxActivateEvent activate(wxEVT_ACTIVATE, true);
        colors->MadHighlightingDialogActivate(activate);
        auto *syntax = colors->GetSyntax(g_ActiveMadEdit->GetSyntaxTitle());
        auto *attr = syntax->GetAttributes(aeText);
        CHECK(attr->style == original);
        attr->style ^= fsItalic;
        colors->SetToModifiedSyntax(syntax);
        CHECK(preview->style != original);
        if (revert)
        {
            attr->style = original;
            colors->SetToModifiedSyntax(syntax);
        }
        // Browsing a second syntax must not hide the first draft.
        colors->GetSyntax("Python");
        pressDialogButton(dialog, wxID_CANCEL);
    };
    CHECK(frame.ExecuteCommand("menuHighlighting") && hook.prompts == 0 && preview->style == original);
    revert = false;
    CHECK(frame.ExecuteCommand("menuHighlighting") && hook.prompts == 1 && preview->style == original);
    hook.Unregister();
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void checkDefinitionReview(const wxString &command, const wxString &field, const wxString &key)
{
    auto &frame = *g_MainFrame;
    const auto before = frame.m_Config->Read(key, wxString());
    SettingsCloseHook hook;
    hook.answer = wxID_NO;
    hook.run = [&](wxDialog *dialog) {
        auto *input = wxDynamicCast(dialog->FindWindow(field), wxTextCtrl);
        CHECK(input && !input->GetValue().empty());
        const auto original = input->GetValue();
        input->Clear();
        input->ChangeValue(original);
        dialog->Close();
    };
    hook.Register();
    CHECK(!before.empty() && frame.ExecuteCommand(command));
    CHECK(hook.prompts == 0);

    ConfirmHook review;
    review.Register();
    int visits = 0;
    hook.run = [&](wxDialog *dialog) {
        auto *input = wxDynamicCast(dialog->FindWindow(field), wxTextCtrl);
        CHECK(input && ++visits <= 2);
        if (visits == 1)
        {
            input->Clear();
            hook.answer = wxID_YES;
        }
        else
        {
            CHECK(input->GetValue().empty());
            hook.answer = wxID_NO;
        }
        pressDialogButton(dialog, wxID_CANCEL);
    };
    CHECK(frame.ExecuteCommand(command));
    CHECK(review.count == 1 && review.message.Contains("Remove all") && visits == 2);
    CHECK(hook.prompts == 2 && frame.m_Config->Read(key, wxString()) == before);
}

static void testPerformanceOptions()
{
    using Mode = MadPerformanceMode;
    using F = MadFeature;
    struct Options : wxModalDialogHook
    {
        int step = 0;
        int Enter(wxDialog *dialog) override
        {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            CHECK(options);
            auto *book = options->WxNotebook1;
            options->OpenTopic("PerformanceMode");
            CHECK(book->GetPageText(book->GetSelection()) == "Performance");
            auto *page = dynamic_cast<wxScrolledWindow *>(book->GetCurrentPage());
            CHECK(page && page->HasFlag(wxTAB_TRAVERSAL));
            auto *mode = wxDynamicCast(page->FindWindow("PerformanceMode"), wxChoice);
            CHECK(mode && mode->GetCount() == 4 && mode->AcceptsFocusFromKeyboard());
            auto *level = wxDynamicCast(page->FindWindow("SyntaxHighlighting"), wxChoice);
            CHECK(level && level->AcceptsFocusFromKeyboard());
            auto *language = wxDynamicCast(page->FindWindow("HighlightingLanguage"), wxChoice);
            auto *overrideLevel = wxDynamicCast(page->FindWindow("LanguageHighlighting"), wxChoice);
            CHECK(language && overrideLevel && language->SetStringSelection("TSX"));
            wxCommandEvent browse(wxEVT_CHOICE, language->GetId());
            language->ProcessWindowEvent(browse);
            CHECK(!options->HasUnsavedChanges());
            CHECK(overrideLevel->GetSelection() == (step == 2 ? int(MadHighlightLevel::Full) + 1 : 0));
            overrideLevel->SetSelection(step == 2 ? 0 : int(MadHighlightLevel::Full) + 1);
            wxCommandEvent update(wxEVT_CHOICE, overrideLevel->GetId());
            overrideLevel->ProcessWindowEvent(update);
            CHECK(options->HasUnsavedChanges());
            auto box = [&](F feature) {
                const auto name = wxString(MadPerformance::Key(feature)).AfterLast('/');
                auto *check = wxDynamicCast(page->FindWindow(name), wxCheckBox);
                CHECK(check && check->AcceptsFocusFromKeyboard());
                return check;
            };
            auto select = [&](Mode value) {
                mode->SetSelection(int(value));
                wxCommandEvent change(wxEVT_CHOICE, mode->GetId());
                mode->ProcessWindowEvent(change);
            };
            if (++step == 3)
            {
                CHECK(mode->GetSelection() == int(Mode::Custom));
                CHECK(box(F::WatchWorkspace)->GetValue() && box(F::GitStatus)->GetValue());
                CHECK(box(F::PythonPlugins)->GetValue());
                ConfirmHook prompt;
                prompt.Register();
                select(Mode::Light);
                CHECK(prompt.count == 1 && mode->GetSelection() == int(Mode::Custom));
                CHECK(box(F::PythonPlugins)->IsChecked());
                prompt.accept = true;
                select(Mode::Light);
                CHECK(prompt.count == 2 && mode->GetSelection() == int(Mode::Light));
                return wxID_OK;
            }
            CHECK(mode->GetSelection() == int(Mode::Light));
            for (int i = 0; i < int(F::Count); ++i) CHECK(!box(F(i))->GetValue());
            CHECK(level->GetSelection() == int(MadHighlightLevel::Basic));
            select(Mode::Developer);
            CHECK(level->GetSelection() == int(MadHighlightLevel::Full));
            CHECK(box(F::GitStatus)->GetValue() && !box(F::PythonPlugins)->GetValue());
            select(Mode::Standard);
            CHECK(box(F::WatchWorkspace)->GetValue() && box(F::BackgroundIndex)->GetValue());
            CHECK(!box(F::GitStatus)->GetValue());
            level->SetSelection(int(MadHighlightLevel::Basic));
            wxCommandEvent change(wxEVT_CHOICE, level->GetId());
            level->ProcessWindowEvent(change);
            CHECK(mode->GetSelection() == int(Mode::Custom));
            auto *python = box(F::PythonPlugins);
            python->SetValue(true);
            wxCommandEvent checked(wxEVT_CHECKBOX, python->GetId());
            python->ProcessWindowEvent(checked);
            CHECK(mode->GetSelection() == int(Mode::Custom));
            page->SetClientSize(page->FromDIP(wxSize(300, 160)));
            page->FitInside();
            CHECK(page->GetVirtualSize().y > page->GetClientSize().y);
            return step == 1 ? wxID_CANCEL : wxID_OK;
        }
    } hook;
    hook.Register();
    auto *frame = g_MainFrame;
    CHECK(frame->ExecuteCommand("menuOptions") && !frame->Watching());
    CHECK(MadPerformance::Load(*frame->m_Config).Selection() == Mode::Light);
    CHECK(frame->ExecuteCommand("menuOptions") && frame->Watching());
    CHECK(frame->Performance().Highlighting() == MadHighlightLevel::Basic);
    CHECK(frame->Performance().Selected(F::PythonPlugins) && !frame->Performance().Enabled(F::PythonPlugins));
    CHECK(frame->ExecuteCommand("menuGitStatus"));
    CHECK(MadPerformance::Load(*frame->m_Config).Enabled(F::GitStatus));
    CHECK(frame->ExecuteCommand("menuOptions") && !frame->Watching());
    CHECK(!frame->Changes()->Active() && !frame->SymbolIndex().Pending());
    hook.Unregister();
    CHECK(hook.step == 3);
}

static void testProjects()
{
    auto *frame = g_MainFrame;
    const auto base = wxGetCwd() + "/projects";
    const auto project = base + "/team.mad-project";
    const auto source = base + L"/原始碼";
    const auto file = source + "/same.cpp";
    CHECK(wxMkdir(base) && wxMkdir(source) && wxMkdir(base + "/copy"));
    writeSample(file, "void first() {}");
    writeSample(source + "/skip.log");
    writeSample(project, L"[Folders]\nmissing=absent\ncode=./原始碼\n[Project]\nExclude=*.log\n"
                         L"[Build]\nCommand=never-run\n[Unknown]\nFuture=42\n");
    const auto data = diskBytes(project);
    frame->OpenFile("", false);
    auto *draft = g_ActiveMadEdit;
    draft->SetText("private draft");
    CHECK(frame->OpenProject(project));
    waitFolder();
    CHECK(frame->Workspace().Paths().size() == 1 && frame->Project().roots.size() == 2);
    CHECK(frame->Project().roots[1].path == source && frame->Project().exclude == "*.log");
    CHECK(g_ActiveMadEdit == draft && draft->IsModified());
    CHECK(lookup("menuSaveProjectAs").enabled && lookup("menuAddProjectFolder").enabled);
    auto copy = frame->Project();
    CHECK(!copy.Add(source));
    CHECK(copy.Add(base + "/copy"));
    const auto saved = base + "/copy/new.mad-project";
    CHECK(copy.SaveAs(saved));
    auto content = diskBytes(saved);
    CHECK(content.find("Future=42") != std::string::npos && content.find("Command=never-run") != std::string::npos);
    CHECK(content.find("private draft") == std::string::npos && content.find(base.utf8_string()) == std::string::npos);
    MadProject read;
    CHECK(read.Load(saved) && read.roots.size() == 3 && read.roots[1].path == source);
    CHECK(read.roots[2].path == base + "/copy");
    frame->OpenFile(file, true);
    auto *original = g_ActiveMadEdit;
    CHECK(frame->ExecuteCommand("menuRefreshFolder") && frame->Project().file == project);
    waitFolder();
    frame->OpenFolder(source);
    waitFolder();
    CHECK(frame->Project().file.empty() && frame->Workspace().Paths().size() == 2);
    frame->OpenFile("", false);
    CHECK(frame->OpenProject(project));
    waitFolder();
    CHECK(g_ActiveMadEdit == original && draft->IsModified() && diskBytes(project) == data);
    const auto invalid = base + "/bad.mad-project";
    for (auto text : {"[Build]\nCommand=unknown", "[Folders]\nonly=absent",
                      "[Folders]\nx=.\nx=other", "[Folders]\nx=.\ny=./", "[Folders]\n../x=."})
    {
        writeSample(invalid, text);
        CHECK(!frame->OpenProject(invalid) && frame->Project().file == project);
    }
    draft->Undo();
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testMultipleRoots()
{
    auto *frame = g_MainFrame;
    const auto base = wxGetCwd() + "/multi";
    const auto project = base + "/multi.mad-project";
    const auto left = base + "/a", nested = left + "/sub", right = base + "/b";
    CHECK(wxMkdir(base) && wxMkdir(left) && wxMkdir(nested) && wxMkdir(right));
    writeSample(left + "/same.cpp", "void left() {}");
    writeSample(nested + "/same.cpp", "void nested() {}");
    writeSample(right + "/same.cpp", "void right() {}");
    writeSample(right + "/skip.tmp");
    writeSample(project, "[Folders]\nfirst=a\nsecond=b\ninside=a/sub\nlate=late\n[Project]\nExclude=*.tmp");
    auto &workspace = frame->Workspace();
    auto &index = frame->SymbolIndex();
    auto options = frame->Performance();
    options.Select(MadPerformanceMode::Standard);
    frame->ApplyPerformance(options);
    CHECK(frame->OpenProject(project));
    waitIndex();
    CHECK(frame->Watching() && workspace.Identity() == project);
    CHECK(workspace.Paths() == std::vector<wxString>({"first/same.cpp", "inside/same.cpp", "second/same.cpp"}));
    CHECK(workspace.Missing() == std::vector<wxString>({"late"}));
    for (const auto &key : workspace.Paths()) CHECK(workspace.Relative(workspace.Absolute(key)) == key);
    CHECK(workspace.Absolute("inside/same.cpp") == nested + "/same.cpp");
    CHECK(workspace.Relative(left + "bc/same.cpp").empty());
    auto find = [&](const std::string &symbol) { return index.Lookup(*frame, nullptr, symbol); };
    CHECK(find("left").size() == 1 && find("right").size() == 1 && find("nested").size() == 1);
    auto stable = find("left").front().file;
    frame->OpenFile("", false);
    {
        MadGotoSource source(*frame);
        auto result = source.Query("inside@nested");
        CHECK(result.items.size() == 1);
        source.Preview(result.items[0].id);
        CHECK(g_ActiveMadEdit->GetFileName() == nested + "/same.cpp");
        source.Cancel();
    }
    wxTheApp->ProcessPendingEvents();
    auto *tree = wxDynamicCast(frame->SideBar()->FindWindow("WorkspaceTree"), wxTreeCtrl);
    CHECK(tree && child(tree, tree->GetRootItem(), "late (unavailable)").IsOk());
    auto second = child(tree, tree->GetRootItem(), "second");
    CHECK(second.IsOk());
    tree->Expand(second);
    CHECK(child(tree, second, "same.cpp").IsOk());
    CHECK(wxMkdir(base + "/late"));
    writeSample(base + "/late/new.cpp", "void later() {}");
    writeSample(right + "/same.cpp", "void replacement() {}");
    CHECK(wxRemoveFile(nested + "/same.cpp"));
    auto version = workspace.Version();
    MadTaskQueue queue;
    workspace.Poll(queue);
    waitForUI([&] { return workspace.Version() != version && !index.Pending(); });
    CHECK(workspace.Missing().empty() && find("nested").empty() && find("right").empty());
    CHECK(find("left").front().file == stable && find("later").size() == 1 && find("replacement").size() == 1);
    CHECK(workspace.UnchangedSince("first/same.cpp", version) && !workspace.UnchangedSince("second/same.cpp", version));
    frame->ToggleFeature(MadFeature::WatchWorkspace);
    CHECK(!frame->Watching());
    frame->OpenFile(right + "/same.cpp", true);
    frame->SideBar()->Reveal(right + "/same.cpp");
    CHECK(frame->SideBar()->SelectedFiles() == std::vector<wxString>({right + "/same.cpp"}));
    g_ActiveMadEdit->SetText("void edited() {}");
    CHECK(frame->ExecuteCommand("menuSave"));
    waitIndex();
    CHECK(find("edited").size() == 1 && find("replacement").empty());
    CHECK(frame->ExecuteCommand("menuCloseAll"));
    const auto git = wxGetCwd() + "/git-project";
    if (wxDirExists(git))
    {
        writeSample(project, "[Folders]\nfirst=a\nrepo=../git-project\nnested=../git-project/nested");
        CHECK(frame->OpenProject(project));
        waitIndex();
        frame->ToggleFeature(MadFeature::GitStatus);
        waitForUI([&] {
            auto repo = child(tree, tree->GetRootItem(), "repo");
            if (!repo.IsOk()) return false;
            tree->Expand(repo);
            auto item = child(tree, repo, "versions.txt");
            return item.IsOk() && tree->GetItemImage(item) == 1;
        });
        auto sub = child(tree, tree->GetRootItem(), "nested");
        tree->Expand(sub);
        CHECK(tree->GetItemImage(child(tree, sub, "deleted.txt")) == 2);
    }
    workspace.Poll(queue);
    frame->OpenFolder(right);
    waitIndex();
    CHECK(workspace.Identity() == right && find("left").empty() && find("edited").size() == 1);
    options.Select(MadPerformanceMode::Light);
    frame->ApplyPerformance(options);
}

static void testWorkspaceSearch()
{
    auto *frame = g_MainFrame;
    const auto base = wxGetCwd() + "/workspace-search";
    auto project = base + "/search.mad-project";
    const auto a = base + "/a/one.txt", b = base + "/b/one.txt";
    CHECK(wxMkdir(base) && wxMkdir(base + "/a") && wxMkdir(base + "/b"));
    CHECK(wxMkdir(base + "/a/generated") && wxMkdir(base + "/a/excluded"));
    writeSample(project, "[Folders]\nleft=a\nright=b\n[Project]\nExclude=generated;*.bak\n");
    writeSample(a, "saved");
    writeSample(b, L"\ufeff目標 needle\n");
    writeSample(base + "/a/generated/ignored.txt", "needle");
    writeSample(base + "/a/excluded/ignored.txt", "needle");
    writeSample(base + "/b/ignored.bak", "needle");
    writeSample(base + "/b/big.txt", wxString('x', 20000) + "needle");
    writeSample(base + "/b/split.dat", wxString('x', 16383) + "needle");
    wxFile legacy(base + "/b/legacy.big5", wxFile::write);
    CHECK(legacy.Write(L"繁體中文目標", wxCSConv("BIG5")) && legacy.Close());
    CHECK(frame->OpenProject(project));
    waitFolder();
    frame->OpenFile(a, true);
    auto *editor = g_ActiveMadEdit;
    editor->SetText("unsaved needle needle");
    CHECK(frame->ExecuteCommand("menuFindInFiles"));
    wxTheApp->Yield(true);
    auto *dialog = g_FindInFilesDialog;
    auto *tree = frame->m_FindInFilesResults;
    CHECK(dialog && dialog->WxRadioButtonWorkspace->IsEnabled());
    dialog->WxRadioButtonWorkspace->SetValue(true);
    dialog->UpdateSource();
    CHECK(!dialog->WxCheckBoxEnableReplace->IsEnabled() && !dialog->WxComboBoxDir->IsEnabled());
    dialog->WxCheckBoxFindHex->SetValue(false);
    dialog->WxCheckBoxListFirstOnly->SetValue(false);
    dialog->WxCheckBoxRegex->SetValue(false);
    dialog->WxComboBoxFilter->SetValue("*.txt");
    dialog->WxComboBoxExclude->SetValue("excluded");
    dialog->m_FindText->SetText("needle");
    auto go = [](size_t, size_t) { return true; };
    auto group = [&](const wxString &key) { return child(tree, tree->GetRootItem(), key); };
    auto result = [&](const wxString &key) {
        wxTreeItemIdValue cookie;
        auto item = tree->GetFirstChild(group(key), cookie);
        CHECK(item.IsOk());
        return item;
    };
    const auto old = frame->m_Config->ReadLong("/MadEdit/MaxSizeToLoad", 20000000);
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", 20000L);
    frame->ApplyPerformance(frame->Performance());
    dialog->FindReplaceInFiles(false);
    CHECK(tree->GetChildrenCount(tree->GetRootItem(), false) == 2);
    CHECK(dialog->WxRadioButtonWorkspace->GetValue());
    dialog->FindReplaceInFiles(true);
    CHECK(diskBytes(a) == "saved" && editor->IsModified());
    CHECK(dialog->SearchWorkspace(go).StartsWith("3 results. Skipped 1"));
    CHECK(tree->GetChildrenCount(tree->GetRootItem(), false) == 2);
    CHECK(tree->GetChildrenCount(group("left/one.txt"), false) == 2);
    CHECK(frame->GoToFindResult(result("left/one.txt")) && g_ActiveMadEdit == editor);
    CHECK(editor->GetSelectionSize() == 6 && diskBytes(a) == "saved");
    editor->ProcessCommand('x');
    CHECK(!frame->GoToFindResult(result("left/one.txt")));
    editor->Undo();
    writeSample(b, L"\ufeff目標 nooooo\n");
    CHECK(!frame->GoToFindResult(result("right/one.txt")));
    writeSample(b, L"\ufeff目標 needle\n");
    frame->m_Config->Write("/MadEdit/MaxSizeToLoad", old);
    frame->ApplyPerformance(frame->Performance());
    dialog->WxCheckBoxListFirstOnly->SetValue(true);
    CHECK(dialog->SearchWorkspace(go).StartsWith("3 results."));
    CHECK(tree->GetChildrenCount(group("left/one.txt"), false) == 1);
    CHECK(frame->GoToFindResult(result("right/one.txt")));
    CHECK(g_ActiveMadEdit->GetFileName() == b && g_ActiveMadEdit->GetSelectionSize() == 6);
    dialog->WxComboBoxFilter->SetValue("*.big5");
    dialog->WxComboBoxEncoding->SetValue("BIG5");
    dialog->m_FindText->SetText(L"目標");
    CHECK(dialog->SearchWorkspace(go).StartsWith("1 results."));
    CHECK(frame->GoToFindResult(result("right/legacy.big5")));
    CHECK(g_ActiveMadEdit->GetSelectionSize() == 4);
    dialog->WxComboBoxEncoding->SetSelection(0);
    dialog->WxComboBoxFilter->SetValue("*.dat");
    dialog->m_FindText->SetText("6e 65 65 64 6c 65");
    dialog->WxCheckBoxFindHex->SetValue(true);
    CHECK(dialog->SearchWorkspace(go).StartsWith("1 results."));
    dialog->WxCheckBoxFindHex->SetValue(false);
    dialog->WxCheckBoxListFirstOnly->SetValue(false);
    dialog->m_FindText->SetText("x");
    CHECK(dialog->SearchWorkspace(go).Contains("limit"));
    auto count = tree->GetChildrenCount(group("right/split.dat"), false);
    CHECK(count > 0 && count < 10000); // Long previews exhaust the byte budget first.
    wxString lines;
    for (int i = 0; i < 10001; ++i) lines += "x\n";
    writeSample(base + "/b/split.dat", lines);
    CHECK(dialog->SearchWorkspace(go).Contains("limit"));
    CHECK(tree->GetChildrenCount(group("right/split.dat"), false) == 10000);
    dialog->WxCheckBoxRegex->SetValue(true);
    dialog->m_FindText->SetText("[");
    CHECK(dialog->SearchWorkspace(go).Contains("Invalid regular expression"));
    dialog->WxCheckBoxRegex->SetValue(false);
    dialog->m_FindText->SetText("needle");
    int calls = 0;
    CHECK(dialog->SearchWorkspace([&](size_t, size_t) { return ++calls < 3; }).Contains("cancelled"));
    CHECK(tree->GetChildrenCount(tree->GetRootItem(), false) == 0);
    CHECK(dialog->SearchWorkspace([&](size_t, size_t) {
        frame->OpenFolder(base + "/b");
        return true;
    }).Contains("changed"));
    waitFolder();
    dialog->WxRadioButtonDir->SetValue(true);
    dialog->UpdateSource();
    CHECK(dialog->WxComboBoxDir->IsEnabled() && dialog->WxCheckBoxEnableReplace->IsEnabled());
    dialog->WxRadioButtonOpenedFiles->SetValue(true);
    dialog->Show(false);
    editor->Undo();
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testInheritedOptions()
{
    using F = MadSettings;
    auto &frame = *g_MainFrame;
    auto &settings = frame.Settings();
    const auto defaults = F::Layers{}.Resolve();
    for (size_t i = 0; i < F::Count; ++i)
    {
        const auto &field = F::Describe(i);
        long value = -1;
        CHECK(defaults[i].Value() == field.fallback);
        CHECK(F::Parse(wxString::Format("%ld", field.maximum), i, value) && value == field.maximum);
        CHECK(!F::Parse(wxString::Format("%ld", field.maximum + 1), i, value));
    }
    auto draft = settings.Begin(frame, nullptr);
    draft.layers.user = {};
    CHECK(settings.Save(frame, draft));
    CHECK(frame.ExecuteCommand("menuNew"));
    auto *edit = g_ActiveMadEdit;
    CHECK(edit && edit->GetAutoIndent());
    struct Options : wxModalDialogHook
    {
        bool change = false;
        int Enter(wxDialog *dialog) override
        {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            CHECK(options && options->WxCheckBoxAutoIndent->IsChecked());
            if (change) options->WxCheckBoxAutoIndent->SetValue(false);
            return wxID_OK;
        }
    } hook;
    hook.Register();
    CHECK(frame.ExecuteCommand("menuOptions"));
    CHECK(F::ReadUser(*frame.m_Config) == F::Values{});
    hook.change = true;
    CHECK(frame.ExecuteCommand("menuOptions"));
    hook.Unregister();
    F::Values expected;
    expected[F::AutoIndent] = 0;
    CHECK(F::ReadUser(*frame.m_Config) == expected && !edit->GetAutoIndent());
    auto stale = settings.Begin(frame, edit);
    CHECK(frame.ExecuteCommand("menuCloseAll"));
    CHECK(!settings.Save(frame, stale));
    CHECK(settings.Save(frame, draft));
}

static void testUnsavedOptions()
{
    using F = MadSettings;
    auto &frame = *g_MainFrame;
    CHECK(frame.ExecuteCommand("menuNew"));
    auto *editor = g_ActiveMadEdit;
    auto initial = frame.Settings().Begin(frame, editor);
    CHECK(!initial.layers.user[F::AutoIndent] && editor->GetAutoIndent());
    SettingsCloseHook hook;
    hook.Register();
    auto open = [&](std::function<void(MadOptionsDialog *)> run) {
        hook.run = [run](wxDialog *dialog) {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            CHECK(options);
            run(options);
        };
        CHECK(frame.ExecuteCommand("menuOptions"));
    };
    open([&](MadOptionsDialog *options) {
        CHECK(!options->HasUnsavedChanges());
        for (auto *field : {options->WxEditHeaderCenter, options->WxEditFooterRight,
                            options->WxEditDateTime, options->WxEditMaxSizeToLoad})
        {
            const auto old = field->GetValue();
            field->ChangeValue("changed");
            CHECK(options->HasUnsavedChanges());
            field->ChangeValue(old);
        }
        auto *autoIndent = options->WxCheckBoxAutoIndent;
        autoIndent->SetValue(false);
        options->Close();
        CHECK(hook.prompts == 1 && options->IsModal() && !autoIndent->IsChecked());
        autoIndent->SetValue(true);
        auto *width = options->WxEditTabColumns;
        width->ChangeValue("0" + width->GetValue());
        CHECK(!options->HasUnsavedChanges());
        pressDialogButton(options, wxID_CANCEL);
    });
    CHECK(hook.prompts == 1 && frame.Settings().Get(frame, *editor) == initial.layers);
    hook.answer = wxID_NO;
    open([](MadOptionsDialog *options) {
        options->WxEditTabColumns->Clear();
        CHECK(options->HasUnsavedChanges());
        options->Close();
    });
    CHECK(hook.prompts == 2 && frame.Settings().Get(frame, *editor) == initial.layers);
    hook.answer = wxID_YES;
    open([](MadOptionsDialog *options) {
        options->WxCheckBoxAutoIndent->SetValue(false);
        pressDialogButton(options, wxID_CANCEL);
    });
    CHECK(hook.prompts == 3 && !editor->GetAutoIndent());
    CHECK(frame.Settings().Save(frame, initial));

    // Saving from the close prompt still runs the high-risk review. A
    // declined review keeps the same draft and the original snapshot.
    ConfirmHook review;
    review.Register();
    int visits = 0;
    open([&](MadOptionsDialog *options) {
        CHECK(++visits <= 2);
        auto *trim = wxDynamicCast(options->FindWindow("TrimTrailingSpacesOnSave"), wxCheckBox);
        CHECK(trim);
        if (visits == 1)
        {
            trim->SetValue(true);
            options->WxCheckBoxAutoIndent->SetValue(false);
        }
        else
        {
            CHECK(review.count == 1 && trim->IsChecked() && options->HasUnsavedChanges());
            CHECK(frame.Settings().Get(frame, *editor) == initial.layers);
            trim->SetValue(false);
            options->WxCheckBoxAutoIndent->SetValue(true);
            CHECK(!options->HasUnsavedChanges());
        }
        options->Close();
    });
    CHECK(visits == 2 && hook.prompts == 4 && review.count == 1);
    review.Unregister();

    // Pinning the inherited value is an edit even when the resolved
    // checkbox looks the same. The inner Save returns to the outer draft.
    open([&](MadOptionsDialog *options) {
        SettingsCloseHook inner;
        inner.nested = true;
        inner.answer = wxID_YES;
        inner.run = [](wxDialog *dialog) {
            chooseSetting(dialog, "AutoIndent", 2);
            dialog->Close();
        };
        hook.Unregister();
        inner.Register();
        clickSetting(options, "EditingSettings");
        inner.Unregister();
        hook.Register();
        CHECK(inner.prompts == 1 && options->HasUnsavedChanges());
        CHECK(frame.Settings().Get(frame, *editor) == initial.layers);
        pressDialogButton(options, wxID_APPLY);
        CHECK(frame.Settings().Get(frame, *editor).document[F::AutoIndent] == 1);
        CHECK(!options->HasUnsavedChanges());
        options->Close();
    });
    CHECK(hook.prompts == 4);
    hook.Unregister();
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testPreferenceNavigation()
{
    auto &frame = *g_MainFrame;
    CHECK(frame.ExecuteCommand("menuNew"));
    auto *edit = g_ActiveMadEdit;
    struct Hook : wxModalDialogHook
    {
        bool accept = false;
        int Enter(wxDialog *dialog) override
        {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            if (!options)
            {
                CHECK(dialog->GetTitle() == "Editing Settings");
                auto *box = wxDynamicCast(dialog->FindWindow("AutoIndent"), wxChoice);
                CHECK(box && box->GetSelection() == 0);
                box->SetSelection(1);
                wxCommandEvent update(wxEVT_CHOICE, box->GetId());
                box->ProcessWindowEvent(update);
                return wxID_OK;
            }
            auto *book = options->WxNotebook1;
            auto *search = wxDynamicCast(options->FindWindow("SearchSettings"), wxSearchCtrl);
            auto *list = wxDynamicCast(options->FindWindow("SettingsNavigation"), wxListBox);
            CHECK(search && list && list->GetCount() == book->GetPageCount());
            for (const auto &topic : MadOptionsDialog::Topics())
                CHECK(book->FindWindow(topic.key));
            for (const auto &text : {L"auto indent", L"AutoIndent", L"換行", L"行尾空白", L"TrimTrailingSpacesOnSave"})
            {
                search->SetValue(text);
                CHECK(list->GetCount() == 1 && book->GetCurrentPage() == options->WxNoteBookPage2);
            }
            search->SetValue("no matches here");
            CHECK(!list->GetCount());
            options->OpenTopic("MaxTextFileSize");
            CHECK(book->GetPageText(book->GetSelection()) == "Files and encoding");
            options->OpenTopic("AutoIndent");
            CHECK(!options->HasUnsavedChanges());
            auto *button = book->FindWindow("EditingSettings");
            CHECK(button && button->IsEnabled());
            wxCommandEvent click(wxEVT_BUTTON, button->GetId());
            button->ProcessWindowEvent(click);
            auto *source = book->FindWindow("EffectiveSettings");
            CHECK(source && source->GetLabel().Contains("Auto Indent   Off  /  Document"));
            CHECK(options->WxCheckBoxAutoIndent->IsChecked() && g_ActiveMadEdit->GetAutoIndent());
            CHECK(options->HasUnsavedChanges());
            return accept ? wxID_OK : wxID_CANCEL;
        }
    } hook;
    hook.Register();
    CHECK(frame.ExecuteCommand("menuOptions") && edit->GetAutoIndent());
    hook.accept = true;
    CHECK(frame.ExecuteCommand("menuOptions") && !edit->GetAutoIndent());
    hook.Unregister();
    CHECK(!frame.Settings().Get(frame, *edit).user[MadSettings::AutoIndent]);
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testPreferenceResets()
{
    auto &frame = *g_MainFrame;
    CHECK(frame.ExecuteCommand("menuNew"));
    auto initial = frame.Display().Preferences(g_ActiveMadEdit);
    struct Hook : wxModalDialogHook
    {
        int Enter(wxDialog *dialog) override
        {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            CHECK(options);
            ConfirmHook prompt;
            prompt.Register();
            options->WxCheckBoxAutoIndent->SetValue(false);
            clickSetting(dialog, "ResetEditingDefaults");
            CHECK(prompt.count == 1 && !options->WxCheckBoxAutoIndent->IsChecked());
            prompt.accept = true;
            clickSetting(dialog, "ResetEditingDefaults");
            CHECK(prompt.count == 2 && options->WxCheckBoxAutoIndent->IsChecked());

            auto *numbers = wxDynamicCast(dialog->FindWindow("DisplayLineNumber"), wxChoice);
            auto *local = wxDynamicCast(dialog->FindWindow("DocumentDisplayLineNumber"), wxChoice);
            CHECK(numbers && local);
            numbers->SetSelection(0);
            chooseSetting(dialog, "DocumentDisplayLineNumber", 2);
            prompt.accept = false;
            chooseSetting(dialog, "DocumentDisplayLineNumber", 0);
            CHECK(prompt.count == 3 && local->GetSelection() == 2);
            clickSetting(dialog, "UseViewAsDefault");
            CHECK(prompt.count == 4 && local->GetSelection() == 2 && numbers->GetSelection() == 0);
            prompt.accept = true;
            clickSetting(dialog, "UseViewAsDefault");
            CHECK(prompt.count == 5 && !local->GetSelection() && numbers->GetSelection() == 1);
            clickSetting(dialog, "UseViewAsDefault");
            CHECK(prompt.count == 5);
            prompt.accept = false;
            clickSetting(dialog, "ResetDisplayDefaults");
            CHECK(prompt.count == 6 && numbers->GetSelection() == 1);
            prompt.accept = true;
            clickSetting(dialog, "ResetDisplayDefaults");
            CHECK(prompt.count == 7 && !numbers->GetSelection());

            // The saved display defaults may differ from factory defaults.
            // Start with a clean draft to isolate shortcut changes.
            options->LoadOptions();
            CHECK(!options->HasUnsavedChanges());
            auto *owner = options->FindKeyInList("Ctrl-P");
            auto *target = options->FindKeyInList("Ctrl-W");
            auto *key = wxDynamicCast(dialog->FindWindow("WxEditKey"), wxTextCtrl);
            CHECK(owner && target && owner != target && key);
            wxTreeEvent select(wxEVT_TREE_SEL_CHANGED);
            select.SetItem(target->GetId());
            options->WxTreeCtrl1SelChanged(select);
            key->SetValue("Ctrl-P");
            options->UpdateKeyHint();
            wxCommandEvent event;
            prompt.accept = false;
            options->WxButtonAddKeyClick(event);
            CHECK(prompt.count == 8 && options->FindKeyInList("Ctrl-P") == owner);
            CHECK(!options->HasUnsavedChanges());
            CHECK(options->ChangedTreeItemDataList.empty());
            prompt.accept = true;
            options->WxButtonAddKeyClick(event);
            CHECK(prompt.count == 9 && options->FindKeyInList("Ctrl-P") == target);
            event.SetInt(target->keys.Index("Ctrl-P"));
            options->WxListBoxKeysSelected(event);
            prompt.accept = false;
            options->WxButtonDeleteKeyClick(event);
            CHECK(prompt.count == 10 && options->FindKeyInList("Ctrl-P") == target);
            prompt.accept = true;
            options->WxButtonDeleteKeyClick(event);
            CHECK(prompt.count == 11 && !options->FindKeyInList("Ctrl-P"));
            CHECK(options->HasUnsavedChanges());
            select.SetItem(owner->GetId());
            options->WxTreeCtrl1SelChanged(select);
            options->WxButtonAddKeyClick(event);
            CHECK(!options->ChangedTreeItemDataList.empty() && !options->HasUnsavedChanges());
            return wxID_CANCEL;
        }
    } hook;
    hook.Register();
    CHECK(frame.ExecuteCommand("menuOptions"));
    hook.Unregister();
    CHECK(frame.Display().Preferences(g_ActiveMadEdit).defaults == initial.defaults);
    CHECK(lookup("menuPrint").keys[0] == "Ctrl-P");
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testDisplayPreferences()
{
    using V = MadDisplay;
    auto &frame = *g_MainFrame;
    auto &display = frame.Display();
    const auto initial = display.Preferences(nullptr);
    CHECK(!frame.m_Config->ReadBool("/MadEdit/LocalViewChanges", false));
    frame.m_Config->Write("/MadEdit/LocalViewChanges", true);
    const bool numbers = initial.defaults[V::Numbers] != 0;
    CHECK(frame.ExecuteCommand("menuNew"));
    auto *one = g_ActiveMadEdit;
    CHECK(frame.ExecuteCommand("menuDisplayLineNumber"));
    CHECK(one->GetDisplayLineNumber() != numbers);
    CHECK(display.Preferences(one).local[V::Numbers] == !numbers);
    CHECK(frame.ExecuteCommand("menuNew"));
    auto *two = g_ActiveMadEdit;
    CHECK(two != one && two->GetDisplayLineNumber() == numbers);
    two->ProcessCommand(ecWrapByColumn);
    CHECK(display.Preferences(two).local[V::Wrap] == wwmWrapByColumn);
    CHECK(frame.ExecuteCommand("menuWrapByWindow"));
    CHECK(two->GetWordWrapMode() == wwmWrapByWindow);
    CHECK(display.Preferences(nullptr).defaults == initial.defaults);
    struct Hook : wxModalDialogHook
    {
        bool apply = false;
        int Enter(wxDialog *dialog) override
        {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            CHECK(options);
            auto choice = [&](const wxString &key) {
                auto *box = wxDynamicCast(options->FindWindow(key), wxChoice);
                CHECK(box);
                return box;
            };
            auto check = [&](const wxString &key) {
                auto *box = wxDynamicCast(options->FindWindow(key), wxCheckBox);
                CHECK(box);
                return box;
            };
            auto toggle = [&](const wxString &key) {
                auto *box = check(key);
                box->SetValue(!box->GetValue());
                wxCommandEvent event(wxEVT_CHECKBOX, box->GetId());
                box->ProcessWindowEvent(event);
            };
            CHECK(choice("DocumentWordWrapMode")->GetSelection() == wwmWrapByWindow + 1);
            CHECK(choice("DocumentDisplayLineNumber")->GetSelection() == 0);
            toggle("LinkedGitStatus");
            CHECK(check("GitStatus")->GetValue() == check("LinkedGitStatus")->GetValue());
            CHECK(choice("PerformanceMode")->GetSelection() == int(MadPerformanceMode::Custom));
            toggle("GitStatus");
            CHECK(check("GitStatus")->GetValue() == check("LinkedGitStatus")->GetValue());
            choice("DisplayLineNumber")->SetSelection(!choice("DisplayLineNumber")->GetSelection());
            choice("DocumentDisplayLineNumber")->SetSelection(1);
            choice("DiffBase")->SetSelection(1);
            CHECK(choice("LocalViewChanges")->GetSelection() == 1);
            choice("LocalViewChanges")->SetSelection(0);
            if (apply)
            {
                auto *button = options->FindWindow(wxID_APPLY);
                CHECK(button);
                wxCommandEvent click(wxEVT_BUTTON, wxID_APPLY);
                CHECK(options->HasUnsavedChanges());
                button->ProcessWindowEvent(click);
                CHECK(!options->HasUnsavedChanges());
                choice("DocumentDisplayLineNumber")->SetSelection(2);
                CHECK(options->HasUnsavedChanges());
            }
            return wxID_CANCEL;
        }
    } hook;
    hook.Register();
    CHECK(frame.ExecuteCommand("menuOptions") && display.Preferences(nullptr).defaults == initial.defaults);
    hook.apply = true;
    CHECK(frame.ExecuteCommand("menuOptions"));
    hook.Unregister();
    CHECK(!two->GetDisplayLineNumber() && one->GetDisplayLineNumber() != numbers);
    CHECK(display.Preferences(nullptr).defaults[V::Numbers] == !numbers);
    CHECK(frame.m_Config->ReadLong("/MadEdit/DiffBase", -1) == 1);
    CHECK(!frame.m_Config->ReadBool("/MadEdit/LocalViewChanges", true));
    CHECK(frame.ExecuteCommand("menuNew") && g_ActiveMadEdit->GetDisplayLineNumber() != numbers);
    display.Commit(nullptr, initial);
    CHECK(one->GetDisplayLineNumber() != numbers && !two->GetDisplayLineNumber());
    CHECK(g_ActiveMadEdit->GetDisplayLineNumber() == numbers);
    display.Commit(one, initial);
    CHECK(one->GetDisplayLineNumber() == numbers);
    frame.Changes()->SetSource(MadRevision::Source::Disk);
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testIndentationCommands()
{
    using F = MadSettings;
    auto &frame = *g_MainFrame;
    CHECK(!lookup("menuTabAutoIndent").enabled);
    const auto path = wxGetCwd() + "/quick-indent.txt";
    writeSample(path, " \ttext");
    frame.OpenFile(path, true);
    auto *editor = g_ActiveMadEdit;
    auto values = [&] { return frame.Settings().Get(frame, *editor); };
    auto layers = values();
    layers.document[F::TrimOnSave] = 1;
    layers.document[F::CompletePair] = 1;
    CHECK(frame.Settings().Commit(frame, *editor, layers));
    CHECK(editor->GetAutoIndent() && !lookup("menuInheritIndentation").enabled);
    auto lineBreak = [&](MadEditCommand command, bool indent) {
        editor->SetCaretPosition(editor->GetFileSize());
        editor->ProcessCommand(command);
        wxString text;
        editor->GetText(text);
        CHECK(text.EndsWith(" \t") == indent);
        editor->Undo();
    };
    lineBreak(ecReturn, true);
    lineBreak(ecReturnNoIndent, false);
    CHECK(frame.ExecuteCommand("menuTabAutoIndent") && !editor->GetAutoIndent());
    lineBreak(ecReturn, false);
    CHECK(frame.ExecuteCommand("menuTabUseSpaces") && editor->GetInsertSpacesInsteadOfTab());
    CHECK(frame.ExecuteCommand("menuNew") && g_ActiveMadEdit->GetAutoIndent());
    CHECK(!g_ActiveMadEdit->GetInsertSpacesInsteadOfTab());
    CHECK(frame.ExecuteCommand("menuClose") && g_ActiveMadEdit == editor);
    ConfirmHook prompt;
    prompt.Register();
    CHECK(frame.ExecuteCommand("menuInheritIndentation") && !editor->GetAutoIndent());
    CHECK(prompt.count == 1 && editor->GetInsertSpacesInsteadOfTab());
    prompt.accept = true;
    CHECK(frame.ExecuteCommand("menuInheritIndentation") && editor->GetAutoIndent());
    CHECK(prompt.count == 2);
    prompt.Unregister();
    CHECK(values().document == layers.document && values().user == layers.user);
    struct Hook : wxModalDialogHook
    {
        int step = 0;
        int Enter(wxDialog *dialog) override
        {
            ++step;
            if (step <= 2) CHECK(dialog->GetTitle() == "Tab and indentation");
            else
            {
                auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
                CHECK(options);
                auto *book = options->WxNotebook1;
                CHECK(book->GetPageText(book->GetSelection()) == (step == 3 ? "Edit" : "Appearance and display"));
            }
            return wxID_CANCEL;
        }
    } hook;
    hook.Register();
    for (auto key : {"menuTabWidth", "menuIndentWidth", "menuIndentOptions", "menuDisplayOptions"})
        CHECK(frame.ExecuteCommand(key));
    hook.Unregister();
    CHECK(hook.step == 4 && values().document == layers.document);
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testApplyReview()
{
    using F = MadSettings;
    auto &frame = *g_MainFrame;
    CHECK(frame.ExecuteCommand("menuNew"));
    auto old = frame.Settings().Begin(frame, g_ActiveMadEdit);
    // Removing a document exception can expose whole-file cleanup.
    auto inherited = old;
    inherited.original.user[F::TrimOnSave] = 2;
    inherited.original.document[F::TrimOnSave] = 0;
    inherited.layers = inherited.original;
    CHECK(inherited.Warnings().empty());
    inherited.layers.document[F::TrimOnSave].reset();
    CHECK(inherited.Warnings().size() == 1 && inherited.Warnings()[0].Contains("untouched"));

    extern bool g_ResetAllKeys, g_DoNotSaveSettings;
    CHECK(!g_ResetAllKeys && !g_DoNotSaveSettings && !frame.IsSublimeNavigation());
    struct Review : wxModalDialogHook
    {
        int visits = 0;
        int Enter(wxDialog *dialog) override
        {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            CHECK(options);
            CHECK(++visits <= 2);
            if (visits == 2)
            {
                CHECK(options->WxCheckBoxResetAllKeys->IsChecked() && !options->WxCheckBoxAutoIndent->IsChecked());
                CHECK(!g_ResetAllKeys && !g_DoNotSaveSettings && g_ActiveMadEdit->GetAutoIndent());
                CHECK(!g_MainFrame->IsSublimeNavigation());
                return wxID_CANCEL;
            }
            options->WxCheckBoxAutoIndent->SetValue(false);
            options->WxCheckBoxDoNotSaveSettings->SetValue(true);
            options->WxCheckBoxResetAllKeys->SetValue(true);
            options->WxCheckBoxHotExit->SetValue(true);
            auto *nav = wxDynamicCast(dialog->FindWindow("menuSublimeNavigation"), wxCheckBox);
            CHECK(nav);
            nav->SetValue(true);
            for (auto key : {"LinkedPeriodicRecovery", "LinkedExternalCommands"})
            {
                auto *box = wxDynamicCast(dialog->FindWindow(key), wxCheckBox);
                CHECK(box && !box->IsChecked());
                box->SetValue(true);
                wxCommandEvent toggle(wxEVT_CHECKBOX, box->GetId());
                box->ProcessWindowEvent(toggle);
            }
            return wxID_OK;
        }
    } review;
    review.Register();
    ConfirmHook prompt;
    prompt.Register();
    CHECK(frame.ExecuteCommand("menuOptions") && review.visits == 2);
    CHECK(prompt.count == 1);
    for (auto item : {"custom keys", "Skip saving", "Hot Exit", "Periodic recovery", "external commands", "Ctrl-P"})
        CHECK(prompt.message.Contains(item));
    CHECK(!frame.Performance().Enabled(MadFeature::PeriodicRecovery));
    CHECK(!frame.Performance().Enabled(MadFeature::ExternalCommands));
    CHECK(!frame.m_Config->ReadBool("/MadEdit/HotExit", false));
    review.Unregister();

    struct Apply : wxModalDialogHook
    {
        int Enter(wxDialog *dialog) override
        {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            CHECK(options);
            auto *button = options->FindWindow(wxID_APPLY);
            CHECK(button);
            auto apply = [&] {
                wxCommandEvent click(wxEVT_BUTTON, wxID_APPLY);
                button->ProcessWindowEvent(click);
            };
            ConfirmHook confirm;
            confirm.Register();
            options->WxCheckBoxResetAllKeys->SetValue(true);
            options->WxCheckBoxAutoIndent->SetValue(false);
            apply();
            CHECK(confirm.count == 1 && !g_ResetAllKeys && g_ActiveMadEdit->GetAutoIndent());
            CHECK(options->WxCheckBoxResetAllKeys->IsChecked() && !options->WxCheckBoxAutoIndent->IsChecked());
            confirm.accept = true;
            apply();
            CHECK(confirm.count == 2 && g_ResetAllKeys && !g_ActiveMadEdit->GetAutoIndent());
            apply();
            CHECK(confirm.count == 2);
            options->WxCheckBoxResetAllKeys->SetValue(false);
            apply();
            CHECK(!g_ResetAllKeys && confirm.count == 2);
            return wxID_CANCEL;
        }
    } apply;
    apply.Register();
    CHECK(frame.ExecuteCommand("menuOptions") && !g_ActiveMadEdit->GetAutoIndent());
    apply.Unregister();
    prompt.Unregister();
    CHECK(frame.Settings().Save(frame, old));
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testTrimOptions()
{
    using F = MadSettings;
    auto &frame = *g_MainFrame;
    auto &settings = frame.Settings();
    const auto path = wxGetCwd() + "/trim-options.txt";
    const auto markdown = wxGetCwd() + "/trim-options.md";
    writeSample(path, "keep  \nedit\t");
    writeSample(markdown, "break  \nnext  ");
    frame.OpenFile(path, true);
    auto *plain = g_ActiveMadEdit;
    CHECK(settings.Get(frame, *plain).Resolve()[F::TrimOnSave].Value() == 0);
    struct Options : wxModalDialogHook
    {
        int expected = 0, mode = 1;
        bool cancel = false;
        int Enter(wxDialog *dialog) override
        {
            auto *options = dynamic_cast<MadOptionsDialog *>(dialog);
            CHECK(options);
            auto *page = options->WxNoteBookPage2;
            auto *enabled = wxDynamicCast(page->FindWindow("TrimTrailingSpacesOnSave"), wxCheckBox);
            auto *scope = wxDynamicCast(page->FindWindow("TrimScope"), wxChoice);
            CHECK(enabled && scope && scope->GetCount() == 2);
            CHECK(options->TrimOnSave() == expected && scope->IsEnabled() == (expected != 0));
            CHECK(scope->GetSelection() == (expected == 2 ? 1 : 0));
            enabled->SetValue(mode != 0);
            wxCommandEvent event(wxEVT_CHECKBOX, enabled->GetId());
            enabled->ProcessWindowEvent(event);
            CHECK(scope->IsEnabled() == (mode != 0));
            if (mode) scope->SetSelection(mode - 1);
            return cancel ? wxID_CANCEL : wxID_OK;
        }
    } options;
    auto select = [&](int mode, bool cancel = false) {
        options.mode = mode;
        options.cancel = cancel;
        options.Register();
        ConfirmHook prompt;
        prompt.accept = true;
        prompt.Register();
        CHECK(frame.ExecuteCommand("menuOptions"));
        CHECK(prompt.count == int(!cancel && mode > options.expected));
        if (prompt.count) CHECK(prompt.message.Contains(mode == 1 ? "modified lines" : "untouched lines"));
        options.Unregister();
        if (!cancel) options.expected = mode;
        CHECK(settings.Get(frame, *plain).Resolve()[F::TrimOnSave].Value() == options.expected);
    };
    select(2, true);
    select(1);
    plain->SetCaretPosition(plain->LineStart(1));
    plain->ProcessCommand('x');
    frame.OpenFile(markdown, true);
    auto *md = g_ActiveMadEdit;
    CHECK(md->GetSyntaxTitle() == "Markdown");
    auto draft = settings.Get(frame, *md);
    CHECK(draft.Resolve()[F::TrimOnSave].Value() == 1);
    draft.language[F::TrimOnSave] = 0;
    CHECK(settings.Commit(frame, *md, draft));
    md->SetCaretPosition(0);
    md->ProcessCommand('x');
    CHECK(frame.ExecuteCommand("menuSaveAll"));
    CHECK(diskBytes(path) == "keep  \nxedit" && diskBytes(markdown) == "xbreak  \nnext  ");
    select(2);
    F reload;
    reload.Load(*frame.m_Config);
    CHECK(reload.Get(frame, *md).Resolve()[F::TrimOnSave].Value() == 0);
    CHECK(reload.Get(frame, *plain).Resolve()[F::TrimOnSave].Value() == 2);
    md->ProcessCommand('y');
    CHECK(frame.ExecuteCommand("menuSave") && diskBytes(markdown) == "xybreak  \nnext  ");
    plain->SetCaretPosition(plain->LineStart(1));
    plain->ProcessCommand('y');
    CHECK(frame.ExecuteCommand("menuSaveAll") && diskBytes(path) == "keep\nyxedit");

    draft = settings.Get(frame, *md);
    draft.document[F::TrimOnSave] = 3;
    CHECK(!settings.Commit(frame, *md, draft));
    draft.document = {};
    draft.language = {};
    CHECK(settings.Commit(frame, *md, draft));
    select(0);
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testEditingSettings()
{
    using F = MadSettings;
    using S = MadSettingScope;
    auto *frame = g_MainFrame;
    auto &settings = frame->Settings();
    const auto base = wxGetCwd() + "/settings-scope";
    const auto project = base + "/test.mad-project";
    const auto inside = base + "/src/test.cpp", outside = base + "/other.cpp";
    CHECK(wxMkdir(base) && wxMkdir(base + "/src"));
    writeSample(inside, "void test() {}");
    writeSample(outside, "void other() {}");
    const wxString definition = "[Folders]\napp=src\n[Settings]\nTabColumns=3\nAutoIndent=false\n"
                                "PythonPlugins=1\nBackgroundIndex=1\nFuture=unknown\n[Build]\nCommand=ignored\n";
    writeSample(project, definition);
    frame->OpenFile(outside, true);
    auto *other = g_ActiveMadEdit;
    auto draft = settings.Get(*frame, *other);
    draft.user[F::TabColumns] = 7;
    draft.language[F::TabColumns] = 4;
    draft.language[F::IndentColumns] = 2;
    draft.language[F::Spaces] = 1;
    CHECK(settings.Commit(*frame, *other, draft));
    CHECK(other->GetTabColumns() == 4 && other->GetInsertSpacesInsteadOfTab());
    CHECK(frame->m_Config->ReadLong("/MadEdit/TabColumns", -1) == 7);
    F reload;
    reload.Load(*frame->m_Config);
    CHECK(reload.Get(*frame, *other).language == draft.language);
    other->SetSyntax("Python");
    CHECK(other->GetTabColumns() == 7 && settings.Get(*frame, *other).Resolve()[F::TabColumns].Source() == S::User);
    other->SetSyntax("C/C++");
    CHECK(other->GetTabColumns() == 4);
    CHECK(frame->OpenProject(project));
    waitFolder();
    frame->OpenFile(inside, true);
    auto *edit = g_ActiveMadEdit;
    auto get = [&] { return settings.Get(*frame, *edit); };
    CHECK(get().member && !settings.Get(*frame, *other).member);
    CHECK(!frame->Performance().Enabled(MadFeature::BackgroundIndex) && !frame->Performance().Selected(MadFeature::PythonPlugins));
    CHECK(edit->GetTabColumns() == 3 && other->GetTabColumns() == 4 && edit->GetIndentColumns() == 2);
    CHECK(!edit->GetAutoIndent() && get().Resolve()[F::TabColumns].Source() == S::Project);
    CHECK(frame->ExecuteCommand("menuTabColumn6") && edit->GetTabColumns() == 6);
    CHECK(get().Resolve()[F::TabColumns].Source() == S::Document);
    CHECK(frame->m_Config->ReadLong("/MadEdit/TabColumns", -1) == 7);
    struct SettingsHook : wxModalDialogHook
    {
        bool save = false;
        int Enter(wxDialog *dialog) override
        {
            CHECK(dialog->GetTitle() == "Editing Settings");
            auto *scope = wxDynamicCast(dialog->FindWindow("EditingScope"), wxChoice);
            auto *source = wxDynamicCast(dialog->FindWindow("TabColumnsSource"), wxStaticText);
            auto *reset = dialog->FindWindow("ResetLayer");
            CHECK(scope && scope->GetCount() == 4 && scope->GetSelection() == 3);
            CHECK(source && source->GetLabel() == "Document" && reset);
            auto *trim = wxDynamicCast(dialog->FindWindow("TrimTrailingSpacesOnSave"), wxChoice);
            CHECK(trim && trim->GetCount() == 4 && trim->GetSelection() == 0);
            trim->SetSelection(3);
            wxCommandEvent change(wxEVT_CHOICE, trim->GetId());
            trim->ProcessWindowEvent(change);
            ConfirmHook prompt;
            prompt.Register();
            chooseSetting(dialog, "TrimTrailingSpacesOnSave", 0);
            CHECK(prompt.count == 1 && trim->GetSelection() == 3);
            clickSetting(dialog, "ResetLayer");
            CHECK(prompt.count == 2 && prompt.message.Contains("Document") && trim->GetSelection() == 3);
            CHECK(source->GetLabel() == "Document");
            prompt.accept = true;
            clickSetting(dialog, "ResetLayer");
            CHECK(prompt.count == 3);
            CHECK(source->GetLabel() == "Project" && trim->GetSelection() == 0);
            return save ? wxID_OK : wxID_CANCEL;
        }
    } hook;
    hook.Register();
    CHECK(frame->ExecuteCommand("menuEditingSettings") && edit->GetTabColumns() == 6);
    hook.save = true;
    CHECK(frame->ExecuteCommand("menuEditingSettings") && edit->GetTabColumns() == 3);
    hook.Unregister();
    struct ProjectEdit : wxModalDialogHook
    {
        int visits = 0;
        int Enter(wxDialog *dialog) override
        {
            auto *width = wxDynamicCast(dialog->FindWindow("TabColumns"), wxChoice);
            CHECK(width && ++visits <= 2);
            if (visits == 2)
            {
                CHECK(width->GetSelection() == 7);
                return wxID_CANCEL;
            }
            chooseSetting(dialog, "EditingScope", 2);
            chooseSetting(dialog, "TabColumns", 7);
            return wxID_OK;
        }
    } projectEdit;
    projectEdit.Register();
    ConfirmHook review;
    review.Register();
    auto originalBytes = diskBytes(project);
    CHECK(frame->ExecuteCommand("menuEditingSettings") && projectEdit.visits == 2);
    CHECK(review.count == 1 && review.message.Contains("test.mad-project"));
    CHECK(get().project[F::TabColumns] == 3 && diskBytes(project) == originalBytes);
    projectEdit.visits = 0;
    review.accept = true;
    CHECK(frame->ExecuteCommand("menuEditingSettings") && edit->GetTabColumns() == 7);
    CHECK(review.count == 2 && diskBytes(project) != originalBytes);
    review.Unregister();
    projectEdit.Unregister();
    draft = get();
    draft.project = {};
    draft.project[F::CompletePair] = 1;
    draft.project[F::TrimOnSave] = 2;
    CHECK(settings.Commit(*frame, *edit, draft));
    CHECK(edit->GetTabColumns() == 4 && edit->GetAutoCompletePair());
    MadProject copy;
    CHECK(copy.Load(project) && copy.settings == draft.project);
    CHECK(diskBytes(project).find("Future=unknown") != std::string::npos);
    CHECK(diskBytes(project).find("Command=ignored") != std::string::npos);
    CHECK(diskBytes(project).find("TabColumns=") == std::string::npos);
    draft = get();
    draft.language = {};
    CHECK(settings.Commit(*frame, *edit, draft));
    CHECK(other->GetTabColumns() == 7 && edit->GetTabColumns() == 7);
    reload.Load(*frame->m_Config);
    CHECK(reload.Get(*frame, *edit).language == F::Values{});
    draft = get();
    draft.user[F::TabColumns] = 0;
    CHECK(!settings.Commit(*frame, *edit, draft));
    writeSample(project, definition + "\n[Settings]\nIndentColumns=999\n");
    CHECK(!frame->OpenProject(project) && edit->GetAutoCompletePair());
    draft = get();
    draft.project = {};
    draft.user[F::TabColumns] = 2;
    CHECK(!settings.Commit(*frame, *edit, draft));
    CHECK(edit->GetTabColumns() == 7 && diskBytes(project).find("999") != std::string::npos);
    writeSample(project, definition);
    CHECK(frame->OpenProject(project) && edit->GetTabColumns() == 3);
    frame->OpenFolder(base);
    waitFolder();
    CHECK(!get().member && edit->GetTabColumns() == 7);
    draft = get();
    draft.user = {};
    CHECK(settings.Commit(*frame, *edit, draft));
    CHECK(edit->GetTabColumns() == 8 && get().Resolve()[F::TabColumns].Source() == S::Default);
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testContextShortcuts()
{
    auto *frame = g_MainFrame;
    auto &shortcuts = frame->Shortcuts();
    const auto base = wxGetCwd() + "/shortcut-project";
    CHECK(wxMkdir(base) && wxMkdir(base + "/src"));
    const auto path = base + "/src/example.cpp";
    writeSample(path, "abc\ndef\n");
    writeSample(base + "/test.mad-project", "[Folders]\napp=src\n");
    frame->OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    auto key = [&](int code, bool ctrl = true, bool alt = false) {
        wxKeyEvent event(wxEVT_CHAR_HOOK);
        event.SetEventObject(edit);
        event.m_keyCode = code;
        event.SetControlDown(ctrl);
        event.SetAltDown(alt);
        return edit->ProcessWindowEvent(event);
    };
    auto begin = [&] { CHECK(key('K') && shortcuts.Pending()); };
    const wxString rules =
        "text | Ctrl-K Ctrl-H | menuHexMode\n"
        "hex | Ctrl-K Ctrl-H | menuTextMode\n"
        "split | Ctrl-K Ctrl-V | menuOtherView\n"
        "text,selection | Ctrl-K Ctrl-D | menuDuplicateLines\n"
        "syntax=Python | Ctrl-9 | menuColumnMode\n"
        "project | Ctrl-K Ctrl-P | menuColumnMode\n"
        "column | Ctrl-K Ctrl-H | menuTextMode";
    CHECK(!key('K') && !shortcuts.Pending());
    struct RulesDialog : wxModalDialogHook
    {
        wxString text;
        int Enter(wxDialog *dialog) override
        {
            CHECK(dialog->GetTitle() == "Context Shortcuts");
            auto *control = wxDynamicCast(dialog->FindWindow("ShortcutRules"), wxTextCtrl);
            CHECK(control);
            if (control->GetValue() == text)
            {
                control->Clear();
                return wxID_CANCEL;
            }
            CHECK(control->GetValue().empty());
            control->SetValue(text);
            return wxID_OK;
        }
    } hook;
    hook.text = rules;
    hook.Register();
    CHECK(frame->ExecuteCommand("menuContextShortcuts"));
    frame->ResetAcceleratorTable();
    CHECK(frame->ExecuteCommand("menuContextShortcuts"));
    hook.Unregister();
    checkDefinitionReview("menuContextShortcuts", "ShortcutRules", "/ContextShortcuts/Bindings");
    CHECK(lookup("menuHexMode").keys.Index("Ctrl-K Ctrl-H [text]") != wxNOT_FOUND);
    CHECK(shortcuts.Save(rules + "\nany | Ctrl-K | menuTextMode").Contains("line 1"));
    CHECK(shortcuts.Save(rules + "\ntext | Ctrl-K Ctrl-H | menuColumnMode").Contains("line 1"));
    for (const auto &bad : {"any | Ctrl-S | menuHexMode", "any | Ctrl-K | unknown",
                            "any | Ctrl-K F8 | menuTextMode", "any | A | menuHexMode",
                            "text,hex | Ctrl-K | menuTextMode", "any | Ctrl-K Ctrl-Shift-U | menuCopy",
                            "any | Ctrl-Alt-K | menuTextMode", "unknown | Ctrl-9 | menuHexMode"})
        CHECK(!shortcuts.Save(bad).empty());
    CHECK(frame->m_Config->Read("/ContextShortcuts/Bindings", "") == rules);
    begin();
    CHECK(key(WXK_ESCAPE, false) && !shortcuts.Pending());
    begin();
    CHECK(!key(WXK_F8, false) && !shortcuts.Pending());
    CHECK(lookup("menuNextChange").keys.Index("F8") != wxNOT_FOUND);
    begin();
    CHECK(!key('A', true, true) && !shortcuts.Pending());
    begin();
    CHECK(!key('A', false) && !shortcuts.Pending());
    begin();
    wxFocusEvent lost(wxEVT_KILL_FOCUS);
    lost.SetEventObject(edit);
    edit->ProcessWindowEvent(lost);
    CHECK(!shortcuts.Pending() && !key('H'));
    begin();
    waitForUI([&] { return !shortcuts.Pending(); });
    CHECK(!key('H') && edit->GetEditMode() == emTextMode);
    begin();
    CHECK(!key('P') && edit->GetEditMode() == emTextMode);
    CHECK(frame->OpenProject(base + "/test.mad-project"));
    begin();
    CHECK(key('P') && edit->GetEditMode() == emColumnMode);
    begin();
    CHECK(key('H') && edit->GetEditMode() == emTextMode);
    CHECK(!key('9'));
    edit->SetSyntax("Python");
    CHECK(key('9') && edit->GetEditMode() == emColumnMode);
    begin();
    CHECK(key('H') && edit->GetEditMode() == emTextMode);
    begin();
    CHECK(key('H') && edit->GetEditMode() == emHexMode);
    begin();
    CHECK(key('H') && edit->GetEditMode() == emTextMode);
    edit->SetCaretPosition(0);
    begin();
    CHECK(!key('D'));
    edit->SetCaretPosition(3, 0, 3);
    edit->SetReadOnly(true);
    begin();
    CHECK(key('D') && !edit->IsModified());
    edit->SetReadOnly(false);
    begin();
    CHECK(key('D') && edit->IsModified());
    edit->Undo();
    edit->SetCaretPosition(0);
    CHECK(frame->ExecuteCommand("menuSplitView"));
    edit->SetCaretPosition(4);
    begin();
    CHECK(key('V') && edit->GetCaretPosition() == 0);
    begin();
    edit->SwitchView();
    CHECK(!shortcuts.Pending() && edit->GetCaretPosition() == 4);
    begin();
    edit->SetSyntax("C/C++");
    CHECK(!key('H') && !shortcuts.Pending());
    begin();
    frame->ResetAcceleratorTable();
    CHECK(!shortcuts.Pending());
    // A newly assigned personal shortcut takes priority over an older rule.
    MadEdit::ms_KeyBindings.Add(ShortCut(wxACCEL_CTRL, 'K'), true, menuContextShortcuts, true);
    frame->ResetAcceleratorTable();
    CHECK(!key('K') && !shortcuts.Pending());
    CHECK(frame->m_Config->Read("/ContextShortcuts/Bindings", "") == rules);
    MadEdit::ms_KeyBindings.RemoveByMenuId(menuContextShortcuts);
    frame->ResetAcceleratorTable();
    begin();
    CHECK(shortcuts.Save("").empty() && !shortcuts.Pending());
    CHECK(!frame->m_Config->HasEntry("/ContextShortcuts/Bindings") && !key('K'));
    CHECK(frame->ExecuteCommand("menuCloseAll"));
}

static void testCompletions()
{
    using F = MadFeature;
    auto &frame = *g_MainFrame;
    auto &engine = frame.Completion();
    auto root = wxGetCwd() + "/completion";
    CHECK(wxMkdir(root));
    writeSample(root + "/open.cpp", "void alphaOpen() {}");
    writeSample(root + "/closed.cpp", "void alphaClosed() {}");
    writeSample(root + "/main.cpp", "alphaLocal al");
    frame.OpenFolder(root);
    waitFolder();
    frame.OpenFile(root + "/open.cpp", true);
    auto &other = *g_ActiveMadEdit;
    frame.OpenFile(root + "/main.cpp", true);
    auto &edit = *g_ActiveMadEdit;
    edit.SetCaretPosition(edit.GetFileSize());
    wxFileOffset from;
    MadPerformance settings;
    for (bool live : {false, true})
        for (bool cross : {false, true})
        {
            settings.Set(F::LiveCompletion, live);
            settings.Set(F::CrossFileCompletion, cross);
            frame.ApplyPerformance(settings);
            CHECK(!engine.Pending() && !engine.Cached() && !engine.Visible());
            auto manual = engine.Query(edit, from);
            CHECK(from == 11 && manual.count("alphaLocal") && bool(manual.count("alphaOpen")) == cross);
            CHECK(!manual.count("alphaClosed") && !frame.SymbolIndex().Pending());
            CHECK(engine.Query(edit, from, true).empty() == !live);
            engine.Typed(edit);
            CHECK(engine.Pending() == live);
        }
    other.SetSyntax("JavaScript");
    edit.SetSyntax("TypeScript");
    CHECK(engine.Query(edit, from).count("alphaOpen"));
    other.SetSyntax("C/C++");
    edit.SetSyntax("C/C++");
    edit.ProcessCommand('p');
    CHECK(!engine.Pending());
    edit.Undo();
    edit.SetCaretPosition(edit.GetFileSize());
    engine.Typed(edit);
    engine.Typed(edit);
    CHECK(engine.Pending());
    settings.Set(F::BackgroundIndex, true);
    frame.ApplyPerformance(settings);
    CHECK(!engine.Pending());
    waitIndex();
    auto indexed = engine.Query(edit, from);
    CHECK(indexed.count("alphaClosed") && indexed.count("alphaOpen") && engine.Cached());
    other.SetText("void alphaChanged() {}");
    CHECK(!engine.Cached());
    auto updated = engine.Query(edit, from);
    CHECK(updated.count("alphaChanged") && !updated.count("alphaOpen"));
    other.Undo();
    settings.Set(F::BackgroundIndex, false);
    frame.ApplyPerformance(settings);
    CHECK(!engine.Query(edit, from).count("alphaClosed") && !frame.SymbolIndex().Pending());
    engine.Typed(edit);
    CHECK(engine.Pending() && frame.ExecuteCommand("menuHexMode"));
    CHECK(!engine.Pending() && engine.Query(edit, from, true).empty());
    CHECK(frame.ExecuteCommand("menuTextMode"));
    edit.SetCaretPosition(edit.GetFileSize());
    const long old = frame.m_Config->ReadLong("/MadEdit/MaxTextFileSize", 10000000);
    frame.m_Config->Write("/MadEdit/MaxTextFileSize", long(edit.GetFileSize()));
    frame.ApplyPerformance(settings);
    engine.Typed(edit);
    CHECK(!engine.Pending() && engine.Query(edit, from, true).empty());
    CHECK(engine.Query(edit, from).count("alphaLocal") && !engine.Query(edit, from).count("alphaOpen"));
    frame.m_Config->Write("/MadEdit/MaxTextFileSize", old);
    frame.ApplyPerformance(MadPerformance());
    CHECK(!engine.Cached() && lookup("menuCompleteWord").enabled);
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testSavedEditing()
{
    auto &frame = *g_MainFrame;
    auto &config = *frame.m_Config;
    const auto file = wxGetCwd() + "/snippet.cpp";
    writeSample(file, "prefix\nlog");
    frame.OpenFile(file, true);
    auto &edit = *g_ActiveMadEdit;
    edit.SetRecordCaretMovements(false);
    edit.SetCaretPosition(edit.GetFileSize());
    wxFileOffset from;
    const wxString local = "${TM_FILENAME_BASE} ${TM_LANGUAGE} ${TM_LINE_NUMBER} ${1:name} = ${1}; ${2:end}$0";
    config.Write("/Snippets/log", "old");
    config.Write("/Snippets/C%2FC++/log", local);
    CHECK(edit.Completions(true, from).at("log") == local && from == 7);
    edit.SetSyntax("Python");
    CHECK(edit.Completions(true, from).at("log") == "old");
    edit.SetSyntax("C/C++");
    auto text = [&] { wxString s; edit.GetText(s); return s; };
    CHECK(!edit.ExpandTemplate(from, "${UNSUPPORTED}", true));
    CHECK(!edit.ExpandTemplate(from, "${1:a} ${1:other}", true));
    CHECK(edit.ExpandTemplate(from, local, true));
    CHECK(text() == "prefix\nsnippet C/C++ 2 name = name; end");
    CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items.size() == 2);
    edit.ProcessCommand(L'乙');
    edit.ProcessCommand('x');
    CHECK(text() == L"prefix\nsnippet C/C++ 2 乙x = 乙x; end");
    edit.ProcessCommand(ecTab);
    wxString selected;
    edit.GetSelText(selected);
    CHECK(!edit.MultipleSelections() && selected == "end");
    edit.ProcessCommand(ecDecreaseIndent);
    CHECK(edit.MultipleSelections() && edit.MultipleSelections()->items.size() == 2);
    edit.ProcessCommand('b');
    edit.ProcessCommand(ecTab);
    edit.ProcessCommand(ecTab);
    CHECK(!edit.IsSelected() && edit.GetCaretPosition() == edit.GetFileSize());
    CHECK(text() == "prefix\nsnippet C/C++ 2 b = b; end");
    edit.Undo();
    CHECK(text() == L"prefix\nsnippet C/C++ 2 乙x = 乙x; end");
    edit.Undo();
    edit.Undo();
    edit.Undo();
    CHECK(text() == "prefix\nlog");
    config.DeleteEntry("/Snippets/log");
    config.DeleteEntry("/Snippets/C%2FC++/log");
    edit.SetCaretPosition(0);
    CHECK(frame.ExecuteCommand("menuRecordMacro"));
    edit.ProcessCommand(ecRight);
    edit.ProcessCommand(ecDelete);
    edit.ProcessCommand(L'好');
    CHECK(frame.ExecuteCommand("menuDuplicateLines"));
    CHECK(frame.ExecuteCommand("menuRecordMacro"));
    CHECK(lookup("menuSaveMacro").enabled && !frame.SaveMacro("../other"));
    CHECK(frame.SaveMacro("Test 1"));
    CHECK(config.Read("/Macros/Test 1", "") == "v1 ecRight ecDelete U+597D menuDuplicateLines");
    CHECK(frame.ExecuteCommand("menuRecordMacro") && frame.ExecuteCommand("menuRecordMacro"));
    CHECK(!lookup("menuReplayMacro").enabled);
    const auto previous = text();
    for (const auto &invalid : {"v1 ecRight menuSave", "v1 U+41 ecPaste", "v1 U+D800",
                                "v1 ecUnknown", "v2 ecLeft", "v1 U+800001", "v1 menuRunSavedMacro"})
    {
        config.Write("/Macros/invalid", invalid);
        CHECK(!frame.LoadMacro("invalid") && !lookup("menuReplayMacro").enabled);
    }
    CHECK(frame.LoadMacro("Test 1") && text() == previous);
    CHECK(!frame.LoadMacro("invalid") && lookup("menuReplayMacro").enabled);
    CHECK(edit.LoadFromFile(file, "UTF-8"));
    edit.SetCaretPosition(0);
    CHECK(frame.ExecuteCommand("menuReplayMacro") && text().StartsWith(L"p好efix\np好efix"));
    config.DeleteGroup("/Macros");
    CHECK(edit.LoadFromFile(file, "UTF-8"));
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testAutoFolding()
{
    auto &frame = *g_MainFrame;
    auto &analysis = frame.Folding();
    const auto path = wxGetCwd() + "/structure.cpp";
    const wxString source = L"void test() {\r\n/* }\r\n} */\r\nprint(\"乙}\");\r\n}\r\nend";
    writeSample(path, source);
    frame.OpenFile(path, true);
    auto &edit = *g_ActiveMadEdit;
    edit.SetRecordCaretMovements(false);
    edit.SetCaretPosition(0);
    CHECK(!analysis.Pending() && !analysis.Cached() && !edit.FoldBlock());
    auto toggle = [&] { frame.ToggleFeature(MadFeature::AutoFold); };
    auto wait = [&] {
        waitForUI([&] { return !analysis.Pending(); });
        CHECK(analysis.Cached());
    };
    toggle();
    CHECK(analysis.Pending());
    wait();
    CHECK(analysis.EndLine(edit, 0) == 3 && analysis.ParsedLines() == 6);
    CHECK(edit.FoldBlock() && edit.DocumentRow(1) == 4);
    toggle();
    CHECK(!analysis.Cached() && !analysis.Pending() && edit.HasFolds());
    CHECK(edit.DocumentRow(1) == 4 && analysis.EndLine(edit, 0) == -1);
    edit.Unfold(true);
    toggle();
    wait();
    edit.SetCaretPosition(edit.LineStart(3));
    edit.ProcessCommand('x');
    CHECK(analysis.Pending() && analysis.EndLine(edit, 0) == -1);
    wait();
    CHECK(analysis.EndLine(edit, 0) == 3 && analysis.ParsedLines() == 1);
    edit.SetInsertNewLineType(nltUNIX);
    edit.ProcessCommand(ecReturnNoIndent);
    wait();
    CHECK(analysis.EndLine(edit, 0) == 4 && analysis.ParsedLines() <= 2);
    edit.SetEditMode(emHexMode);
    CHECK(!analysis.Pending() && !analysis.Cached());
    edit.SetEditMode(emTextMode);
    wait();
    for (const auto *title : {"JavaScript", "TypeScript", "JSX", "TSX", "JSONC"})
    {
        edit.SetSyntax(title);
        wait();
        CHECK(analysis.EndLine(edit, 0) == 4);
    }
    edit.SetSyntax("Python");
    wait();
    CHECK(analysis.EndLine(edit, 0) == -1);
    edit.SetText("if enabled:\n    print('ok')\nnext");
    wait();
    CHECK(analysis.EndLine(edit, 0) == 1);
    edit.SetText("top\n  line\nend");
    CHECK(analysis.Pending());
    frame.OpenFile("", false);
    auto *other = g_ActiveMadEdit;
    other->SetText("flat\nflat");
    wait();
    CHECK(analysis.EndLine(*other, 0) == -1 && analysis.EndLine(edit, 0) == -1);
    frame.SetPageFocus(GetIdByEdit(&edit));
    wait();
    CHECK(analysis.EndLine(edit, 0) == 1);
    edit.SetText(wxString('\n', 50001));
    CHECK(!analysis.Pending() && !analysis.Cached());
    edit.SetText("top\n  line\nend");
    CHECK(analysis.Pending());
    toggle();
    CHECK(!analysis.Pending() && !analysis.Cached());
    edit.SetMaxColumns(12);
    edit.SetWordWrapMode(wwmWrapByColumn);
    edit.SetText("top\n  " + wxString('a', 100) + "\nend");
    edit.SetCaretPosition(0);
    const int rows = edit.VisibleRows();
    CHECK(rows > 3 && edit.FoldBlock() && edit.VisibleRows() == 2);
    CHECK(edit.DocumentRow(1) == rows - 1 && edit.VisibleRow(rows - 2) == 0);
    edit.Unfold(true);
    edit.SetWordWrapMode(wwmNoWrap);
    const int blocks = 1024;
    wxString many;
    for (int i = 0; i < blocks; ++i) many += "top\n  a\n  b\n";
    edit.SetText(many);
    toggle();
    wait();
    CHECK(analysis.EndLine(edit, 3 * (blocks - 1)) == blocks * 3 - 1);
    for (int i = 0; i < blocks; ++i)
    {
        edit.SetCaretPosition(edit.LineStart(i * 3));
        CHECK(edit.FoldBlock());
    }
    CHECK(edit.VisibleRows() == blocks + 1);
    for (int i = 0; i < blocks; ++i)
    {
        CHECK(edit.DocumentRow(i) == i * 3);
        CHECK(edit.VisibleRow(i * 3 + 2) == i);
    }
    edit.SetCaretPosition(edit.LineStart(9));
    edit.Unfold(false);
    CHECK(edit.DocumentRow(4) == 10 && edit.DocumentRow(6) == 12);
    edit.Unfold(true);
    CHECK(edit.DocumentRow(6) == 6 && edit.VisibleRows() == blocks * 3 + 1);
    edit.SetText(many + "changed");
    CHECK(analysis.Pending());
    toggle();
    CHECK(!analysis.Cached() && !analysis.Pending());
    CHECK(other->LoadFromFile(wxGetCwd() + "/sample.txt", "UTF-8"));
    CHECK(edit.LoadFromFile(path, "UTF-8"));
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testViewGroups()
{
    auto &frame = *g_MainFrame;
    const auto root = wxGetCwd() + "/groups";
    CHECK(wxMkdir(root));
    const auto path = root + "/one file.txt", other = root + "/two.txt";
    const auto project = root + "/views.mad-project";
    writeSample(project, "[Folders]\napp=.\n");
    // Keep horizontal scrolling valid at both windowed and full-screen widths.
    writeSample(path, "abcdefgh" + wxString('w', 300) + wxString('\n', 200));
    writeSample(other, "other\n");
    CHECK(frame.OpenProject(project));
    frame.OpenFile(path, true);
    auto *edit = g_ActiveMadEdit;
    edit->SetRecordCaretMovements(false);
    const auto id = edit->Document().Id();
    const auto size = edit->GetFileSize();
    for (int i = 0; i < 3; ++i) CHECK(frame.ExecuteCommand("menuAddView"));
    CHECK(edit->ViewCount() == 4 && !lookup("menuAddView").enabled);
    CHECK(frame.OpenedFileCount() == 1 && edit->GetFileSize() == size);
    for (int i = 0; i < 4; ++i)
    {
        auto view = edit->CaptureView();
        view.caret.pos = 2 * i;
        view.top = 10 * i;
        edit->Visit(view);
        edit->SwitchView();
    }
    edit->ProcessCommand('X');
    for (int i = 1; i < 4; ++i)
    {
        edit->SwitchView();
        CHECK(edit->GetCaretPosition() == 2 * i + 1 && edit->CaptureView().top == 10 * i);
    }
    CHECK(frame.ExecuteCommand("menuUndo") && !edit->IsModified());
    CHECK(frame.ExecuteCommand("menuRedo") && frame.ExecuteCommand("menuSave"));
    CHECK(edit->GetFileSize() == size + 1 && diskBytes(path).front() == 'X');
    edit->SetWordWrapMode(wwmNoWrap);
    auto active = edit->CaptureView();
    active.top = 15;
    active.horizontal = 20;
    edit->Visit(active);
    const auto positions = edit->ViewLayout();
    CHECK(!edit->RestoreViews("9,-1,1,0") && positions == edit->ViewLayout());
    CHECK(frame.ExecuteCommand("menuFocusMode") && frame.ExecuteCommand("menuFocusMode"));
    CHECK(edit->ViewCount() == 4 && frame.FindDocument(id) == edit);
    frame.OpenFile(other, true);
    auto *second = g_ActiveMadEdit;
    CHECK(frame.ExecuteCommand("menuGroupRight"));
    auto *book = wxDynamicCast(frame.FindWindow(MadEditFrame::ID_NOTEBOOK), wxAuiNotebook);
    CHECK(book->GetAllTabCtrls().size() == 2 && frame.OpenedFileCount() == 2);
    auto layout = frame.CaptureLayout();
    CHECK(!layout.empty() && layout.Contains("one file.txt"));
    frame.OpenFolder(root);
    CHECK(diskBytes(project) == "[Folders]\napp=.\n");
    CHECK(frame.ExecuteCommand("menuMergeGroups"));
    edit->SingleView();
    CHECK(book->GetAllTabCtrls().size() == 1);
    CHECK(frame.OpenProject(project));
    CHECK(book->GetAllTabCtrls().size() == 2 && edit->ViewCount() == 4);
    CHECK(edit->ViewLayout() == positions);
    CHECK(frame.ExecuteCommand("menuMergeGroups"));
    frame.SetPageFocus(GetIdByEdit(edit));
    edit->ProcessCommand('!');
    CHECK(g_ActiveMadEdit == edit);
    for (int n = 3; n > 0; --n)
    {
        CHECK(frame.ExecuteCommand("menuCloseView"));
        CHECK(g_ActiveMadEdit == edit && int(edit->ViewCount()) == n && edit->IsModified());
    }
    CHECK(frame.ExecuteCommand("menuUndo") && !edit->IsModified());
    CHECK(frame.ExecuteCommand("menuCloseView") && !frame.FindDocument(id));
    CHECK(g_ActiveMadEdit == second && frame.OpenedFileCount() == 1);
    frame.RestoreLayout(layout);
    CHECK(frame.OpenedFileCount() == 1 && book->GetAllTabCtrls().size() == 1);
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

static void testBuild()
{
    auto &frame = *g_MainFrame;
    auto &build = frame.Build();
    const auto home = wxGetCwd();
    const auto base = home + "/build project";
    const auto work = base + L"/工具/output";
    const auto project = base + "/sample.mad-project";
    const auto source = base + L"/src/中文 file.cpp";
    const auto other = base + L"/工具/other.cpp";
    CHECK(wxMkdir(base) && wxMkdir(base + "/src") && wxMkdir(base + L"/工具") && wxMkdir(work));
    writeSample(source, L"abc\n中文x\n");
    writeSample(other, "1234\n");
    writeSample(base + "/fixture.sh", wxString::FromUTF8(
        "set -eu\n"
        "test \"$2\" = '中文 file.cpp'\n"
        "test \"$3\" = 'a b'\n"
        "test \"$4\" = ';'\n"
        "test -f \"$1\"\n"
        "printf ran > marker\n"
        "printf 'ok\\n'\n"
        "printf '../../src/中文 file.cpp:2:3: error: test\\n' >&2\n"
        "printf '../other.cpp(1,2): error: test\\r\\n'\n"
        "printf 'last line'\n"
        "exit 7\n"));
    writeSample(base + "/wait.sh",
        "(sleep 1; printf stale > escaped) &\n"
        "printf 'waiting\\n'\n"
        "wait\n");
    writeSample(base + "/large.sh", "i=0; while [ $i -lt 5500 ]; do echo row; i=$((i+1)); done\n"
                                  "head -c 300000 /dev/zero\n");
    writeSample(project, wxString::FromUTF8(
        "[Folders]\napp=src\ntools=工具\n"
        "[Build]\nRoot=tools\nWorkingDir=output\nCommand=sh ../../fixture.sh ${file} ${file_name} 'a b' ;\n"
        "[Build:Success]\nCommand=printf 'hello world'\n"
        "[Build:Stop]\nRoot=tools\nWorkingDir=output\nCommand=sh ../../wait.sh\n"
        "[Build:Flood]\nCommand=sh large.sh\n"
        "[Build:Missing]\nCommand=missing-madedit-executable\n"
        "[Build:Invalid]\nRoot=absent\nCommand=echo ignored\n"
        "[Build:Bad quote]\nCommand=echo 'oops\n"
        "[Build:Bad directory]\nWorkingDir=missing\nCommand=touch unexpected\n"
        "[Build:Compiler]\nRoot=app\nCommand=g++ -fsyntax-only diagnostic.cpp\n"));
    auto text = [&] {
        auto *result = wxDynamicCast(frame.m_InfoNotebook->FindWindow("BuildOutput"), wxTextCtrl);
        return result ? result->GetValue() : wxString();
    };
    CHECK(frame.OpenProject(project));
    waitFolder();
    frame.OpenFile(source, true);
    auto *editor = g_ActiveMadEdit;
    editor->SetCaretPosition(0);
    editor->ProcessCommand('!');
    CHECK(!wxFileExists(work + "/marker") && !build.Running() && !lookup("menuBuildOutput").enabled);
    CHECK(!lookup("menuCancelBuild").enabled && !lookup("menuNextBuildError").enabled);
    struct Choose : wxModalDialogHook
    {
        int index = 0, seen = 0;
        bool cancel = true;
        wxString command;
        int Enter(wxDialog *dialog) override
        {
            CHECK(dialog->GetTitle() == "Build Project");
            auto *choice = wxDynamicCast(dialog->FindWindow("BuildTarget"), wxChoice);
            auto *info = wxDynamicCast(dialog->FindWindow("BuildCommand"), wxTextCtrl);
            CHECK(choice && choice->GetCount() == 9 && info && !info->IsEditable());
            choice->SetSelection(index);
            wxCommandEvent select(wxEVT_CHOICE, choice->GetId());
            choice->ProcessWindowEvent(select);
            command = info->GetValue();
            CHECK(dialog->FindWindow(wxID_OK)->IsEnabled() == (index != 5 && index != 6));
            ++seen;
            return cancel ? wxID_CANCEL : wxID_OK;
        }
    } hook;
    hook.Register();
    CHECK(frame.ExecuteCommand("menuBuild") && hook.seen == 1);
    CHECK(!build.Running() && !wxFileExists(work + "/marker"));
    CHECK(hook.command.Contains(work) && hook.command.Contains(source));
    hook.index = 5;
    CHECK(frame.ExecuteCommand("menuBuild") && !build.Running());
    hook.index = 6;
    CHECK(frame.ExecuteCommand("menuBuild") && !build.Running());
    hook.cancel = false;
    hook.index = 0;
    auto &keys = frame.Shortcuts();
    CHECK(keys.Save("project,text | Ctrl-K Ctrl-B | menuBuild").empty());
    auto key = [&](int code) {
        wxKeyEvent event(wxEVT_CHAR_HOOK);
        event.m_keyCode = code;
        event.SetControlDown(true);
        return keys.Handle(*editor, event);
    };
    CHECK(key('K') && key('B') && build.Running());
    CHECK(lookup("menuNextChange").keys.Index("F8") != wxNOT_FOUND);
    CHECK(lookup("menuPreviousChange").keys.Index("Shift-F8") != wxNOT_FOUND);
    CHECK(!frame.ExecuteCommand("menuBuild") && lookup("menuCancelBuild").enabled);
    CHECK(keys.Save("").empty());
    waitForUI([&] { return !build.Running(); });
    CHECK(wxGetCwd() == home && wxFileExists(work + "/marker"));
    CHECK(editor->IsModified() && diskBytes(source) == "abc\n中文x\n");
    CHECK(text().Contains("ok\n") && text().Contains("last line") && text().Contains("exit code 7"));
    CHECK(build.Count() == 2 && frame.ExecuteCommand("menuNextBuildError"));
    CHECK(g_ActiveMadEdit == editor && editor->GetCaretPosition() == 11);
    CHECK(frame.ExecuteCommand("menuNextBuildError"));
    CHECK(g_ActiveMadEdit->GetFileName() == other && g_ActiveMadEdit->GetCaretPosition() == 1);
    CHECK(frame.ExecuteCommand("menuPreviousBuildError") && g_ActiveMadEdit == editor);
    CHECK(frame.ExecuteCommand("menuShowFindInFilesResults") && frame.m_InfoNotebook->GetSelection() == 0);
    CHECK(frame.ExecuteCommand("menuBuildOutput") && frame.m_InfoNotebook->GetSelection() == 1);
    auto *output = wxDynamicCast(frame.m_InfoNotebook->FindWindow("BuildOutput"), wxTextCtrl);
    CHECK(output);
    output->SetInsertionPoint(output->XYToPosition(0, 3));
    wxKeyEvent enter(wxEVT_KEY_DOWN);
    enter.m_keyCode = WXK_RETURN;
    CHECK(output->ProcessWindowEvent(enter) && g_ActiveMadEdit->GetFileName() == other);
    CHECK(frame.ExecuteCommand("menuPreviousBuildError") && g_ActiveMadEdit == editor);
    auto run = [&](int index) {
        hook.index = index;
        CHECK(frame.ExecuteCommand("menuBuild"));
        waitForUI([&] { return !build.Running(); });
    };
    run(1);
    CHECK(!build.Count() && text().Contains("hello world") && text().Contains("Build succeeded."));
    run(4);
    CHECK(text().Contains("Cannot launch"));
    run(7);
    CHECK(!wxFileExists(base + "/unexpected") && !wxFileExists(home + "/unexpected"));
    CHECK(text().Contains("failed"));
    run(3);
    CHECK(text().size() < 30000 && text().Contains("truncated") && text().Contains("succeeded"));
    wxString compiler;
    if (wxFindFileInPath(&compiler, wxGetenv("PATH"), "g++"))
    {
        const auto fixture = base + "/src/diagnostic.cpp";
        writeSample(fixture, "int first;\n#error deliberate diagnostic\n");
        run(8);
        CHECK(text().Contains("deliberate diagnostic") && build.Count());
        CHECK(frame.ExecuteCommand("menuNextBuildError"));
        CHECK(g_ActiveMadEdit->GetFileName() == fixture);
        CHECK(g_ActiveMadEdit->GetLineByPos(g_ActiveMadEdit->GetCaretPosition()) == 1);
        frame.SetPageFocus(GetIdByEdit(editor));
    }
    auto start = [&] {
        hook.index = 2;
        CHECK(frame.ExecuteCommand("menuBuild"));
        waitForUI([&] { return text().Contains("waiting"); });
        CHECK(build.Running());
    };
    start();
    CHECK(frame.ExecuteCommand("menuCancelBuild") && !build.Running());
    CHECK(text().Contains("cancelled") && !lookup("menuCancelBuild").enabled);
    start();
    frame.OpenFolder(base);
    hook.Unregister();
    CHECK(!build.Running() && !build.Count() && !lookup("menuBuild").enabled);
    CHECK(!lookup("menuBuildOutput").enabled && frame.m_InfoNotebook->GetPageCount() == 1);
    wxStopWatch wait;
    waitForUI([&] { return wait.Time() > 1200; });
    CHECK(!wxFileExists(work + "/escaped") && text().empty());
    editor->Undo();
    CHECK(!editor->IsModified() && frame.ExecuteCommand("menuCloseAll"));
}

static void testExternalCommands()
{
    auto &frame = *g_MainFrame;
    auto &tools = frame.External();
    auto &keys = frame.Shortcuts();
    const auto feature = MadFeature::ExternalCommands;
    CHECK(!frame.Performance().Enabled(feature) && !lookup("menuConfigureExternal").enabled);
    CHECK(!tools.Save("bad").empty() && !frame.ExecuteCommand("external:Upper"));
    frame.ToggleFeature(feature);
    const auto defs = wxString::FromUTF8(
        "[Command:Upper]\nExecutable=tr\nArguments=a-z A-Z\nInput=Selection\nOutput=ReplaceSelection\nEncoding=UTF-8\n"
        "[Command:副本]\nExecutable=cat\nOutput=NewDocument\n"
        "[Command:Panel]\nExecutable=sh\nArguments=-c 'echo ignored >&2; cat'\nOutput=OutputPanel\n"
        "[Command:Fail]\nExecutable=sh\nArguments=-c 'echo partial; exit 8'\nOutput=ReplaceSelection\n"
        "[Command:Bad]\nExecutable=printf\nArguments='\\377'\nOutput=ReplaceSelection\n"
        "[Command:Empty]\nExecutable=true\nOutput=ReplaceSelection\n"
        "[Command:Null]\nExecutable=printf\nArguments='a\\000b'\nOutput=ReplaceSelection\n"
        "[Command:Lossy]\nExecutable=printf\nArguments=😀\nOutput=ReplaceSelection\n"
        "[Command:Flood]\nExecutable=head\nArguments=-c 262145 /dev/zero\nOutput=ReplaceSelection\n"
        "[Command:Timeout]\nExecutable=sleep\nArguments=3\nTimeout=50\nOutput=ReplaceSelection\n"
        "[Command:Slow]\nExecutable=sh\nArguments=-c 'sleep 0.2; echo stale'\nOutput=ReplaceSelection\n");
    struct Dialog : wxModalDialogHook
    {
        wxString rules;
        bool confirm = false;
        int runs = 0;
        int Enter(wxDialog *dialog) override
        {
            if (auto *box = wxDynamicCast(dialog->FindWindow("ExternalDefinitions"), wxTextCtrl))
            {
                box->ChangeValue(rules);
                return wxID_OK;
            }
            CHECK(dialog->GetTitle().StartsWith("Run External Command / "));
            ++runs;
            return confirm ? wxID_OK : wxID_CANCEL;
        }
    } hook;
    hook.rules = defs;
    hook.Register();
    CHECK(frame.ExecuteCommand("menuConfigureExternal") && !tools.Running());
    hook.Unregister();
    checkDefinitionReview("menuConfigureExternal", "ExternalDefinitions", "/ExternalCommands/Definitions");
    hook.Register();
    CHECK(!tools.Save(defs + "[Command:Upper]\nExecutable=cat\nOutput=OutputPanel").empty());
    CHECK(!tools.Save("[Command:bad]\nExecutable=cat\nOutput=WriteFile").empty());
    CHECK(!tools.Save(defs + "Timeout=60001").empty());
    CHECK(!tools.Save(defs + "Arguments=bad").empty());
    CHECK(!tools.Save("[Command:X]\nExecutable=cat\nArguments='oops\nOutput=NewDocument").empty());
    CHECK(!tools.Save("[Command:X]\nExecutable=cat\nOutput=OutputPanel\nInput=File").empty());
    const auto folder = wxGetCwd() + "/filter-project";
    CHECK(wxMkdir(folder));
    const auto project = folder + "/test.mad-project";
    writeSample(project, "[Folders]\napp=.\n[Command:Untrusted]\nExecutable=touch\nArguments=marker\nOutput=NewDocument\n");
    CHECK(frame.OpenProject(project));
    waitFolder();
    CHECK(!tools.Running() && !wxFileExists(folder + "/marker") && hook.runs == 0);
    frame.OpenFile({}, false);
    auto *edit = g_ActiveMadEdit;
    edit->SetRecordCaretMovements(false);
    edit->SetEncoding("BIG5");
    edit->SetText(L"x中文abz");
    auto text = [](MadEdit *e) { wxString value; e->GetText(value); return value; };
    auto select = [&] { edit->SetCaretPosition(7, 1, 7); };
    auto wait = [&] { waitForUI([&] { return !tools.Running(); }); };
    auto run = [&](const wxString &id) {
        CHECK(frame.ExecuteCommand("external:" + id) && tools.Running());
        CHECK(!frame.ExecuteCommand("external:Upper") && lookup("menuCancelExternal").enabled);
        wait();
    };
    select();
    CHECK(lookup("external:Upper").enabled && !frame.ExecuteCommand("external:Untrusted"));
    CHECK(frame.ExecuteCommand("external:Upper") && !tools.Running() && hook.runs == 1);
    hook.confirm = true;
    CHECK(keys.Save("text,selection | Ctrl-K Ctrl-B | external:Upper").empty());
    CHECK(!lookup("external:Upper").keys.empty());
    auto key = [&](int code) {
        wxKeyEvent event(wxEVT_CHAR_HOOK);
        event.m_keyCode = code;
        event.SetControlDown(true);
        return keys.Handle(*edit, event);
    };
    CHECK(key('K') && key('B') && tools.Running());
    wait();
    CHECK(text(edit) == L"x中文ABz" && edit->GetEncodingName() == "BIG5");
    edit->Undo();
    CHECK(text(edit) == L"x中文abz" && edit->GetSelectionSize() == 6);
    edit->Redo();
    CHECK(text(edit) == L"x中文ABz");
    edit->Undo();

    const auto revision = edit->Document().Version();
    for (auto name : {"Fail", "Bad", "Null", "Empty", "Lossy", "Flood", "Timeout"})
    {
        run(name);
        CHECK(edit->Document().Version() == revision && text(edit) == L"x中文abz");
    }
    CHECK(frame.GetStatusBar()->GetStatusText().Contains("timed out"));
    edit->SetReadOnly(true);
    CHECK(!lookup("external:Upper").enabled && !frame.ExecuteCommand("external:Upper"));
    run("Panel");
    auto *panel = wxDynamicCast(frame.m_InfoNotebook->FindWindow("ExternalOutput"), wxTextCtrl);
    CHECK(panel && !panel->IsEditable() && panel->GetValue() == L"中文ab");
    CHECK(frame.ExecuteCommand("menuExternalOutput"));
    edit->SetReadOnly(false);
    run(L"副本");
    CHECK(g_ActiveMadEdit != edit && g_ActiveMadEdit->GetEncodingName() == "UTF-8");
    CHECK(g_ActiveMadEdit->IsModified() && text(g_ActiveMadEdit) == L"中文ab");
    g_ActiveMadEdit->Undo();
    CHECK(frame.ExecuteCommand("menuClose") && g_ActiveMadEdit == edit);
    select();
    CHECK(frame.ExecuteCommand("external:Slow"));
    edit->SetCaretPosition(0);
    wait();
    CHECK(edit->Document().Version() == revision && text(edit) == L"x中文abz");
    select();
    CHECK(frame.ExecuteCommand("external:Slow"));
    edit->SetCaretPosition(3, 1, 3);
    CHECK(edit->GetSelectionSize() == 2);
    wait();
    CHECK(edit->Document().Version() == revision && text(edit) == L"x中文abz");
    select();
    CHECK(frame.ExecuteCommand("external:Slow"));
    edit->ProcessCommand('a');
    edit->Undo();
    select();
    wait();
    CHECK(edit->Document().Version() != revision && text(edit) == L"x中文abz");
    CHECK(frame.ExecuteCommand("external:Slow") && frame.ExecuteCommand("menuCancelExternal"));
    CHECK(!tools.Running() && frame.ExecuteCommand("external:Slow"));
    frame.ToggleFeature(feature);
    CHECK(!tools.Running() && !frame.m_InfoNotebook->FindWindow("ExternalOutput"));
    CHECK(!frame.ExecuteCommand("external:Upper") && !key('K'));
    frame.ToggleFeature(feature);
    CHECK(lookup("external:Upper").enabled && keys.Save("").empty());
    CHECK(edit->SetSelections({{{{1, 3}, false}, {{3, 5}, false}}}));
    CHECK(!frame.ExecuteCommand("external:Upper"));
    edit->CollapseSelections();
    for (const auto mode : {emHexMode, emColumnMode})
    {
        edit->SetEditMode(mode);
        select();
        CHECK(!frame.ExecuteCommand("external:Panel"));
        edit->SetEditMode(emTextMode);
    }
    select();
    const long limit = frame.m_Config->ReadLong("/MadEdit/MaxTextFileSize", 10000000);
    frame.m_Config->Write("/MadEdit/MaxTextFileSize", long(edit->GetFileSize()));
    frame.ApplyPerformance(frame.Performance());
    CHECK(!frame.ExecuteCommand("external:Upper"));
    frame.m_Config->Write("/MadEdit/MaxTextFileSize", limit);
    frame.ApplyPerformance(frame.Performance());
    select();
    CHECK(lookup("external:Upper").enabled);
    edit->SetText(L"中文a\r\nb");
    edit->SelectAll();
    run("Upper");
    CHECK(text(edit) == L"中文A\r\nB");
    edit->Undo();
    edit->Undo();
    CHECK(text(edit) == L"x中文abz");
    // The raw Big5 selection fits, but the UTF-8 sent to the tool would not.
    wxString large;
    for (int i = 0; i < 1024; ++i) large += wxString(L'甲', 96) + "\n";
    edit->SetText(large);
    edit->SelectAll();
    CHECK(edit->GetSelectionSize() < 262144 && !frame.ExecuteCommand("external:Upper"));
    CHECK(!tools.Running() && text(edit) == large);
    edit->Undo();
    select();
    CHECK(frame.ExecuteCommand("external:Slow") && tools.Running());
    frame.OpenFolder(folder);
    CHECK(!tools.Running());
    waitFolder();
    hook.Unregister();
    CHECK(text(edit) == L"x中文abz" && tools.Save("").empty());
    frame.ToggleFeature(feature);
    edit->Undo();
    CHECK(!edit->IsModified() && frame.ExecuteCommand("menuCloseAll"));
}

static void testManualExamples()
{
    auto &frame = *g_MainFrame;
    const auto base = wxGetCwd() + "/examples/";
    CHECK(frame.OpenProject(base + "demo.mad-project"));
    waitFolder();
    CHECK(frame.Project().roots.size() == 2 && !frame.Build().Running());
    frame.OpenFile(base + "data/stock.json", true);
    CHECK(g_ActiveMadEdit->GetTabColumns() == 4 && g_ActiveMadEdit->GetIndentColumns() == 4);

    // Exercise the real parser and preview without authorizing any sample program.
    struct Preview : wxModalDialogHook
    {
        bool seen = false;
        int Enter(wxDialog *dialog) override
        {
            auto *choice = wxDynamicCast(dialog->FindWindow("BuildTarget"), wxChoice);
            auto *info = wxDynamicCast(dialog->FindWindow("BuildCommand"), wxTextCtrl);
            CHECK(choice && choice->GetCount() == 2 && info);
            CHECK(info->GetValue().Contains("report.py"));
            choice->SetSelection(1);
            wxCommandEvent select(wxEVT_CHOICE, choice->GetId());
            choice->ProcessWindowEvent(select);
            CHECK(info->GetValue().Contains("stock.json") && info->GetValue().Contains("json.tool"));
            seen = true;
            return wxID_CANCEL;
        }
    } preview;
    preview.Register();
    CHECK(frame.ExecuteCommand("menuBuild") && preview.seen && !frame.Build().Running());
    preview.Unregister();
    frame.ToggleFeature(MadFeature::ExternalCommands);
    CHECK(frame.External().Save(wxString::FromUTF8(diskBytes(base + "commands.txt"))).empty());
    CHECK(frame.Shortcuts().Save(wxString::FromUTF8(diskBytes(base + "keys.txt"))).empty());
    g_ActiveMadEdit->SelectAll();
    CHECK(lookup("external:Format JSON").enabled && !frame.External().Running());
    CHECK(frame.Shortcuts().Save("").empty() && frame.External().Save("").empty());
    frame.ToggleFeature(MadFeature::ExternalCommands);
    CHECK(frame.ExecuteCommand("menuCloseAll"));
}

class IntegrationApp : public MadEditApp
{
public:
    int OnRun() override
    {
        int status = 0;
        try
        {
            CHECK(g_MainFrame->Performance().Selection() == MadPerformanceMode::Light);
            CHECK(g_MainFrame->Performance().Highlighting() == MadHighlightLevel::Basic);
            CHECK(!g_MainFrame->Watching() && !g_MainFrame->Changes()->Active());
            CHECK(!g_MainFrame->SymbolIndex().Pending());
            auto developer = g_MainFrame->Performance();
            developer.Select(MadPerformanceMode::Developer);
            g_MainFrame->ApplyPerformance(developer);
            if (wxGetenv("MADEDIT_SYNTAX_EXTRA"))
            {
                MadSyntaxTest::measureSwitchingAndInput();
                CallAfter([] { g_MainFrame->Close(); });
                return wxApp::OnRun();
            }
            if (wxGetenv("MADEDIT_SYNTAX_CASES"))
            {
                MadSyntaxTest::fixtures();
                if (wxFileExists("binary.plist"))
                {
                    MadSyntaxTest::highlightingLevels();
                    MadSyntaxTest::highlightingOverrides();
                    MadSyntaxTest::highlightingOff();
                    MadSyntaxTest::highlightingWrapChange();
                    MadSyntaxTest::incrementalPaint();
                    MadSyntaxTest::embedded();
                    MadSyntaxTest::inheritedEditing();
                    MadSyntaxTest::inheritedPalettes(false);
                    MadSyntaxTest::scriptPreferences();
                    MadSyntaxTest::inheritedPalettes(true);
                }
                CallAfter([] { g_MainFrame->Close(); });
                return wxApp::OnRun();
            }
            testDesktopIcon();
            MadSyntaxTest::run();
            testTasks();
            testBindings();
            testMenuGroups();
            testCommands();
            testQuickPanel();
            testDocument();
            testTrimOnSave();
            testAnchors();
            MadRegionTest::run();
            MadRegionTest::edits();
            testHistory();
            testNavigation();
            testGoto();
            testRecentPreviews();
            testBookmarks();
            testSearchScan();
            testLiveSearch();
            testFindAll();
            testSelectionLines();
            testTemplates();
            testFolds();
            testMacros();
            testSymbols();
            testDiff();
            testWorkspace();
            testSideBar();
            testTreeDiff();
            testSymbolIndex();
            testDefinition();
            testQualifiedMethods();
            testReferences();
            testScriptNavigation();
            testWorkspaceMonitor();
            testSplitView();
            testGitStatus();
            testGitSidebar();
            testIncrementalDiff();
            testChangeActions();
            testVersionComparison();
            testMinimap();
            testColourMinimap();
            testDarkTheme();
            testFullScreen();
            testFocusMode();
            testPerformanceLifecycle();
            testPerformanceOptions();
            testProjects();
            testMultipleRoots();
            testWorkspaceSearch();
            testEditingSettings();
            testInheritedOptions();
            testUnsavedOptions();
            testPreferenceNavigation();
            testPreferenceResets();
            testSchemeReview();
            testDisplayPreferences();
            testIndentationCommands();
            testApplyReview();
            testTrimOptions();
            testContextShortcuts();
            testCompletions();
            testSavedEditing();
            testAutoFolding();
            testViewGroups();
            testBuild();
            testExternalCommands();
            testManualExamples();
        }
        catch (const std::exception &error)
        {
            fprintf(stderr, "Integration test failed: %s\n", error.what());
            status = 1;
            return status;
        }
        CallAfter([] { g_MainFrame->Close(); });
        wxApp::OnRun();
        return status;
    }
};

wxIMPLEMENT_APP(IntegrationApp);
