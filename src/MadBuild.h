#ifndef MADEDIT_BUILD_H
#define MADEDIT_BUILD_H

#include "MadTasks.h"
#include <wx/string.h>

class MadEditFrame;
class wxTextCtrl;

class MadBuild
{
public:
    MadBuild(MadEditFrame &frame, MadTaskQueue &tasks) : frame(frame), tasks(tasks) {}
    void BindCommands();
    void Reset();
    bool Running() const { return request.Pending(); }
    size_t Count() const { return diagnostics.size(); }

private:
    struct Diagnostic { wxString path; int line, column, row; };
    MadEditFrame &frame;
    MadTaskQueue &tasks;
    MadRequest request;
    wxTextCtrl *output = nullptr;
    std::vector<Diagnostic> diagnostics;
    int current = -1, rows = 0;
    bool truncated = false;
    wxString directory;
    std::string pending;

    void Choose();
    void Start(const std::vector<std::string> &args, const wxString &cwd, const wxString &name);
    void Show();
    void Append(const std::string &bytes, bool finish);
    void Finish(const wxString &message);
    void Visit(int index);
    void VisitRow(long row);
};

#endif
