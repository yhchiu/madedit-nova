///////////////////////////////////////////////////////////////////////////////
// Name:        MadEditFrame.h
// Description: Main frame of MadEdit
// Author:      madedit@gmail.com
// Licence:     GPL
///////////////////////////////////////////////////////////////////////////////

#ifndef _MADEDITFRAME_H_
#define _MADEDITFRAME_H_

#include <wx/wxprec.h>
#ifdef __BORLANDC__
        #pragma hdrstop
#endif
#ifndef WX_PRECOMP
        #include <wx/wx.h>
#endif

//Do not add custom headers.
//wx-dvcpp designer will remove them
////Header Include Start
#include <wx/menu.h>
#include <wx/toolbar.h>
#include <wx/statusbr.h>
////Header Include End

#include <wx/frame.h>
#include <wx/docview.h>
#include <wx/fileconf.h>
#include <wx/hashset.h>
#include <wx/imaglist.h>
#include <wx/treectrl.h>
#include <wx/timer.h>

#include <wx/aui/aui.h> // wxAUI
#include "MadCommand.h"
#include "MadBuild.h"
#include "MadExternalCommands.h"
#include "MadShortcuts.h"
#include "MadCompletion.h"
#include "MadFolding.h"
#include "MadNavigation.h"
#include "MadSession.h"
#include "MadRecovery.h"
#include "MadProject.h"
#include "MadPerformance.h"
#include "MadSymbolIndex.h"


////Dialog Style Start
#undef MadEditFrame_STYLE
#define MadEditFrame_STYLE wxCAPTION | wxRESIZE_BORDER | wxSYSTEM_MENU | wxMINIMIZE_BOX | wxMAXIMIZE_BOX | wxCLOSE_BOX
////Dialog Style End


struct MadSearchRevision;
class MadChanges;
class MadDisplay;
class MadSideBar;
class wxMadAuiNotebook;
class wxAuiNotebookEvent;
class MadEdit;
int GetIdByEdit(MadEdit *edit);

class MadEditFrame : public wxFrame
{
private:
    DECLARE_EVENT_TABLE()
public:
    MadEditFrame( wxWindow *parent, wxWindowID id = 1, const wxString &title = wxT("MadEdit Nova"),
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = MadEditFrame_STYLE);
    virtual ~MadEditFrame();
public:
  //Do not add custom Control Declarations here.
  //wx-devcpp will remove them. Try adding the custom code
  //after the block.
  ////GUI Control Declaration Start
		wxMenuBar *WxMenuBar1;
		wxToolBar *WxToolBar1;
		wxStatusBar *WxStatusBar1;
  ////GUI Control Declaration End
public:
	//Note: if you receive any error with these enums, then you need to
    //change your old form code that are based on the #define control ids.
	//It may replace a numeric value in the enums names.
	enum {
////GUI Enum Control ID Start
			ID_WXTOOLBAR1 = 1005,
			ID_WXSTATUSBAR1 = 1003,
////GUI Enum Control ID End

    ID_NOTEBOOK, // for wxAuiNotebook m_Notebook
    ID_OUTPUTNOTEBOOK,
    ID_FINDINFILESRESULTS,

    ID_DUMMY_VALUE_ //Dont Delete this DummyValue
   }; //End of Enum

public:
    wxMadAuiNotebook *m_Notebook;
    int           m_NewFileCount;
    wxConfigBase  *m_Config;
    wxImageList   *m_ImageList;
    wxFileHistory *m_RecentFiles;
    wxFileHistory *m_RecentEncodings;
    wxFileHistory *m_RecentFonts;

    wxAuiManager m_AuiManager; // wxAUI
    wxAuiNotebook *m_InfoNotebook; //
    wxTreeCtrl *m_FindInFilesResults;

