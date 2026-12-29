// Runs only under tests/performance.py with a fresh profile and synthetic files.
#include "MadEditApp.h"
#include "MadEditFrame.h"
#include "MadDisplay.h"
#include "MadChanges.h"
#include "MadEdit/MadEdit.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <stdexcept>
#include <unistd.h>
#include <wx/modalhook.h>

extern MadEdit *g_ActiveMadEdit;
#ifdef MADEDIT_SYNTAX_BENCH
#include <fstream>
#include <sys/resource.h>
void SyntaxWorkloads();
#endif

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

double Resident()
{
    long total, resident;
    Check(bool(std::ifstream("/proc/self/statm") >> total >> resident));
    return double(resident) * sysconf(_SC_PAGESIZE) / 1048576;
}

void FeatureCost(MadFeature feature)
{
    const auto root = wxGetCwd() + "/features";
    auto &frame = *g_MainFrame;
    frame.OpenFolder(root);
    auto before = Clock::now();
    while (frame.Workspace().Scanning() && Elapsed(before) < 10000)
    {
        wxTheApp->Yield(true);
        wxMilliSleep(10);
    }
    Check(frame.Workspace().Paths().size() == 1000 && !frame.Workspace().Scanning());
    if (feature == MadFeature::CrossFileCompletion) frame.OpenFile(root + "/sample1.cpp", true);
    frame.OpenFile(root + "/sample0.cpp", true);
    auto *edit = g_ActiveMadEdit;
    edit->ProcessCommand('x');
    wxTheApp->Yield(true);
    if (feature == MadFeature::ColourMinimap)
    {
        Check(frame.ExecuteCommand("menuMinimap"));
        wxTheApp->Yield(true);
    }
    auto inactive = [&] {
        return !frame.Build().Running() && !frame.Display().CachedRows() && !frame.Recovery().Pending() &&
               !frame.Changes()->Active() && !frame.Watching() && !frame.SymbolIndex().Pending() &&
               !frame.Folding().Pending() && !frame.Folding().Cached() &&
               !frame.Completion().Cached() && !frame.Completion().Pending() && !frame.Completion().Visible();
    };
    Check(inactive() && !frame.Performance().Enabled(feature));
    const double initial = Resident();
    double peak = initial;
    auto sample = [&](int ms) {
        auto start = Clock::now();
        while (Elapsed(start) < ms)
        {
            wxTheApp->Yield(true);
            peak = std::max(peak, Resident());
            wxMilliSleep(20);
        }
    };
    auto cpu = std::clock();
    frame.ToggleFeature(feature);
    if (feature == MadFeature::LiveCompletion || feature == MadFeature::CrossFileCompletion)
    {
        edit->SetCaretPosition(8);
        wxFileOffset from;
        auto words = frame.Completion().Query(*edit, from, feature == MadFeature::LiveCompletion);
        Check(words.count("test0") && bool(words.count("test1")) == (feature == MadFeature::CrossFileCompletion));
    }
    Check(!inactive());
    sample(3400);
    printf("cpu_ms %.3f\n", 1000.0 * (std::clock() - cpu) / CLOCKS_PER_SEC);
    if (feature == MadFeature::BackgroundIndex)
        Check(!frame.SymbolIndex().Pending() && !frame.SymbolIndex().Lookup(frame, nullptr, "test1").empty());
    if (feature == MadFeature::ColourMinimap) Check(frame.Display().CachedRows() > 64);
    if (feature == MadFeature::PeriodicRecovery) Check(frame.Recovery().Count() == 1);
    if (feature == MadFeature::AutoFold) Check(frame.Folding().EndLine(*edit, 0) == 1);
    if (feature == MadFeature::IncrementalDiff) Check(!edit->DiffMarks().empty());
    if (feature == MadFeature::GitStatus) Check(frame.GetStatusBar()->GetFieldsCount() == 8);
    printf("sampled_peak_extra_mib %.3f\n", peak - initial);
    frame.ToggleFeature(feature);
    Check(inactive());
    sample(500);
    Check(inactive() && edit->DiffMarks().empty() && frame.GetStatusBar()->GetFieldsCount() == 7);
    Check(frame.SymbolIndex().Lookup(frame, nullptr).empty());
    printf("after_extra_mib %.3f\n", Resident() - initial);
    edit->Undo();
    Check(!edit->IsModified());
}

