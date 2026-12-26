#ifndef MAD_DISPLAY_H
#define MAD_DISPLAY_H

#include <wx/timer.h>
#include <wx/gdicmn.h>

class MadEditFrame;
class MadMinimap;
struct MadDocumentChange;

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