    void OnUpdateUI_MenuFile_CheckCount(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuFileReload(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuFileRecentFiles(wxUpdateUIEvent& event);

    void OnUpdateUI_MenuEditUndo(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuEditRedo(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuEdit_CheckSelection(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuEdit_CheckSelSize(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuEditCopy(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuEditPaste(wxUpdateUIEvent& event);
    void OnUpdateUI_Menu_CheckSize(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuEditDeleteLine(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuEditInsertTabChar(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuEditInsertDateTime(wxUpdateUIEvent& event);

    void OnUpdateUI_Menu_CheckTextFile(wxUpdateUIEvent& event);

    void OnUpdateUI_MenuEditCopyAsHexString(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuIndent(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuComment(wxUpdateUIEvent& event);

    void OnUpdateUI_MenuSearchGoTo(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuSearchGoToBrace(wxUpdateUIEvent& event);

    void OnUpdateUI_MenuViewEncoding(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewSyntax(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewFontName(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewFontSize(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewSetFont(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewFixedWidthMode(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewTabColumn(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewLineSpacing(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewNoWrap(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewWrapByWindow(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewWrapByColumn(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewDisplayLineNumber(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewShowEndOfLine(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewShowTabChar(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewShowSpaceChar(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewMarkActiveLine(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewMarkBracePair(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewTextMode(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewColumnMode(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuViewHexMode(wxUpdateUIEvent& event);

    void OnUpdateUI_MenuToolsByteOrderMark(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuToolsNewLineChar(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuToolsInsertNewLineChar(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuToolsConvertNL(wxUpdateUIEvent& event);
    void OnUpdateUI_MenuToolsConvertEncoding(wxUpdateUIEvent& event);

    void OnUpdateUI_MenuWindow_CheckCount(wxUpdateUIEvent& event);

    void OnFileNew(wxCommandEvent& event);
    void OnFileOpen(wxCommandEvent& event);
    void OnFileSave(wxCommandEvent& event);
    void OnFileSaveAs(wxCommandEvent& event);
    void OnFileSaveAll(wxCommandEvent& event);
    void OnFileReload(wxCommandEvent& event);
    void OnFileClose(wxCommandEvent& event);
    void OnFileCloseAll(wxCommandEvent& event);
    void OnFilePageSetup(wxCommandEvent& event);
    void OnFilePrintPreview(wxCommandEvent& event);
    void OnFilePrint(wxCommandEvent& event);
    void OnFileRecentFile(wxCommandEvent& event);
    void OnFileExit(wxCommandEvent& event);

    void OnEditUndo(wxCommandEvent& event);
    void OnEditRedo(wxCommandEvent& event);
    void OnEditCut(wxCommandEvent& event);
    void OnEditCopy(wxCommandEvent& event);
    void OnEditPaste(wxCommandEvent& event);
    void OnEditDelete(wxCommandEvent& event);
    void OnEditCutLine(wxCommandEvent& event);
    void OnEditDeleteLine(wxCommandEvent& event);
    void OnEditSelectAll(wxCommandEvent& event);
    void OnEditInsertTabChar(wxCommandEvent& event);
    void OnEditInsertDateTime(wxCommandEvent& event);

    void OnEditSortAscending(wxCommandEvent& event);
    void OnEditSortDescending(wxCommandEvent& event);
    void OnEditSortAscendingCase(wxCommandEvent& event);
    void OnEditSortDescendingCase(wxCommandEvent& event);
    void OnEditSortByOptions(wxCommandEvent& event);
    void OnEditSortOptions(wxCommandEvent& event);

    void OnEditCopyAsHexString(wxCommandEvent& event);
    void OnEditCopyAsHexStringWithSpace(wxCommandEvent& event);
    void OnEditIncIndent(wxCommandEvent& event);
    void OnEditDecIndent(wxCommandEvent& event);
    void OnEditComment(wxCommandEvent& event);
    void OnEditUncomment(wxCommandEvent& event);
    void OnEditWordWrapToNewLine(wxCommandEvent& event);
    void OnEditNewLineToWordWrap(wxCommandEvent& event);
    void OnEditToUpperCase(wxCommandEvent& event);
    void OnEditToLowerCase(wxCommandEvent& event);
    void OnEditInvertCase(wxCommandEvent& event);
    void OnEditToHalfWidth(wxCommandEvent& event);
    void OnEditToHalfWidthByOptions(wxCommandEvent& event);
    void OnEditToFullWidth(wxCommandEvent& event);
    void OnEditToFullWidthByOptions(wxCommandEvent& event);
    void OnEditTabToSpace(wxCommandEvent& event);
    void OnEditSpaceToTab(wxCommandEvent& event);
    void OnEditTrimTrailingSpaces(wxCommandEvent& event);

    void OnSearchFind(wxCommandEvent& event);
    void OnSearchFindNext(wxCommandEvent& event);
    void OnSearchFindPrevious(wxCommandEvent& event);
    void OnSearchReplace(wxCommandEvent& event);
    void OnSearchFindInFiles(wxCommandEvent& event);
    void OnSearchShowFindInFilesResults(wxCommandEvent& event);
    void OnSearchGoToLine(wxCommandEvent& event);
    void OnSearchGoToPosition(wxCommandEvent& event);
    void OnSearchGoToLeftBrace(wxCommandEvent& event);
    void OnSearchGoToRightBrace(wxCommandEvent& event);

    void OnViewEncoding(wxCommandEvent& event);
    void OnViewRecentEncoding(wxCommandEvent& event);
    void OnViewSyntax(wxCommandEvent& event);
    void OnViewFontName(wxCommandEvent& event);
    void OnViewRecentFont(wxCommandEvent& event);
    void OnViewFontSize(wxCommandEvent& event);
    void OnViewSetFont(wxCommandEvent& event);
    void OnViewFixedWidthMode(wxCommandEvent& event);
    void OnViewTabColumn(wxCommandEvent& event);
    void OnViewLineSpacing(wxCommandEvent& event);
    void OnViewNoWrap(wxCommandEvent& event);
    void OnViewWrapByWindow(wxCommandEvent& event);
    void OnViewWrapByColumn(wxCommandEvent& event);
    void OnViewDisplayLineNumber(wxCommandEvent& event);
    void OnViewShowEndOfLine(wxCommandEvent& event);
    void OnViewShowTabChar(wxCommandEvent& event);
    void OnViewShowSpaceChar(wxCommandEvent& event);
    void OnViewMarkActiveLine(wxCommandEvent& event);
    void OnViewMarkBracePair(wxCommandEvent& event);
    void OnViewTextMode(wxCommandEvent& event);
    void OnViewColumnMode(wxCommandEvent& event);
    void OnViewHexMode(wxCommandEvent& event);

    void OnToolsOptions(wxCommandEvent& event);
    bool ApplyOptions();
    void OnToolsHighlighting(wxCommandEvent& event);
#ifdef __WXMSW__
    void OnToolsFileAssociation(wxCommandEvent& event);
#endif
    void OnToolsToggleBOM(wxCommandEvent& event);
    void OnToolsConvertToDOS(wxCommandEvent& event);
    void OnToolsConvertToMAC(wxCommandEvent& event);
    void OnToolsConvertToUNIX(wxCommandEvent& event);
    void OnToolsInsertDOS(wxCommandEvent& event);
    void OnToolsInsertMAC(wxCommandEvent& event);
    void OnToolsInsertUNIX(wxCommandEvent& event);
    void OnToolsConvertEncoding(wxCommandEvent& event);
    void OnToolsSimp2TradChinese(wxCommandEvent& event);
    void OnToolsTrad2SimpChinese(wxCommandEvent& event);
    void OnToolsKanji2TradChinese(wxCommandEvent& event);
    void OnToolsKanji2SimpChinese(wxCommandEvent& event);
    void OnToolsChinese2Kanji(wxCommandEvent& event);
    void OnToolsSimp2TradClipboard(wxCommandEvent& event);
    void OnToolsTrad2SimpClipboard(wxCommandEvent& event);
    void OnToolsKanji2TradClipboard(wxCommandEvent& event);
    void OnToolsKanji2SimpClipboard(wxCommandEvent& event);
    void OnToolsChinese2KanjiClipboard(wxCommandEvent& event);
    void OnToolsWordCount(wxCommandEvent& event);

    void OnWindowToggleWindow(wxCommandEvent& event);
    void OnWindowPreviousWindow(wxCommandEvent& event);
    void OnWindowNextWindow(wxCommandEvent& event);

    void OnUserManual(wxCommandEvent& event);
    void OnHelpAbout(wxCommandEvent& event);

private:
    MadTaskQueue m_Tasks;
    MadBuild m_Build{*this, m_Tasks};
    MadExternalCommands m_External{*this, m_Tasks};
    MadRecovery m_Recovery{*this, m_Tasks};
    friend class MadRecovery;
    MadFolding m_Folding{*this, m_Tasks};
    std::unique_ptr<MadChanges> m_Changes;
    std::unique_ptr<MadDisplay> m_Display;
    friend class MadSettings;
    MadSettings m_Settings;
    MadShortcuts m_Shortcuts{*this};
    MadCompletion m_Completion{*this};
    MadProject m_Project;
    void RememberProject();
    void UseProject(MadProject project);
    MadWorkspace m_Workspace;
    wxFileHistory m_RecentWorkspaces{12};
    wxTimer m_FolderTimer{this};
    MadPerformance m_Performance;
    MadSymbolIndex m_SymbolIndex;
    void OnLookupSymbol(wxCommandEvent &event);
    void OnProjectSymbols(wxCommandEvent &event);
    void OnCancelIndex(wxCommandEvent &event);
    void OnUpdateIndex(wxUpdateUIEvent &event);
    MadSideBar *m_SideBar = nullptr;
    void OnDiffFiles(wxCommandEvent &event);
    void OnSideBar(wxCommandEvent &event);
    void OnUpdateSideBar(wxUpdateUIEvent &event);
    void OnFolder(wxCommandEvent &event);
    void OnUpdateFolder(wxUpdateUIEvent &event);
    std::unique_ptr<MadSessionStore> m_Session;
    std::map<MadDocumentId, MadDocumentId> m_Restored;
    bool m_SessionBlocked = false;
    MadSessionResult SaveSession();
    std::shared_ptr<MadHistory> m_History = std::make_shared<MadHistory>();
    void OnBookmark(wxCommandEvent &event);
    void OnUpdateBookmark(wxUpdateUIEvent &event);
    void OnHistory(wxCommandEvent &event);
    void OnUpdateHistory(wxUpdateUIEvent &event);
    int m_PreviewDepth = 0;
    bool m_SublimeNavigation = false;
    struct MacroStep { int command; bool lineMenu; };
    std::vector<MacroStep> m_Macro;
    bool m_Recording = false, m_Playing = false;
    bool CanUseMacro() const;
    void RunMacro();
    void OnNamedMacro(wxCommandEvent &event);
    static bool Recordable(int command, bool lineMenu);
    bool m_PageClosing; // prevent from reentry of CloseFile(), OnNotebookPageClosing()
public:
    MadSideBar *SideBar() { return m_SideBar; }
    std::unique_ptr<MadEdit> LoadPreview(wxWindow *parent, const wxString &path, wxString &status);
    const MadPerformance &Performance() const { return m_Performance; }
    void ApplyPerformance(MadPerformance options);
    void ToggleFeature(MadFeature feature);
    bool Watching() const { return m_FolderTimer.IsRunning(); }
    MadSymbolIndex &SymbolIndex() { return m_SymbolIndex; }
    void RefreshSymbols() { m_SymbolIndex.Refresh(m_Tasks, *this); }
    MadWorkspace &Workspace() { return m_Workspace; }
    MadChanges *Changes() { return m_Changes.get(); }
    MadSettings &Settings() { return m_Settings; }
    MadShortcuts &Shortcuts() { return m_Shortcuts; }
    MadCompletion &Completion() { return m_Completion; }
    MadFolding &Folding() { return m_Folding; }
    MadRecovery &Recovery() { return m_Recovery; }
    MadDisplay &Display() { return *m_Display; }
    MadBuild &Build() { return m_Build; }
    MadExternalCommands &External() { return m_External; }
    void OpenFolder(const wxString &root);
    bool OpenProject(const wxString &file);
    const MadProject &Project() const { return m_Project; }
    void RefreshWorkspace();
    void RestoreSession(wxString &reload);
    wxString CaptureLayout();
    void RestoreLayout(const wxString &data);
    bool ForgetDraft(MadEdit *editor);
    int OpenedFileCount();
    MadEdit *EditorAt(size_t index);
    MadEdit *FindDocument(MadDocumentId id);
    bool Previewing() const { return m_PreviewDepth > 0; }
    bool InFocusMode() const;
    bool Navigate(const MadViewState &target, MadVisit visit = MadVisit::Confirm, const wxString &encoding = {});
    void OpenFile(const wxString &filename, bool mustExist, bool preserveDraft = false, const wxString &encoding = {}); // if filename is empty, open a new file
    void CloseFile(int pageId);
    void CloseAllFiles(bool force);
    void MadEditFrameKeyDown(wxKeyEvent& event);
    void SetPageFocus(int pageId);
    MadEdit *GetEditByFileName(const wxString &filename, int &id);
    void ResetAcceleratorTable();
    std::vector<MadCommandInfo> ListCommands();
    static const CommandData *FindCommandById(const wxString &id);
    bool ExecuteCommand(const wxString &id);
    void RecordEditorStep(MadEdit *editor, int command, bool lineMenu = false);
    bool SaveMacro(const wxString &name);
    bool LoadMacro(const wxString &name);
    friend class MadGotoSource;
    void OnGotoAnything(wxCommandEvent &event);
    void OnCommandPalette(wxCommandEvent &event);
    wxString NavigationPrompt();
    void OnSublimeNavigation(wxCommandEvent &event);
    void SetSublimeNavigation(bool enabled);
    bool IsSublimeNavigation() const { return m_SublimeNavigation; }

protected:
    void MadEditFrameClose(wxCloseEvent& event);
    void CreateGUIControls(void);

	void OnNotebookPageChanging(wxAuiNotebookEvent& event);
    void OnNotebookPageChanged(wxAuiNotebookEvent& event);
    void OnNotebookPageClosing(wxAuiNotebookEvent& event);
    void OnNotebookPageClosed(wxAuiNotebookEvent& event);
    void UpdateAfterPageClose();

    //void OnChar(wxKeyEvent& evt);
    void OnActivate(wxActivateEvent &evt);

    bool QueryCloseFile(int idx);
    bool QueryCloseAllFiles(bool exiting = false);

    void LoadMenuKeys(wxConfigBase *config);
    wxString GetMenuKey(const wxString &menu, const wxString &defaultkey);

    void OnInfoNotebookSize(wxSizeEvent &evt);
    void OnFindInFilesResultsDClick(wxMouseEvent& event);

public:
    void ResetFindInFilesResults();
    bool GoToFindResult(wxTreeItemId item);
    void AddItemToFindInFilesResults(const wxString &text, size_t index, const wxString &filename, int pageid, const wxFileOffset &begpos, wxFileOffset &endpos,
                                  std::shared_ptr<const MadSearchRevision> revision = {});

};

enum { // menu id
    menuNew = wxID_NEW,
    menuOpen = wxID_OPEN,
    menuSave = wxID_SAVE,
    menuSaveAs = wxID_SAVEAS,
    menuClose = wxID_CLOSE,
    menuCloseAll = wxID_CLOSE_ALL,
    menuPageSetup = wxID_PRINT_SETUP,
    menuPrintPreview = wxID_PREVIEW,
    menuPrint = wxID_PRINT,
    menuExit = wxID_EXIT,
    menuUndo = wxID_UNDO,
    menuRedo = wxID_REDO,
    menuCut = wxID_CUT,
    menuCopy = wxID_COPY,
    menuPaste = wxID_PASTE,
    menuDelete = wxID_DELETE,
    menuSelectAll = wxID_SELECTALL,
    menuFind = wxID_FIND,
    menuReplace = wxID_REPLACE,
    menuAbout = wxID_ABOUT,

    // file
    menuSaveAll = 1100,
    menuReload,
    menuRecentFiles,

    // edit
    menuCutLine,
    menuDeleteLine,
    menuInsertTabChar,
    menuInsertDateTime,
    menuSort,
    menuSortAscending,
    menuSortDescending,
    menuSortAscendingCase,
    menuSortDescendingCase,
    menuSortByOptions,
    menuSortOptions,
    menuAdvanced,
    menuCopyAsHexString,
    menuCopyAsHexStringWithSpace,
    menuIncreaseIndent,
    menuDecreaseIndent,
    menuComment,
    menuUncomment,
    menuWordWrapToNewLine,
    menuNewLineToWordWrap,
    menuToUpperCase,
    menuToLowerCase,
    menuInvertCase,
    menuToHalfWidth,
    menuToHalfWidthByOptions,
    menuToFullWidth,
    menuToFullWidthByOptions,
    menuTabToSpace,
    menuSpaceToTab,
    menuTrimTrailingSpaces,

    // search
    menuFindNext,
    menuFindPrevious,
    menuFindInFiles,
    menuShowFindInFilesResults,
    menuGoToLine,
    menuGoToPosition,
    menuLeftBrace,
    menuRightBrace,

    // view
    menuEncoding,
    menuAllEncodings,
    menuEncoding1,
    menuEncoding99 = menuEncoding1 + 98,

    menuRecentEncoding1,
    menuRecentEncoding9 = menuRecentEncoding1 + 8,

    menuSyntax,
    menuSyntax1,
    menuSyntax199 = menuSyntax1 + 198,

    menuFontName,
    menuFontName1,
    menuFontName999 = menuFontName1 + 998,

    menuFont0, //[@]
    menuFont1, //[ABCDE]
    menuFont2, //[FGHIJ]
    menuFont3, //[KLMNO]
    menuFont4, //[PQRST]
    menuFont5, //[UVWXYZ]
    menuFont6, //[Other]

    menuRecentFonts,
    menuRecentFont1,
    menuRecentFont9 = menuRecentFont1 + 8,

    menuFontSize,
    menuFontSize1,
    menuFontSize99 = menuFontSize1 + 98,

    menuSetFont,
    menuFixedWidthMode,

    menuTabColumn,
    menuTabColumn1,
    menuTabColumn16 = menuTabColumn1 + 15,

    menuLineSpacing,
    menuLineSpacing100,
    menuLineSpacing250 = menuLineSpacing100 + 30,

    menuNoWrap,
    menuWrapByWindow,
    menuWrapByColumn,
    menuDisplayLineNumber,
    menuShowEndOfLine,
    menuShowTabChar,
    menuShowSpaceChar,
    menuMarkActiveLine,
    menuMarkBracePair,
    menuTextMode,
    menuColumnMode,
    menuHexMode,

    // tools
    menuOptions,
    menuHighlighting,
#ifdef __WXMSW__
    menuFileAssociation,
#endif
    menuPlugins,
    menuByteOrderMark,
    menuToggleBOM,
    menuNewLineChar,
    menuConvertToDOS,
    menuConvertToMAC,
    menuConvertToUNIX,
    menuInsertNewLineChar,
    menuInsertDOS,
    menuInsertMAC,
    menuInsertUNIX,
    menuConvertEncoding,
    menuConvertChineseChar,
    menuSimp2TradChinese,
    menuTrad2SimpChinese,
    menuKanji2TradChinese,
    menuKanji2SimpChinese,
    menuChinese2Kanji,
    menuSimp2TradClipboard,
    menuTrad2SimpClipboard,
    menuKanji2TradClipboard,
    menuKanji2SimpClipboard,
    menuChinese2KanjiClipboard,
    menuWordCount,

    // window
    menuToggleWindow,
    menuPreviousWindow,
    menuNextWindow,
    menuSublimeNavigation,
    menuCommandPalette,
    menuNavigateBack,
    menuNavigateForward,
    menuGotoAnything,
    menuToggleBookmark,
    menuNextBookmark,
    menuPreviousBookmark,
    menuClearBookmarks,
    menuOpenFolder,
    menuRefreshFolder,
    menuSideBar,
    menuFocusSideBar,
    menuDiffFiles,
    menuProjectSymbols,
    menuCancelIndex,
    menuGotoDefinition,
    menuGotoReferences,
    menuSelectNext,
    menuSkipNext,
    menuRemoveSelection,
    menuSplitLines,
    menuDuplicateLines,
    menuMoveLinesUp,
    menuMoveLinesDown,
    menuJoinLines,
    menuToggleComment,
    menuCompleteWord,
    menuInsertSnippet,
    menuFold,
    menuUnfold,
    menuUnfoldAll,
    menuRecordMacro,
    menuReplayMacro,
    menuSwitchWorkspace,
    menuWatchWorkspace,
    menuSplitView,
    menuOtherView,
    menuSingleView,
    menuOpenProject,
    menuSaveProjectAs,
    menuAddProjectFolder,
    menuEditingSettings,
    menuContextShortcuts,
    menuSaveMacro,
    menuRunSavedMacro,
    menuDeleteMacro,
    menuAddView,
    menuCloseView,
    menuGroupRight,
    menuGroupBelow,
    menuMergeGroups,
    menuBuild,
    menuCancelBuild,
    menuBuildOutput,
    menuNextBuildError,
    menuPreviousBuildError,
    menuConfigureExternal,
    menuRunExternal,
    menuCancelExternal,
    menuExternalOutput,
    menuUserManual,

    // Edit and View submenus
    menuMultipleSelections,
    menuLineOperations,
    menuInsert,
    menuFolding,
    menuChanges,
    menuMacros,
    menuWordWrap,
    menuLineMarkers,
    menuChangeTracking,
    menuAppearance,
    menuViewGroups,
    menuIndentation,
    menuTabAutoIndent,
    menuTabUseSpaces,
    menuTabWidth,
    menuIndentWidth,
    menuInheritIndentation,
    menuIndentOptions,
    menuDisplayOptions,
    menuDocumentHighlighting,
    menuHighlightInherit,
    menuHighlightBasic,
    menuHighlightFull,
    menuHighlightOff
};

wxString FindUserManual(const wxString &language, const wxArrayString &roots);

extern MadEditFrame *g_MainFrame;
extern void OnReceiveMessage(const wxString& files);

#endif

