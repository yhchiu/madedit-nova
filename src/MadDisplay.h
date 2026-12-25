#ifndef MAD_DISPLAY_H
#define MAD_DISPLAY_H

#include <wx/timer.h>

class MadEditFrame;
class MadMinimap;

enum
{
    menuMinimap = 3300
};

class MadDisplay : public wxEvtHandler
{
    MadEditFrame &frame;
    MadMinimap *minimap;
    wxTimer timer{this};
    bool enabled;
    void SyncMinimap();
public:
    explicit MadDisplay(MadEditFrame &owner);
    void Stop();
};

#endif
