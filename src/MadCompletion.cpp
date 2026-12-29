#include "MadScriptSyntax.h"
#include "MadCompletion.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include <wx/popupwin.h>
#include <wx/stattext.h>
#include <set>

extern MadEdit *g_ActiveMadEdit;

namespace
{
bool Eligible(MadEditFrame &frame, MadEdit &editor)
{
    return editor.GetEditMode() == emTextMode &&
           frame.Performance().AllowsText(editor.GetFileSize(), editor.IsTextFile(), false, 4 * 1024 * 1024);
}

wxString PathKey(const wxString &path)
{
#ifdef __WXMSW__
    return path.Lower();
#else
    return path;
#endif
}
}

MadCompletion::~MadCompletion() { Cancel(); }

void MadCompletion::Cancel()
{
    if (!id) return;
    Stop();
    id = 0;
    cached = false;
    words.clear();
    if (popup)
    {
        popup->Hide();
        popup->Destroy();
        popup = nullptr;
        label = nullptr;
    }
}

void MadCompletion::Capture(MadEdit &editor)
{
    id = editor.Document().Id();
    version = editor.Document().Version();
    caret = editor.GetCaretPosition();
    syntax = editor.GetSyntaxTitle();
    workspace = frame.Workspace().Version();
    index = frame.SymbolIndex().Version();
}

bool MadCompletion::Current(MadEdit &editor) const
{
    return id == editor.Document().Id() && version == editor.Document().Version() &&
           caret == editor.GetCaretPosition() && syntax == editor.GetSyntaxTitle() &&
           editor.GetEditMode() == emTextMode && !editor.IsReadOnly() &&
           !editor.IsSelected() && !editor.MultipleSelections() &&
           workspace == frame.Workspace().Version() && index == frame.SymbolIndex().Version();
}

void MadCompletion::CollectExternal(MadEdit &editor, const wxString &prefix)
{
    // Prefer unsaved buffers. Never call symbol navigation here: it may
    // read a snapshot or verify a file on disk.
    std::set<wxString> open;
    const int count = frame.OpenedFileCount();
    int remaining = 8;
    for (int i = 0; i < std::min(64, count); ++i)
    {
        auto &other = *frame.EditorAt(i);
        open.insert(PathKey(other.GetFileName()));
        if (&other == &editor || !remaining || !MadSharedWords(other.GetSyntaxTitle(), syntax) || !Eligible(frame, other))
            continue;
        other.CollectWords(prefix, 4096, 80, words);
        --remaining;
    }
    const auto &symbols = frame.SymbolIndex();
    const auto language = MadSymbolIndex::LanguageFor(editor.GetFileName());
    if (count > 64 || !frame.Performance().Enabled(MadFeature::BackgroundIndex) ||
        symbols.Pending() || language == MadSymbols::Language::Unsupported ||
        frame.Workspace().Relative(editor.GetFileName()).empty()) return;
    const std::string needle = prefix.utf8_string();
    size_t files = 0, candidates = 0;
    for (const auto &entry : symbols.disk)
    {
        if (++files > 512 || words.size() >= 1000 || candidates >= 2048) break;
        const auto &file = *entry.second;
        if (open.count(PathKey(file.path)) || MadSymbolIndex::LanguageFor(file.path) != language ||
            file.disk.size > size_t(MadSymbolIndex::Limit(frame))) continue;
        auto it = std::lower_bound(file.definitions.begin(), file.definitions.end(), needle,
            [](const MadSymbol &symbol, const std::string &key) { return symbol.name < key; });
        for (; it != file.definitions.end() && words.size() < 1000 && candidates < 2048; ++it)
        {
            ++candidates;
            if (it->name.compare(0, needle.size(), needle)) break;
            if (it->name.size() > needle.size() && it->name.size() <= 128)
            {
                const auto name = wxString::FromUTF8(it->name);
                words.emplace(name, name);
            }
        }
    }
}

MadCompletion::Words MadCompletion::Query(MadEdit &editor, wxFileOffset &from, bool live)
{
    const auto &options = frame.Performance();
    const bool cross = options.Enabled(MadFeature::CrossFileCompletion);
    from = editor.GetCaretPosition();
    if ((!cross && !options.Enabled(MadFeature::LiveCompletion)) || !Eligible(frame, editor))
        return live ? Words{} : editor.Completions(false, from);
    if (live && !options.Enabled(MadFeature::LiveCompletion)) return {};
    if (cached && live == automatic && Current(editor))
    {
        from = start;
        return words;
    }
    Cancel();
    if (editor.IsReadOnly() || editor.IsSelected() || editor.MultipleSelections()) return {};
    const auto prefix = editor.CompletionPrefix(from);
    if (live && (prefix.size() < 2 || !editor.m_Fields.empty())) return {};
    Capture(editor);
    start = from;
    automatic = live;
    editor.CollectWords(prefix, live ? 16384 : 256 * 1024, live ? 200 : 2000, words);
    if (cross && !prefix.empty()) CollectExternal(editor, prefix);
    cached = true;
    return words;
}

void MadCompletion::Typed(MadEdit &editor)
{
    if (&editor != g_ActiveMadEdit || !frame.Performance().Enabled(MadFeature::LiveCompletion)) return;
    Cancel();
    if (!Eligible(frame, editor) || frame.Previewing() || editor.IsReadOnly() ||
        editor.IsSelected() || editor.MultipleSelections() || !editor.m_Fields.empty()) return;
    Capture(editor);
    StartOnce(180);
}

void MadCompletion::Notify()
{
    auto *editor = g_ActiveMadEdit;
    if (!editor || wxWindow::FindFocus() != editor || !Current(*editor)) { Cancel(); return; }
    wxFileOffset from;
    if (Query(*editor, from, true).empty()) return;
    selected = 0;
    Display(*editor);
}

void MadCompletion::Display(MadEdit &editor)
{
    if (!popup)
    {
        popup = new wxPopupWindow(&frame, wxBORDER_SIMPLE);
        label = new wxStaticText(popup, wxID_ANY, "", wxPoint(5, 3), wxDefaultSize, wxST_NO_AUTORESIZE);
    }
    wxString list;
    size_t i = 0, first = selected / 8 * 8;
    for (const auto &word : words)
    {
        if (i >= first + 8) break;
        if (i >= first)
        {
            if (!list.empty()) list += '\n';
            list += (i == selected ? "> " : "   ") + word.first.Left(60);
        }
        ++i;
    }
    label->SetLabelText(list);
    label->SetSize(label->GetBestSize());
    popup->SetClientSize(label->GetSize() + wxSize(10, 6));
    const auto rect = editor.GetInputMethodCursorRect();
    popup->Position(editor.ClientToScreen(rect.GetPosition()), rect.GetSize());
    popup->Show();
}

bool MadCompletion::Handle(MadEdit &editor, const wxKeyEvent &event)
{
    if (!popup && !Pending()) return false;
    const int key = event.GetKeyCode();
    if (key == WXK_SHIFT) return false;
    if (!Current(editor) || event.HasAnyModifiers()) { Cancel(); return false; }
    if (key == WXK_ESCAPE) { Cancel(); return true; }
    if (popup && (key == WXK_UP || key == WXK_DOWN))
    {
        selected = (selected + (key == WXK_UP ? words.size() - 1 : 1)) % words.size();
        Display(editor);
        return true;
    }
    if (popup && (key == WXK_TAB || key == WXK_RETURN || key == WXK_NUMPAD_ENTER))
    {
        const auto word = std::next(words.begin(), selected)->second;
        Cancel();
        editor.ExpandTemplate(start, word, false);
        return true;
    }
    Cancel();
    return false;
}
