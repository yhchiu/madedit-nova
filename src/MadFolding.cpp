#include "MadFolding.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include <algorithm>
#include <string_view>

extern MadEdit *g_ActiveMadEdit;

namespace
{
constexpr long MaxBytes = 1024 * 1024;
constexpr int MaxLines = 50000;
constexpr int MaxNesting = 4096;

struct Line
{
    std::string_view text;
    int indent = -1, opens = 0, closes = 0;
    bool inComment = false, outComment = false;

    void Parse(int columns, bool braces)
    {
        int depth = 0;
        bool comment = inComment;
        char quote = 0;
        for (size_t i = 0; i < text.size(); ++i)
        {
            const char c = text[i], next = i + 1 < text.size() ? text[i + 1] : 0;
            if (indent < 0)
            {
                if (c == ' ') { ++depth; continue; }
                if (c == '\t') { depth += columns - depth % columns; continue; }
                indent = depth;
                if (!braces) break;
            }
            if (comment)
            {
                if (c == '*' && next == '/') { comment = false; ++i; }
            }
            else if (quote)
            {
                if (c == '\\') ++i;
                else if (c == quote) quote = 0;
            }
            else if (c == '/' && next == '/') break;
            else if (c == '/' && next == '*') { comment = true; ++i; }
            else if (c == '\'' || c == '"' || c == '`') quote = c;
            else if (c == '{' || c == '[') ++opens;
            else if (c == '}' || c == ']')
            {
                if (opens) --opens;
                else ++closes;
            }
        }
        outComment = comment;
    }
};
}

// Line views always point into this result's own normalized snapshot.
// Reuse lexical summaries across edits, including a suffix shifted by
// inserted or deleted lines. Rebuild the nesting relationships separately.
struct MadFolding::Analysis
{
    std::string source;
    std::vector<Line> lines;
    std::vector<int> ends;
    uint64_t version = 0;
    size_t parsed = 0;

    MadTaskStatus Build(const MadTask &task, const Analysis *old, int columns, bool braces,
                        const std::string &encoding, int count)
    {
        if (task.Cancelled()) return MadTaskStatus::Cancelled;
        const auto width = MadSymbols::NormalizeSource(source, encoding);
        if (!width) return MadTaskStatus::Failed;
        const std::string_view text(source);
        size_t offset = bomBytes / width;
        if (offset > text.size()) return MadTaskStatus::Failed;
        lines.reserve(count);
        ends.assign(count, -1);
        std::vector<int> parents, brackets;
        int previous = -1;
        auto close = [&](int depth) {
            while (!parents.empty() && lines[parents.back()].indent >= depth)
            {
                const int header = parents.back();
                parents.pop_back();
                if (previous > header && ends[header] < 0) ends[header] = previous;
            }
        };
        for (int i = 0; i < count; ++i)
        {
            if (task.Cancelled()) return MadTaskStatus::Cancelled;
            auto end = text.find_first_of("\r\n", offset);
            if (end == std::string_view::npos) end = text.size();
            const auto content = text.substr(offset, end - offset);
            offset = end;
            if (offset < text.size() && text[offset] == '\r') ++offset;
            if (offset < text.size() && text[offset] == '\n') ++offset;
            const bool comment = i && lines.back().outComment;
            const Line *same = nullptr;
            if (old)
            {
                for (int j : {i, i + int(old->lines.size()) - count})
                    if (j >= 0 && j < int(old->lines.size()) &&
                        old->lines[j].inComment == comment && old->lines[j].text == content)
                    {
                        same = &old->lines[j];
                        break;
                    }
            }
            lines.push_back(same ? *same : Line{});
            auto &line = lines.back();
            line.text = content;
            if (!same)
            {
                line.inComment = comment;
                line.Parse(columns, braces);
                ++parsed;
            }
            if (line.indent < 0) continue;
            close(line.indent);
            parents.push_back(i);
            previous = i;
            for (int j = 0; j < line.closes && !brackets.empty(); ++j)
            {
                int header = brackets.back();
                brackets.pop_back();
                if (i > header + 1) ends[header] = i - 1;
            }
            if (brackets.size() + line.opens > MaxNesting) return MadTaskStatus::Limit;
            brackets.insert(brackets.end(), line.opens, i);
        }
        close(0);
        return offset == text.size() ? MadTaskStatus::Ok : MadTaskStatus::Failed;
    }
    size_t bomBytes = 0;
};

