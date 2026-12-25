#ifndef MAD_SHORTCUTS_H
#define MAD_SHORTCUTS_H

#include "MadEdit/MadDocument.h"
#include "MadEdit/MadEditCommand.h"
#include <wx/timer.h>
#include <chrono>
#include <optional>

class MadEditFrame;
class MadEdit;

class MadShortcuts : private wxTimer
{
public:
    explicit MadShortcuts(MadEditFrame &owner) : frame(owner) {}
    void Show();
    void Reload();
    wxString Save(const wxString &text);
    void Cancel();
    bool Pending() const { return prefix != 0; }
    bool Handle(MadEdit &editor, const wxKeyEvent &event);
    void AppendKeys(const wxString &id, wxArrayString &keys) const;

    // No match, prefix (empty string), or the stable command ID.
    std::optional<wxString> Lookup(MadEdit &editor, MadEditShortCut first, MadEditShortCut second) const;

private:
    struct Context
    {
        unsigned flags = 0;
        wxString syntax;
        bool Parse(const wxString &text);
        bool Overlaps(const Context &other) const;
        bool Matches(const Context &active) const;
    };
    struct Rule
    {
        Context when;
        MadEditShortCut second = 0;
        wxString command, label;
        int line = 0;
    };
    using Table = std::map<MadEditShortCut, std::vector<Rule>>;
    using Clock = std::chrono::steady_clock;
    MadEditFrame &frame;
    Table table;
    wxString source, warning, hint, previous;
    MadEditShortCut prefix = 0;
    MadDocumentId document = 0;
    Context initial;
    Clock::time_point deadline;

    wxString Compile(const wxString &text, Table &result) const;
    Context Current(MadEdit &editor) const;
    void Notify() override { Cancel(); }
};

#endif
