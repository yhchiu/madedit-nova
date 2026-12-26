#ifndef MADEDIT_EXTERNAL_COMMANDS_H
#define MADEDIT_EXTERNAL_COMMANDS_H

#include "MadTasks.h"
#include <wx/string.h>
#include <map>

class MadEditFrame;
class wxTextCtrl;
struct MadCommandInfo;

// User-defined selection filters. The project never supplies commands.
class MadExternalCommands
{
public:
    MadExternalCommands(MadEditFrame &frame, MadTaskQueue &tasks) : frame(frame), tasks(tasks) {}
    void BindCommands();
    void Reset();
    bool Running() const { return request.Pending(); }
    bool Available(const wxString &id);
    void Append(std::vector<MadCommandInfo> &items);
    bool Run(const wxString &id);
    wxString Save(const wxString &text);

private:
    enum class Destination { Replace, Document, Panel };
    struct Command
    {
        std::vector<std::string> args;
        Destination destination = Destination::Replace;
        long timeout = 5000;
    };
    using Commands = std::map<wxString, Command>;
    MadEditFrame &frame;
    MadTaskQueue &tasks;
    MadRequest request;
    wxTextCtrl *output = nullptr;
    Commands commands;
    wxString source;
    bool loaded = false;

    bool Enabled() const;
    void Load();
    static wxString Parse(const wxString &text, Commands &result);
    void Configure();
    void Choose();
    void ShowOutput();
    void Deliver(Destination destination, const wxString &text);
};

#endif
