#ifndef MAD_SETTINGS_H
#define MAD_SETTINGS_H

#include "MadPerformance.h"
#include "MadEdit/MadDocument.h"
#include <map>

class wxWindow;
class MadEdit;
class MadEditFrame;

class MadSettings
{
public:
    enum Field { TabColumns, IndentColumns, Spaces, AutoIndent, CompletePair, TrimOnSave, Count };
    using Values = std::array<std::optional<long>, Count>;
    using Resolved = std::array<MadSetting<long>, Count>;
    struct Layers
    {
        Values user, language, project, document, inheritedLanguage;
        bool member = false;
        Resolved Resolve() const;
        bool operator==(const Layers &other) const
        {
            return user == other.user && language == other.language && project == other.project &&
                   document == other.document && member == other.member &&
                   inheritedLanguage == other.inheritedLanguage;
        }
    };
    struct Definition
    {
        const char *key;
        const char *label;
        long fallback, minimum, maximum;
        bool Valid(long value) const { return value >= minimum && value <= maximum; }
    };
    struct Draft
    {
        Layers layers, original;
        wxArrayString Warnings() const;
        MadDocumentId id = 0;
        wxString syntax, project;
        bool Edit(wxWindow &parent);
    };
    static const Definition &Describe(size_t field);
    static const char *Key(size_t field) { return Describe(field).key; }
    static wxString SourceLabel(MadSettingScope scope);
    static wxString ValueLabel(size_t field, long value);
    static Values ReadUser(wxConfigBase &config);
    Draft Begin(MadEditFrame &frame, MadEdit *editor) const;
    bool Save(MadEditFrame &frame, const Draft &draft);
    static wxString SyntaxKey(const wxString &name) { return MadSyntaxKey(name); }
    static bool Parse(const wxString &text, size_t field, long &value);
    void Load(wxConfigBase &config);
    void Update(MadEditFrame &frame, MadEdit &editor, bool force = false);
    void WorkspaceChanged(MadEditFrame &frame);
    bool IsMember(MadDocumentId id) const
    {
        auto doc = documents.find(id);
        return doc != documents.end() && doc->second.member;
    }
    void Forget(MadDocumentId id) { documents.erase(id); }
    Layers Get(MadEditFrame &frame, MadEdit &editor) const;
    bool Commit(MadEditFrame &frame, MadEdit &editor, const Layers &layers);
    void Show(MadEditFrame &frame, MadEdit &editor);
private:
    struct Document
    {
        wxString syntax, path;
        Values local;
        bool member = false;
    };
    Values user;
    std::map<wxString, Values> languages;
    std::map<MadDocumentId, Document> documents;
};
#endif
