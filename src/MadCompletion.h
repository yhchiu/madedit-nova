#ifndef MAD_COMPLETION_H
#define MAD_COMPLETION_H

#include "MadEdit/MadDocument.h"
#include <wx/timer.h>

class MadEdit;
class MadEditFrame;
class wxPopupWindow;
class wxStaticText;

// One debounced query for the foreground editor. No worker, temporary
// project index or filesystem query is started by a completion.
class MadCompletion : private wxTimer
{
public:
    using Words = std::map<wxString, wxString>;
    explicit MadCompletion(MadEditFrame &owner) : frame(owner) {}
    ~MadCompletion() override;
    Words Query(MadEdit &editor, wxFileOffset &from, bool live = false);
    void Typed(MadEdit &editor);
    void Cancel();
    bool Handle(MadEdit &editor, const wxKeyEvent &event);
    bool Pending() const { return IsRunning(); }
    bool Visible() const { return popup != nullptr; }
    bool Cached() const { return cached; }

private:
    MadEditFrame &frame;
    MadDocumentId id = 0;
    uint64_t version = 0, workspace = 0, index = 0;
    wxFileOffset caret = 0, start = 0;
    wxString syntax;
    Words words;
    bool cached = false, automatic = false;
    wxPopupWindow *popup = nullptr;
    wxStaticText *label = nullptr;
    size_t selected = 0;
    void Capture(MadEdit &editor);
    bool Current(MadEdit &editor) const;
    void CollectExternal(MadEdit &editor, const wxString &prefix);
    void Notify() override;
    void Display(MadEdit &editor);
};

#endif