void BuildCost()
{
    auto &frame = *g_MainFrame;
    Check(frame.OpenProject(wxGetCwd() + "/bench.mad-project"));
    auto start = Clock::now();
    while (frame.Workspace().Scanning() && Elapsed(start) < 10000)
    {
        wxTheApp->Yield(true);
        wxMilliSleep(10);
    }
    Check(frame.Workspace().Paths().size() == 1000 && !frame.Build().Running());
    Check(!frame.m_InfoNotebook->FindWindow("BuildOutput"));
    struct Launch : wxModalDialogHook
    {
        int Enter(wxDialog *dialog) override
        {
            Check(dialog->GetTitle() == "Build Project");
            return wxID_OK;
        }
    } launch;
    const double initial = Resident();
    double peak = initial;
    launch.Register();
    start = Clock::now();
    auto cpu = std::clock();
    Check(frame.ExecuteCommand("menuBuild"));
    launch.Unregister();
    while (frame.Build().Running() && Elapsed(start) < 10000)
    {
        wxTheApp->Yield(true);
        peak = std::max(peak, Resident());
        wxMilliSleep(5);
    }
    Check(!frame.Build().Running() && frame.Build().Count() == 4096);
    printf("cpu_ms %.3f\n", 1000.0 * (std::clock() - cpu) / CLOCKS_PER_SEC);
    printf("sampled_peak_extra_mib %.3f\n", peak - initial);
    frame.Build().Reset();
    wxTheApp->Yield(true);
    Check(!frame.Build().Count() && !frame.m_InfoNotebook->FindWindow("BuildOutput"));
    printf("after_extra_mib %.3f\n", Resident() - initial);
}

void ExternalCost()
{
    auto &frame = *g_MainFrame;
    auto &commands = frame.External();
    const auto feature = MadFeature::ExternalCommands;
    frame.OpenFile(wxGetCwd() + "/selection.txt", true);
    auto *edit = g_ActiveMadEdit;
    edit->SelectAll();
    Check(edit->GetSelectionSize() == 128 * 1024);
    const wxString id = "external:Echo";
    auto inactive = [&] {
        return !commands.Running() && !frame.Performance().Enabled(feature) &&
               !frame.m_InfoNotebook->FindWindow("ExternalOutput") && !frame.ExecuteCommand(id);
    };
    Check(inactive());
    struct Confirm : wxModalDialogHook
    {
        int Enter(wxDialog *dialog) override
        {
            Check(dialog->GetTitle() == "Run External Command / Echo");
            return wxID_OK;
        }
    } confirm;
    const double initial = Resident();
    double peak = initial;
    auto cpu = std::clock();
    for (int cycle = 1; cycle <= 30; ++cycle)
    {
        frame.ToggleFeature(feature);
        if (cycle == 1) Check(commands.Save("[Command:Echo]\nExecutable=cat\nOutput=OutputPanel").empty());
        confirm.Register();
        Check(frame.ExecuteCommand(id) && commands.Running());
        confirm.Unregister();
        const auto start = Clock::now();
        while (commands.Running() && Elapsed(start) < 10000)
        {
            wxTheApp->Yield(true);
            peak = std::max(peak, Resident());
            wxMilliSleep(5);
        }
        auto *panel = wxDynamicCast(frame.m_InfoNotebook->FindWindow("ExternalOutput"), wxTextCtrl);
        Check(!commands.Running() && panel && panel->GetValue().size() == 128 * 1024);
        frame.ToggleFeature(feature);
        wxTheApp->Yield(true);
        Check(inactive() && !edit->IsModified());
        if (cycle == 1 || cycle == 3 || cycle % 10 == 0)
            printf("cycle_%d_extra_mib %.3f\n", cycle, Resident() - initial);
    }
    printf("cpu_ms %.3f\n", 1000.0 * (std::clock() - cpu) / CLOCKS_PER_SEC);
    printf("sampled_peak_extra_mib %.3f\n", peak - initial);
    wxMilliSleep(500);
    wxTheApp->Yield(true);
    Check(inactive());
    printf("after_extra_mib %.3f\n", Resident() - initial);
}

void Workloads()
{
    printf("rss_mib %.3f\n", Resident());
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

    auto &frame = *g_MainFrame;
    frame.ToggleFeature(MadFeature::LiveCompletion);
    wxFileOffset from;
    Measure("cached_completion_p95_ms", [&] {
        Check(!frame.Completion().Query(*edit, from, true).empty());
        Check(frame.Completion().Cached());
    }, 100, 95);
    frame.ToggleFeature(MadFeature::LiveCompletion);
    Check(!frame.Completion().Cached());

    // Force a last-rule hit with the maximum number of shared prefixes.
    auto &shortcuts = g_MainFrame->Shortcuts();
    wxString rules;
    for (int i = 0; i < 255; ++i)
        rules += wxString::Format("syntax=fixture%d | Ctrl-K Ctrl-D | menuDuplicateLines\n", i);
    rules += "syntax=" + edit->GetSyntaxTitle() + " | Ctrl-K Ctrl-D | menuDuplicateLines";
    Check(shortcuts.Save(rules).empty());
    Measure("shortcut_p95_ms", [&] {
        auto id = shortcuts.Lookup(*edit, ShortCut(wxACCEL_CTRL, 'K'), ShortCut(wxACCEL_CTRL, 'D'));
        const auto *command = id ? MadEditFrame::FindCommandById(*id) : nullptr;
        Check(command && command->menu_id == menuDuplicateLines);
    }, 1000, 95);
    Check(shortcuts.Save("").empty());

    const auto initial = Resident();
    const auto id = edit->Document().Id();
    for (int i = 0; i < 10; ++i)
    {
        for (int n = 1; n < 4; ++n) edit->SplitView();
        wxTheApp->Yield(true);
        Check(edit->ViewCount() == 4 && edit->Document().Id() == id && frame.OpenedFileCount() == 1);
        if (!i) printf("four_views_extra_mib %.3f\n", Resident() - initial);
        edit->SingleView();
        wxTheApp->Yield(true);
        Check(!edit->IsSplit());
    }
    printf("views_after_cycles_mib %.3f\n", Resident() - initial);
}
}

