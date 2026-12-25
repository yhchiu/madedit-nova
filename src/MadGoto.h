#ifndef MADEDIT_GOTO_H
#define MADEDIT_GOTO_H

#include "MadNavigation.h"
#include "MadEdit/MadMatches.h"
#include "MadQuickPanel.h"
#include "MadSymbolIndex.h"

class MadEdit;
class MadEditFrame;

struct MadGotoQuery
{
    wxString file;
    int line = 0;
    bool valid = true;

    static MadGotoQuery Parse(wxString input)
    {
        input.Trim().Trim(false);
        const int colon = input.Find(':', true);
        if (colon == wxNOT_FOUND || (colon == 1 && wxIsalpha(input[0])))
        {
            // A drive prefix is not a suffix, but B:42 is a file query.
            if (colon != 1 || input.size() == 2 || input[2] == '/' || input[2] == '\\')
                return {input};
        }
        const auto line = MadParseLine(input.Mid(colon + 1));
        if (!line || *line <= 0) return {input, 0, false};
        return {input.Left(colon).Trim(), *line};
    }
};

// Further sources can add workspace paths or specialize prefixed queries.
class MadGotoSource : public MadQuickSource
{
public:
    enum class Mode { Anything, Project, Definition, References };
    explicit MadGotoSource(MadEditFrame &frame, Mode mode = Mode::Anything);
    void RunSymbolLookup();
    ~MadGotoSource() override;
    MadQuickCandidates Query(const wxString &input) override;
    void Preview(const wxString &id) override;
    bool Validate(const wxString &id) override { return Current(id); }
    void Confirm(const wxString &id) override;
    void Cancel() override;
    bool Pending() const override { return scanning || (savedMarks && scan.state == MadScanState::Pending); }
    int PollInterval() const override { return scanning ? 80 : 1; }
    bool Changed() const override;
    bool RetryPreview() const override { return retry; }
    wxString Status() const override { return status; }

protected:
    MadEditFrame &frame;
    const MadViewState origin;
    std::map<wxString, MadViewState> targets;
    void AddFile(MadQuickCandidates &result, const wxString &path, int line);

private:
    const Mode mode;
    bool reliable = false;
    bool ReadSymbols();
    MadQuickCandidates LookupSymbol(const wxString &filter);
    void AddSymbol(MadQuickCandidates &result, const MadSymbolHit &hit, bool candidate = false);
    std::vector<MadSymbolHit> Named(const std::string &name, bool references);
    bool indexing = false;
    std::optional<uint64_t> manualIndex;
    void PrepareIndex();
    uint64_t indexVersion = 0;
    std::map<wxString, MadSymbolRevision> revisions;
    bool Current(const wxString &id);
    MadQuickCandidates Project(const wxString &file, const wxString &filter);
    bool retry = false;
    bool scanning = false;
    uint64_t folderVersion = 0;
    const int previousPage;
    std::optional<MadViewState> saved;
    MadEdit *temporary = nullptr;
    wxString status;
    void Restore();
    MadMatchScan scan;
    std::optional<MadTextMarks> savedMarks;
    MadQuickCandidates Search(const wxString &text);
    void RestoreSearch();
    std::optional<MadSymbols> symbols;
    uint64_t symbolVersion = 0;
    wxString symbolEncoding;
    MadSymbols::Language language = MadSymbols::Language::Unsupported;
    bool SymbolsCurrent() const;
    MadQuickCandidates Symbols(const wxString &filter);
};

#endif
