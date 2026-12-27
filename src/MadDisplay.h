#ifndef MAD_DISPLAY_H
#define MAD_DISPLAY_H

#include "MadEdit/MadDocument.h"
#include <array>
#include <optional>
#include <wx/timer.h>
#include <wx/gdicmn.h>

class MadEditFrame;
class MadMinimap;
class MadEdit;

enum
{
    menuMinimap = 3300,
    menuDarkTheme,
    menuFullScreen,
    menuFocusMode,
    menuHighContrast
};

class MadDisplay : public wxEvtHandler
{
public:
    enum { Numbers, Endings, Tabs, Spaces, ActiveLine, Braces, Fixed, Wrap, Spacing, FieldCount };
    struct Field { const char *key, *label; long fallback; };
    using Overrides = std::array<std::optional<long>, FieldCount>;
    struct View
    {
        std::array<long, FieldCount> defaults{};
        Overrides local{};
    };
    static const Field &Describe(size_t field);
    View Preferences(MadEdit *editor) const;
    void Commit(MadEdit *editor, const View &draft);
    void ChangeView(MadEdit &editor, size_t field, long value);
    void Forget(MadDocumentId id) { overrides.erase(id); }
    void SetTheme(bool dark, bool contrast);
    bool MinimapEnabled() const { return enabled; }
    void SetMinimap(bool show);
private:
    std::map<MadDocumentId, Overrides> overrides;
    MadEditFrame &frame;
    MadMinimap *minimap;
    wxTimer timer{this};
    bool enabled;
    void SyncMinimap();
    void ApplyTheme(bool dark, bool contrast = false);
    wxRect windowed;
    bool maximized = false;
    bool FullScreen(bool show);
    struct Layout
    {
        bool fullscreen, menu, toolbar, status, sidebar, results;
    } previous{};
    bool focused = false;
    void FocusMode(bool show);
public:
    explicit MadDisplay(MadEditFrame &owner);
    static void NativeTheme(bool dark);
    static void PanelColours(wxWindow &window);
    bool InFocusMode() const { return focused; }
    void RefreshMinimap();
    void Edited(const MadDocumentChange &change);
    size_t CachedRows() const;
    bool HasColour(int row, const wxColour &colour) const;
    void Stop();
};

#endif
