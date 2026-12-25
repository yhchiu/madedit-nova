#ifndef MAD_DISPLAY_H
#define MAD_DISPLAY_H

#include <wx/timer.h>

class MadEditFrame;
class MadMinimap;

enum
{
    menuMinimap = 3300,
    menuDarkTheme
};

class MadDisplay : public wxEvtHandler
{
    MadEditFrame &frame;
    MadMinimap *minimap;
    wxTimer timer{this};
    bool enabled;
    void SyncMinimap();
    void ApplyTheme(bool dark);
public:
    explicit MadDisplay(MadEditFrame &owner);
    static void NativeTheme(bool dark);
    static void PanelColours(wxWindow &window);
    void Stop();
};

#endif
