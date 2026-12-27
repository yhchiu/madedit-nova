#ifndef MAD_SETTINGS_H
#define MAD_SETTINGS_H

#include "MadPerformance.h"
#include "MadEdit/MadDocument.h"
#include <map>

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
        Values user, language, project, document;
        bool member = false;
        Resolved Resolve() const;
    };
    static const char *Key(size_t field);
    static wxString SyntaxKey(wxString name);
    static bool Parse(const wxString &text, size_t field, long &value);
    void Load(wxConfigBase &config);
    void ReloadUser(MadEditFrame &frame);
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
