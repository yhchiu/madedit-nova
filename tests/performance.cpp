// Runs only under tests/performance.py with a fresh profile and synthetic files.
#include "MadEditApp.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <stdexcept>
#include <unistd.h>

extern MadEdit *g_ActiveMadEdit;

namespace
{
using Clock = std::chrono::steady_clock;
double Elapsed(Clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

void Check(bool ok)
{
    if (!ok) throw std::runtime_error("invalid benchmark fixture");
}

template<typename F>
void Measure(const char *name, F run, int count = 7, int percentile = 50)
{
    std::vector<double> times;
    run();
    for (int i = 0; i < count; ++i)
    {
        auto start = Clock::now();
        run();
        times.push_back(Elapsed(start));
    }
    std::sort(times.begin(), times.end());
    printf("%s %.4f\n", name, times[(count * percentile - 1) / 100]);
}

void Workloads()
{
    long total, resident;
    Check(bool(std::ifstream("/proc/self/statm") >> total >> resident));
    printf("rss_mib %.3f\n", double(resident) * sysconf(_SC_PAGESIZE) / 1048576);
    const auto start = Clock::now();
    auto cpu = std::clock();
    while (Elapsed(start) < 3400)
    {
        wxTheApp->Yield(true);
        wxMilliSleep(25);
    }
    printf("idle_cpu_pct %.3f\n", 100000.0 * (std::clock() - cpu) / CLOCKS_PER_SEC / Elapsed(start));

    const auto root = wxGetCwd();
    MadTaskQueue tasks;
    MadWorkspace workspace;
    Measure("scan_10000_ms", [&] {
        workspace.Open(tasks, root + "/tree", MadExclusions());
        auto begin = Clock::now();
        while (workspace.Scanning() && Elapsed(begin) < 10000)
        {
            wxTheApp->ProcessPendingEvents();
            wxMicroSleep(150);
        }
        Check(!workspace.Scanning() && workspace.Status() == MadTaskStatus::Ok &&
              workspace.Paths().size() == 10000);
    });
    tasks.Shutdown();

    g_MainFrame->OpenFile(root + "/sample.txt", true);
    auto *edit = g_ActiveMadEdit;
    Check(edit && edit->GetLineCount() == 4002);
    edit->SetCaretPosition(edit->LineStart(2000) + 2);
    Measure("complete_4001_ms", [&] {
        wxFileOffset from;
        auto words = edit->Completions(false, from);
        Check(!words.empty() && words.size() < 1000);
    });
    Measure("edit_p95_ms", [&] {
        edit->ProcessCommand('x');
        edit->Update();
        edit->Undo();
        edit->Update();
    }, 100, 95);
    Check(!edit->IsModified());

    MadSession data;
    data.active = 1;
    data.tabs.resize(1);
    auto &tab = data.tabs.front();
    tab.document = {1, 0, {}, "UTF-8", {}};
    tab.modified = true;
    tab.document.bytes.resize(16 * 1024 * 1024, 'a');
    MadSessionStore store(true, root + "/snapshots");
    Measure("save_16mib_ms", [&] {
        ++tab.document.version;
        Check(store.Save(data) == MadSessionResult::Ok);
    });
}
}

class PerformanceApp final : public MadEditApp
{
    Clock::time_point start;
public:
    bool OnInit() override
    {
        if (!wxGetenv("MADEDIT_BENCHMARK")) return false;
        start = Clock::now();
        return MadEditApp::OnInit();
    }
    int OnRun() override
    {
        try
        {
            Yield(true);
            printf("startup_ms %.4f\n", Elapsed(start));
            if (wxGetenv("MADEDIT_BENCHMARK") == wxString("full")) Workloads();
        }
        catch (const std::exception &error)
        {
            fprintf(stderr, "%s\n", error.what());
            return 1;
        }
        CallAfter([] { g_MainFrame->Close(); });
        return wxApp::OnRun();
    }
};

wxIMPLEMENT_APP(PerformanceApp);