bool MadFolding::Eligible(MadEdit *editor) const
{
    return frame.Performance().Enabled(MadFeature::AutoFold) && editor &&
           editor->GetEditMode() == emTextMode && editor->GetLineCount() <= MaxLines &&
           frame.Performance().AllowsText(editor->GetFileSize(), editor->IsTextFile(), false, MaxBytes);
}

bool MadFolding::Current(MadEdit &editor) const
{
    return id == editor.Document().Id() && version == editor.Document().Version() &&
           columns == editor.GetTabColumns() && syntax == editor.GetSyntaxTitle() &&
           encoding == editor.GetEncodingName();
}

void MadFolding::StopAnalysis()
{
    if (!id) return;
    Stop();
    request.Cancel();
    cache.reset();
    id = 0;
}

void MadFolding::Refresh()
{
    auto *editor = g_ActiveMadEdit;
    if (!Eligible(editor))
    {
        const bool repaint = cache && editor && id == editor->Document().Id();
        StopAnalysis();
        if (repaint) editor->RefreshFoldHints();
        return;
    }
    if (Current(*editor)) return;
    request.Cancel();
    if (id != editor->Document().Id() || syntax != editor->GetSyntaxTitle() ||
        columns != editor->GetTabColumns() || encoding != editor->GetEncodingName())
        cache.reset();
    id = editor->Document().Id();
    version = editor->Document().Version();
    syntax = editor->GetSyntaxTitle();
    encoding = editor->GetEncodingName();
    columns = editor->GetTabColumns();
    StartOnce(250);
}

void MadFolding::Notify()
{
    auto *editor = g_ActiveMadEdit;
    if (!Eligible(editor) || !Current(*editor)) { Refresh(); return; }
    MadDocumentSnapshot snapshot;
    if (editor->ReadSnapshot(MaxBytes, snapshot) != MadReadResult::Success)
    {
        StartOnce(250);
        return;
    }
    auto result = std::make_shared<Analysis>();
    result->version = snapshot.version;
    result->source.assign(snapshot.bytes.begin(), snapshot.bytes.end());
    result->bomBytes = size_t(editor->LineStart(0));
    bool braces = syntax == "C/C++" || syntax == "JavaScript" || syntax == "Java" ||
                  syntax == "JSON" || syntax == "JSONC" || syntax == "C#" || syntax == "TypeScript" ||
                  syntax == "JSX" || syntax == "TSX";
    const auto status = tasks.Submit(request, 8 * 1024 * 1024,
        [result, old = cache, width = columns, braces, name = encoding.utf8_string(),
         count = editor->GetLineCount()](const MadTask &task) {
            return result->Build(task, old.get(), std::max(1, width), braces, name, count);
        }, [this, result](MadTaskStatus state) {
            auto *active = g_ActiveMadEdit;
            if (!Eligible(active) || !Current(*active)) { Refresh(); return; }
            if (state == MadTaskStatus::Ok) cache = result;
            else cache.reset();
            active->RefreshFoldHints();
        }, {}, MadTaskPriority::Background);
    if (status == MadTaskStatus::Limit) StartOnce(500);
}

int MadFolding::EndLine(MadEdit &editor, int header) const
{
    if (!cache || id != editor.Document().Id() || cache->version != editor.Document().Version() ||
        header < 0 || header >= int(cache->ends.size())) return -1;
    return cache->ends[header];
}

size_t MadFolding::ParsedLines() const
{
    return cache ? cache->parsed : 0;
}
