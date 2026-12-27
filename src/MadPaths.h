#ifndef MADEDIT_PATHS_H
#define MADEDIT_PATHS_H

#include <wx/arrstr.h>

// Resolve once at startup, before file dialogs can change the working directory.
// All directory getters include the final native separator.
class MadPaths
{
public:
    static const MadPaths &Get();
    explicit MadPaths(const wxString &resources);

    bool IsPortable() const { return portable; }
    const wxString &ConfigDir() const { return config; }
    const wxString &DataDir() const { return data; }
    const wxString &StateDir() const { return state; }
    const wxString &CacheDir() const { return cache; }
    const wxString &RuntimeDir() const { return runtime; }
    const wxString &ResourceDir() const { return resources; }
    wxString ConfigFile() const { return config + "madedit-nova.cfg"; }
    const wxString &SystemConfigFile() const { return systemConfig; }
    const wxArrayString &SystemDataDirs() const { return systemData; }

    // On failure, report the path that could not be prepared.
    bool Prepare(wxString &error) const;

private:
    wxString resources, config, data, state, cache, runtime, systemConfig;
    wxArrayString systemData;
    bool portable;
};

#endif