class PerformanceApp final : public MadEditApp
{
    Clock::time_point start;
#ifdef MADEDIT_SYNTAX_BENCH
    bool traceStartup = false;
    rusage initialUsage{};
    long long initialReadBytes = 0;

    static long long ReadBytes()
    {
        std::ifstream io("/proc/self/io");
        std::string field;
        long long bytes;
        while (io >> field >> bytes)
            if (field == "read_bytes:") return bytes;
        return -1;
    }

    void StartupDiagnostics(double initMs)
    {
        rusage usage{};
        Check(getrusage(RUSAGE_THREAD, &usage) == 0);
        const auto bytes = ReadBytes();
        Check(bytes >= initialReadBytes);
        auto cpuMs = [](const rusage &u) {
            return (u.ru_utime.tv_sec + u.ru_stime.tv_sec) * 1000.0 +
                   (u.ru_utime.tv_usec + u.ru_stime.tv_usec) / 1000.0;
        };
        printf("benchmark_id %s\ndefinitions %zu\n", MADEDIT_BENCHMARK_ID, MadSyntax::GetSyntaxCount());
        printf("init_ms %.4f\nui_cpu_ms %.4f\nread_bytes %lld\n", initMs,
               cpuMs(usage) - cpuMs(initialUsage), bytes - initialReadBytes);
        printf("major_faults %ld\nvoluntary %ld\ninvoluntary %ld\n",
               usage.ru_majflt - initialUsage.ru_majflt, usage.ru_nvcsw - initialUsage.ru_nvcsw,
               usage.ru_nivcsw - initialUsage.ru_nivcsw);
    }
#endif
public:
    bool OnInit() override
    {
        if (!wxGetenv("MADEDIT_BENCHMARK")) return false;
#ifdef MADEDIT_SYNTAX_BENCH
        traceStartup = wxString(wxGetenv("MADEDIT_BENCHMARK")) == "syntax-start";
        if (traceStartup)
        {
            initialReadBytes = ReadBytes();
            if (initialReadBytes < 0 || getrusage(RUSAGE_THREAD, &initialUsage) != 0) return false;
        }
#endif
        start = Clock::now();
        return MadEditApp::OnInit();
    }
    int OnRun() override
    {
        try
        {
#ifdef MADEDIT_SYNTAX_BENCH
            const double initMs = traceStartup ? Elapsed(start) : 0;
#endif
            Yield(true);
            const double startupMs = Elapsed(start);
#ifdef MADEDIT_SYNTAX_BENCH
            if (traceStartup) StartupDiagnostics(initMs);
#endif
            printf("startup_ms %.4f\n", startupMs);
            const wxString workload = wxGetenv("MADEDIT_BENCHMARK");
            if (workload == "full") Workloads();
#ifdef MADEDIT_SYNTAX_BENCH
            else if (workload == "syntax") SyntaxWorkloads();
            else if (traceStartup) Check(workload == "syntax-start");
#endif
            else if (workload == "build") BuildCost();
            else if (workload == "external") ExternalCost();
            else if (workload == "watch") FeatureCost(MadFeature::WatchWorkspace);
            else if (workload == "index") FeatureCost(MadFeature::BackgroundIndex);
            else if (workload == "diff") FeatureCost(MadFeature::IncrementalDiff);
            else if (workload == "live") FeatureCost(MadFeature::LiveCompletion);
            else if (workload == "cross") FeatureCost(MadFeature::CrossFileCompletion);
            else if (workload == "fold") FeatureCost(MadFeature::AutoFold);
            else if (workload == "recovery") FeatureCost(MadFeature::PeriodicRecovery);
            else if (workload == "minimap") FeatureCost(MadFeature::ColourMinimap);
            else if (workload == "git") FeatureCost(MadFeature::GitStatus);
            else Check(workload == "startup");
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
