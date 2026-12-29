#include "MadPerformance.h"
#include <wx/fileconf.h>
#include <wx/init.h>
#include <wx/sstream.h>
#include <iostream>

#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " << #x << '\n'; return 1; } } while (0)

int main()
{
    using F = MadFeature;
    using M = MadPerformanceMode;
    using H = MadHighlightLevel;
    using S = MadSettingScope;
    wxInitializer init;
    CHECK(init.IsOk());
    wxStringInputStream empty("");
    wxFileConfig config(empty);
    config.DisableAutoSave();
    config.SetRecordDefaults(true);
    config.SetPath("/Elsewhere");
    auto p = MadPerformance::Load(config);
    CHECK(p.Highlighting() == H::Basic && p.Source(F::GitStatus) == S::Default);
    p.SetHighlighting(H::Full);
    CHECK(p.Selection() == M::Custom);
    p.Select(M::Custom);
    p.Save(config);
    CHECK(MadPerformance::Load(config).Highlighting() == H::Full);
    p.Select(M::Light);
    CHECK(p.Selection() == M::Light && p.Source(F::GitStatus) == S::User);
    for (int i = 0; i < int(F::Count); ++i)
    {
        CHECK(!p.Selected(F(i)) && !p.Enabled(F(i)));
        p.Set(F(i), true);
        CHECK(p.Selection() == M::Custom && p.Enabled(F(i)) == p.Available(F(i)));
        p.Save(config);
        auto copy = MadPerformance::Load(config);
        for (int j = 0; j < int(F::Count); ++j) CHECK(copy.Selected(F(j)) == (i == j));
        p.Select(M::Light);
    }
    for (auto mode : {M::Light, M::Standard, M::Developer, M::Custom})
    {
        p.Select(mode);
        CHECK(p.Highlighting() == (mode == M::Light ? H::Basic : H::Full));
        CHECK(p.Enabled(F::BackgroundIndex) == (mode != M::Light));
        CHECK(p.Enabled(F::WatchWorkspace) == (mode != M::Light));
        CHECK(p.Enabled(F::GitStatus) == (mode == M::Developer || mode == M::Custom));
        CHECK(!p.Selected(F::PythonPlugins));
        CHECK(!p.Selected(F::ExternalCommands) && p.Available(F::ExternalCommands));
        CHECK(!p.Selected(F::PeriodicRecovery) && p.Available(F::PeriodicRecovery));
        CHECK(!p.Selected(F::ColourMinimap) && p.Available(F::ColourMinimap));
        CHECK(p.Enabled(F::LiveCompletion) == p.Enabled(F::GitStatus));
        CHECK(p.Enabled(F::CrossFileCompletion) == p.Enabled(F::GitStatus));
        CHECK(p.Enabled(F::AutoFold) == p.Enabled(F::GitStatus));
        p.Save(config);
        CHECK(MadPerformance::Load(config).Selection() == mode);
    }
    p.SetHighlighting(H::Off);
    p.SetLanguageLevel("TSX", H::Off);
    p.SetLanguageLevel("C/C++", H::Basic);
    p.SetLanguageLevel("C%2FC++", H::Full);
    p.Save(config);
    auto overrides = MadPerformance::Load(config);
    CHECK(overrides.Highlighting() == H::Off && overrides.Selection() == M::Custom);
    CHECK(overrides.LanguageLevel("TSX") == H::Off);
    CHECK(overrides.LanguageLevel("C/C++") == H::Basic);
    CHECK(overrides.LanguageLevel("C%2FC++") == H::Full);
    CHECK(!overrides.LanguageLevel("Rust"));
    overrides.SetLanguageLevel("C/C++", std::nullopt);
    overrides.Save(config);
    CHECK(!MadPerformance::Load(config).LanguageLevel("C/C++"));
    CHECK(MadPerformance::Load(config).LanguageLevel("C%2FC++") == H::Full);
    CHECK(config.GetPath() == "/Elsewhere");
    wxStringInputStream legacy("[MadEdit]\nWatchWorkspace=1\nGitStatus=0\nIncrementalDiff=1\n");
    wxFileConfig old(legacy);
    old.DisableAutoSave();
    p = MadPerformance::Load(old);
    CHECK(p.Highlighting() == H::Full);
    wxStringInputStream light("[MadEdit]\nPerformanceMode=0\n");
    wxFileConfig upgrade(light);
    upgrade.DisableAutoSave();
    auto migrated = MadPerformance::Load(upgrade);
    CHECK(migrated.Highlighting() == H::Full && migrated.Selection() == M::Custom);
    migrated.Select(M::Light);
    migrated.Save(upgrade);
    CHECK(MadPerformance::Load(upgrade).Highlighting() == H::Basic);
    CHECK(p.Selection() == M::Custom && p.Enabled(F::WatchWorkspace));
    CHECK(!p.Enabled(F::GitStatus) && p.Enabled(F::IncrementalDiff) && !p.Enabled(F::BackgroundIndex));
    p.Override(F::GitStatus, S::Project, true);
    CHECK(!p.Enabled(F::GitStatus) && p.Source(F::GitStatus) == S::User);
    p.Override(F::WatchWorkspace, S::Document, false);
    CHECK(!p.Enabled(F::WatchWorkspace) && p.Source(F::WatchWorkspace) == S::Document);
    p.Save(old);
    CHECK(MadPerformance::Load(old).Enabled(F::WatchWorkspace));
    old.Write("/MadEdit/PerformanceMode", 999L);
    old.Write("/MadEdit/PythonPlugins", 2L);
    old.Write("/MadEdit/MaxSizeToLoad", 100L);
    old.Write("/MadEdit/MaxTextFileSize", 80L);
    p = MadPerformance::Load(old);
    CHECK(p.Selection() == M::Custom && !p.Selected(F::PythonPlugins));
    CHECK(p.AllowsText(79, true, false, 200));
    CHECK(!p.AllowsText(80, true, false, 200) && !p.AllowsText(9, true, true, 200));
    CHECK(!p.AllowsText(9, false, false, 200) && !p.AllowsText(9, true, false, 8));
    old.Write("/MadEdit/MaxSizeToLoad", 0L);
    p.LoadLimits(old);
    CHECK(!p.AllowsText(1, true, false, 200) && p.Selected(F::IncrementalDiff));

    MadSetting<int> setting(1);
    setting.Set(S::User, 2);
    setting.Set(S::Project, 4);
    setting.Set(S::Language, 3);
    CHECK(setting.Value() == 4 && setting.Source() == S::Project);
    setting.Set(S::Document, 5);
    for (int i = 5; i >= 1; --i)
    {
        CHECK(setting.Value() == i && setting.Source() == S(i - 1));
        setting.Set(S(i - 1), std::nullopt);
    }
}
