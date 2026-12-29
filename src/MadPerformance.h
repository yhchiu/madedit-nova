#ifndef MAD_PERFORMANCE_H
#define MAD_PERFORMANCE_H

#include <wx/confbase.h>
#include <wx/filefn.h>
#include <iterator>
#include <algorithm>
#include <array>
#include <optional>
#include <map>

enum class MadSettingScope { Default, User, Language, Project, Document };

// Recompute only when a layer changes. Removing an override restores its source.
template<class T>
class MadSetting
{
    std::array<std::optional<T>, size_t(MadSettingScope::Document) + 1> layers{};
    size_t source = 0;
public:
    explicit MadSetting(T fallback = T{}) { layers[0] = fallback; }
    void Set(MadSettingScope scope, std::optional<T> value)
    {
        if (scope == MadSettingScope::Default) return;
        layers[size_t(scope)] = value;
        source = layers.size() - 1;
        while (!layers[source]) --source;
    }
    T Value() const { return *layers[source]; }
    MadSettingScope Source() const { return MadSettingScope(source); }
    T UserValue() const { return layers[size_t(MadSettingScope::User)].value_or(*layers[0]); }
};

enum class MadFeature
{
    WatchWorkspace, BackgroundIndex, LiveCompletion, CrossFileCompletion, AutoFold,
    PeriodicRecovery, ColourMinimap, GitStatus, IncrementalDiff, PythonPlugins, ExternalCommands, Count
};

inline wxString MadSyntaxKey(wxString name)
{
    // A syntax title such as C/C++ must remain a single config group.
    name.Replace("%", "%25");
    name.Replace("/", "%2F");
    name.Replace("\\", "%5C");
    return name;
}

enum class MadHighlightLevel { Basic, Full, Off };

enum class MadPerformanceMode { Light, Standard, Developer, Custom };

class MadPerformance
{
    using Mode = MadPerformanceMode;
    using Feature = MadFeature;
    std::array<MadSetting<bool>, size_t(Feature::Count)> flags;
    Mode mode = Mode::Light;
    MadHighlightLevel highlighting = MadHighlightLevel::Basic;
    static constexpr auto highlightKey = "/MadEdit/SyntaxHighlighting";
    static constexpr auto languageRoot = "/HighlightingLanguages";
    std::map<wxString, MadHighlightLevel> languages;
    static wxArrayString Languages(wxConfigBase &config)
    {
        wxArrayString names;
        if (!config.HasGroup(languageRoot)) return names;
        const auto saved = config.GetPath();
        config.SetPath(languageRoot);
        wxString key;
        long cookie;
        for (bool more = config.GetFirstGroup(key, cookie); more; more = config.GetNextGroup(key, cookie))
            names.Add(key);
        config.SetPath(saved);
        return names;
    }
    static wxString LanguagePath(const wxString &key)
    {
        return wxString(languageRoot) + "/" + key + "/Level";
    }
    long limit = 10000000;

    static bool Preset(Mode selection, Feature feature)
    {
        if (selection == Mode::Light || selection == Mode::Custom) return false;
        if (feature == Feature::WatchWorkspace || feature == Feature::BackgroundIndex) return true;
        return selection == Mode::Developer &&
               (feature == Feature::LiveCompletion || feature == Feature::CrossFileCompletion ||
                feature == Feature::AutoFold || feature == Feature::GitStatus ||
                feature == Feature::IncrementalDiff);
    }
public:
    static const char *Key(Feature feature)
    {
        static constexpr const char *keys[] = {
            "/MadEdit/WatchWorkspace", "/MadEdit/BackgroundIndex", "/MadEdit/LiveCompletion",
            "/MadEdit/CrossFileCompletion", "/MadEdit/AutoFold", "/MadEdit/PeriodicRecovery",
            "/MadEdit/ColourMinimap", "/MadEdit/GitStatus", "/MadEdit/IncrementalDiff",
            "/MadEdit/PythonPlugins", "/MadEdit/ExternalCommands"
        };
        static_assert(std::size(keys) == size_t(Feature::Count));
        return keys[size_t(feature)];
    }
    static bool Available(Feature feature)
    {
        return feature == Feature::WatchWorkspace || feature == Feature::BackgroundIndex ||
               feature == Feature::LiveCompletion || feature == Feature::CrossFileCompletion ||
               feature == Feature::AutoFold || feature == Feature::PeriodicRecovery ||
               feature == Feature::ColourMinimap || feature == Feature::ExternalCommands ||
               feature == Feature::GitStatus || feature == Feature::IncrementalDiff;
    }
    MadHighlightLevel Highlighting() const { return highlighting; }
    const auto &LanguageLevels() const { return languages; }
    std::optional<MadHighlightLevel> LanguageLevel(const wxString &title) const
    {
        if (languages.empty()) return {};
        auto it = languages.find(MadSyntaxKey(title));
        if (it == languages.end()) return {};
        return it->second;
    }
    void SetLanguageLevel(const wxString &title, std::optional<MadHighlightLevel> level)
    {
        if (title.empty()) return;
        const auto key = MadSyntaxKey(title);
        if (level) languages[key] = *level;
        else languages.erase(key);
    }
    void SetHighlighting(MadHighlightLevel level)
    {
        highlighting = level;
        mode = Mode::Custom;
    }
    Mode Selection() const { return mode; }
    bool Selected(Feature feature) const { return flags[size_t(feature)].UserValue(); }
    bool Enabled(Feature feature) const
    {
        return Available(feature) && Selected(feature) && flags[size_t(feature)].Value();
    }
    MadSettingScope Source(Feature feature) const
    {
        auto &flag = flags[size_t(feature)];
        if (flag.Value() && !Selected(feature)) return MadSettingScope::User;
        return flag.Source();
    }
    void Set(Feature feature, bool on)
    {
        flags[size_t(feature)].Set(MadSettingScope::User, on);
        mode = Mode::Custom;
    }
    void Override(Feature feature, MadSettingScope scope, std::optional<bool> value)
    {
        if (scope > MadSettingScope::User) flags[size_t(feature)].Set(scope, value);
    }
    void Select(Mode selection)
    {
        mode = selection;
        if (mode == Mode::Custom) return;
        highlighting = mode == Mode::Light ? MadHighlightLevel::Basic : MadHighlightLevel::Full;
        for (size_t i = 0; i < flags.size(); ++i)
            flags[i].Set(MadSettingScope::User, Preset(mode, Feature(i)));
    }
    void LoadLimits(wxConfigBase &config)
    {
        limit = std::max(0L, std::min(config.ReadLong("/MadEdit/MaxSizeToLoad", 20000000),
                                     config.ReadLong("/MadEdit/MaxTextFileSize", 10000000)));
    }
    long TextLimit(long engineLimit) const
    {
        return limit > 0 ? std::min(limit - 1, engineLimit) : 0;
    }
    bool AllowsText(wxFileOffset bytes, bool text, bool hex, long engineLimit) const
    {
        return text && !hex && bytes >= 0 && TextLimit(engineLimit) > 0 &&
               bytes <= TextLimit(engineLimit);
    }

    // Run before recording any other defaults, while a new profile can
    // still be distinguished from an upgrade without a highlighting key.
    static void InitializeHighlighting(wxConfigBase &config)
    {
        if (!config.HasEntry(highlightKey))
            config.Write(highlightKey, long(config.HasGroup("/MadEdit") ?
                         MadHighlightLevel::Full : MadHighlightLevel::Basic));
    }
    static MadPerformance Load(wxConfigBase &config)
    {
        MadPerformance result;
        InitializeHighlighting(config);
        result.LoadLimits(config);
        const long level = config.ReadLong(highlightKey, long(MadHighlightLevel::Full));
        result.highlighting = level >= 0 && level <= long(MadHighlightLevel::Off)
            ? MadHighlightLevel(level) : MadHighlightLevel::Full;
        for (const auto &key : Languages(config))
        {
            long value;
            if (config.Read(LanguagePath(key), &value) && value >= 0 && value <= long(MadHighlightLevel::Off))
                result.languages.emplace(key, MadHighlightLevel(value));
        }
        long stored = config.ReadLong("/MadEdit/PerformanceMode", long(Mode::Light));
        if (stored >= 0 && stored <= long(Mode::Custom)) result.mode = Mode(stored);
        for (size_t i = 0; i < result.flags.size(); ++i)
        {
            auto feature = Feature(i);
            long value;
            if (config.Read(Key(feature), &value))
                result.flags[i].Set(MadSettingScope::User, value == 1);
            if (result.Selected(feature) != Preset(result.mode, feature)) result.mode = Mode::Custom;
        }
        if (result.mode != Mode::Custom &&
            result.highlighting != (result.mode == Mode::Light ? MadHighlightLevel::Basic : MadHighlightLevel::Full))
            result.mode = Mode::Custom;
        return result;
    }
    void Save(wxConfigBase &config) const
    {
        config.Write("/MadEdit/PerformanceMode", long(mode));
        config.Write(highlightKey, long(highlighting));
        for (const auto &key : Languages(config))
            if (!languages.count(key)) config.DeleteEntry(LanguagePath(key));
        for (const auto &item : languages)
            config.Write(LanguagePath(item.first), long(item.second));
        for (size_t i = 0; i < flags.size(); ++i)
            config.Write(Key(Feature(i)), Selected(Feature(i)));
    }
};
#endif
