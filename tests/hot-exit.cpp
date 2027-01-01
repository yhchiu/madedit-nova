// Each invocation runs the real application startup and shutdown on the same
// isolated profile. Intercept only modal user choices, including startup errors.
#include "MadEditApp.h"
#include "MadEditFrame.h"
#include "MadEdit/MadEdit.h"
#include "MadOptionsDialog.h"
#include <wx/file.h>
#include <wx/modalhook.h>
#include <stdexcept>
#include <wx/stopwatch.h>
#include <sys/resource.h>
#include <csignal>

extern MadEdit *g_ActiveMadEdit;
extern bool g_DoNotSaveSettings;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (0)

class Choices : public wxModalDialogHook
{
public:
    int answer = wxID_CANCEL;
    int prompts = 0, warnings = 0, reviews = 0;
    bool enable = true, skip = false;
    wxString destination;
    int Enter(wxDialog *dialog) override
    {
        if (auto *options = dynamic_cast<MadOptionsDialog *>(dialog))
        {
            if (reviews)
            {
                CHECK(reviews == 1 && skip && !g_DoNotSaveSettings);
                CHECK(!g_MainFrame->m_Config->ReadBool("/MadEdit/HotExit", false));
                CHECK(options->WxCheckBoxHotExit->IsChecked() && options->WxCheckBoxDoNotSaveSettings->IsChecked());
                return wxID_OK;
            }
            options->WxCheckBoxHotExit->SetValue(enable);
            options->WxCheckBoxDoNotSaveSettings->SetValue(skip);
            return wxID_OK;
        }
        if (auto *file = dynamic_cast<wxFileDialog *>(dialog))
        {
            if (destination.empty()) return wxID_CANCEL;
            file->SetPath(destination);
            // GTK changes the current directory asynchronously.
            wxStopWatch elapsed;
            while (file->GetPath() != destination && elapsed.Time() < 2000)
            {
                wxTheApp->Yield();
                wxMilliSleep(2);
            }
            CHECK(file->GetPath() == destination);
            return wxID_OK;
        }
        if (auto *message = dynamic_cast<wxMessageDialog *>(dialog))
        {
            if (message->GetCaption() == "Confirm changes")
            {
                CHECK(message->GetMessageDialogStyle() & wxCANCEL_DEFAULT);
                CHECK(message->GetMessage().Contains(enable ? "without encryption" : "Turn off Hot Exit"));
                CHECK(message->GetMessage().Contains("Skip saving settings") == skip);
                ++reviews;
                return skip && reviews == 1 ? wxID_CANCEL : wxID_OK;
            }
            if (message->GetCaption() == "Hot Exit" || message->GetCaption() == "Periodic crash recovery")
            {
                ++warnings;
                return wxID_OK;
            }
            if (message->GetMessage().StartsWith("Do you want to save"))
            {
                ++prompts;
                return answer;
            }
            if (message->GetMessage().StartsWith("Cannot save")) return wxID_OK;
        }
        throw std::runtime_error("unexpected dialog");
    }
};

static void writeBytes(const wxString &path, const std::string &bytes)
{
    wxFile file(path, wxFile::write);
    CHECK(file.IsOpened() && file.Write(bytes.data(), bytes.size()) == bytes.size() && file.Close());
}

static std::string readBytes(const wxString &path)
{
    wxFile file(path);
    CHECK(file.IsOpened() && file.Length() >= 0);
    std::string bytes(size_t(file.Length()), ' ');
    CHECK(file.Read(bytes.data(), bytes.size()) == wxFileOffset(bytes.size()));
    return bytes;
}

static std::string content()
{
    MadDocumentSnapshot doc;
    CHECK(g_ActiveMadEdit->ReadSnapshot(1024, doc) == MadReadResult::Success);
    return std::string(doc.bytes.begin(), doc.bytes.end());
}

class SessionApp : public MadEditApp
{
    Choices choices;
    wxString step;

    void exercise()
    {
        auto *frame = g_MainFrame;
        auto *cfg = wxConfigBase::Get(false);
        if (step == "reopen")
        {
            CHECK(cfg->Read("/KeyBindings/Ctrl-Slash", "").Contains("menuToggleComment"));
            CHECK(StringToShortCut("Ctrl-Slash") == StringToShortCut("Ctrl-/"));
            CHECK(MadEdit::ms_KeyBindings.GetKeyByMenuText("menuToggleComment") == "Ctrl-/");
        }
        wxString profile;
        CHECK(wxGetEnv("MADEDIT_TEST_PROFILE", &profile));
        const auto folder = profile + "/session";
        const auto batch = folder + "/tabs.bin";
        const auto original = wxGetCwd() + "/original.txt";
        const auto other = wxGetCwd() + "/clean.txt";
        const auto saved = wxGetCwd() + "/saved.txt";
        const std::string base = "\xa4\xa4\r\n", edited = "\xa4\xa4!";
        const std::string draft = "\xef\xbb\xbf草稿";

        const auto recovery = profile + "/recovery";
        auto wait = [&] {
            wxStopWatch elapsed;
            while (frame->Recovery().Pending() && elapsed.Time() < 8000)
            {
                wxTheApp->Yield();
                wxMilliSleep(10);
            }
            CHECK(!frame->Recovery().Pending());
        };
        if (step == "recovery-seed")
        {
            CHECK(!cfg->ReadBool("/MadEdit/HotExit", false) && !wxDirExists(recovery));
            writeBytes(original, base);
            CHECK(g_ActiveMadEdit->LoadFromFile(original, "BIG5"));
            g_ActiveMadEdit->SetText(L"中!");
            CHECK(frame->ExecuteCommand("menuAddView") && !frame->Recovery().Pending());
            g_ActiveMadEdit->SetEditMode(emHexMode);
            frame->ToggleFeature(MadFeature::PeriodicRecovery);
            CHECK(!frame->Recovery().Pending());
            g_ActiveMadEdit->SetEditMode(emTextMode);
            CHECK(frame->Recovery().Pending());
            cfg->Write("/MadEdit/MaxTextFileSize", 3L);
            frame->ApplyPerformance(frame->Performance());
            CHECK(!frame->Recovery().Pending());
            cfg->Write("/MadEdit/MaxTextFileSize", 10000000L);
            frame->ApplyPerformance(frame->Performance());
            frame->OpenFile("", false);
            g_ActiveMadEdit->SetText("old");
            g_ActiveMadEdit->SetText("new");
            // Five dirty documents must drain after one shared idle wait.
            for (int i = 0; i < 3; ++i)
            {
                frame->OpenFile("", false);
                g_ActiveMadEdit->SetText("discard");
            }
            CHECK(frame->Recovery().Pending());
            wait();
            CHECK(frame->Recovery().Count() == 5);
            choices.answer = wxID_NO;
            for (int i = 4; i >= 2; --i) frame->CloseFile(i);
            frame->SetPageFocus(1);
            CHECK(content() == "new" && frame->Recovery().Count() == 2);
            g_ActiveMadEdit->SetText("unpublished");
            frame->ToggleFeature(MadFeature::PeriodicRecovery);
            CHECK(frame->Recovery().Count() == 2 && !frame->Recovery().Pending());
            CHECK(!wxFileExists(batch));
            frame->ToggleFeature(MadFeature::PeriodicRecovery);
            CHECK(frame->Recovery().Pending());
            // Abrupt stop before the next idle period and normal shutdown.
            std::_Exit(0);
        }
        if (step == "recovery-reopen")
        {
            CHECK(choices.warnings == 1 && frame->OpenedFileCount() == 2);
            CHECK(frame->Recovery().Count() == 2 && !frame->Recovery().Pending());
            bool found = false;
            for (int i = 0; i < frame->OpenedFileCount(); ++i)
            {
                frame->SetPageFocus(i);
                if (content() == edited)
                {
                    found = true;
                    break;
                }
            }
            CHECK(found && g_ActiveMadEdit->GetFileName().empty());
            choices.answer = wxID_NO;
            frame->CloseFile(frame->EditorAt(0) == g_ActiveMadEdit ? 0 : 1);
            CHECK(frame->Recovery().Count() == 1 && readBytes(original) == "edit");
            CHECK(content() == "new" && g_ActiveMadEdit->IsModified());
            cfg->Write("/MadEdit/HotExit", true);
            CHECK(frame->Close() && wxFileExists(batch));
            return;
        }
        if (step == "both-seed")
        {
            CHECK(frame->OpenedFileCount() == 1 && content() == "new");
            g_ActiveMadEdit->SetText("latest");
            wait();
            CHECK(frame->Recovery().Count() == 1 && wxFileExists(batch));
            std::_Exit(0);
        }
        if (step == "both-reopen")
        {
            CHECK(frame->OpenedFileCount() == 1 && content() == "latest");
            CHECK(frame->Recovery().Count() == 1 && !frame->Recovery().Pending());
            frame->ToggleFeature(MadFeature::PeriodicRecovery);
            choices.destination = saved;
            CHECK(frame->ExecuteCommand("menuSaveAs"));
            CHECK(frame->Recovery().Count() == 0 && !wxFileExists(batch));
            CHECK(readBytes(saved) == "latest" && frame->Close());
            return;
        }
        if (step == "after-upgrade")
        {
            CHECK(frame->OpenedFileCount() == 1 && g_ActiveMadEdit->GetFileName() == saved);
            CHECK(!g_ActiveMadEdit->IsModified() && content() == "latest");
            CHECK(!choices.warnings && frame->Recovery().Count() == 0 && frame->Close());
            return;
        }
        if (step == "seed")
        {
            CHECK(!cfg->ReadBool("/MadEdit/HotExit", false) && !wxDirExists(folder));
            CHECK(frame->ExecuteCommand("menuOptions"));
            CHECK(choices.reviews == 1 && cfg->ReadBool("/MadEdit/HotExit", false));
            writeBytes(original, base);
            writeBytes(other, "other");
            CHECK(g_ActiveMadEdit->LoadFromFile(original, "BIG5"));
            g_ActiveMadEdit->SetText(L"中!");
            CHECK(content() == edited);
            g_ActiveMadEdit->SetCaretPosition(0);
            CHECK(frame->ExecuteCommand("menuAddView") && frame->ExecuteCommand("menuAddView"));
            g_ActiveMadEdit->SetCaretPosition(2);
            frame->OpenFile("", false);
            g_ActiveMadEdit->SetEncoding("UTF-8");
            g_ActiveMadEdit->SetText(L"草稿");
            g_ActiveMadEdit->ToggleBOM();
            g_ActiveMadEdit->SetEditMode(emColumnMode);
            g_ActiveMadEdit->SetCaretPosition(3);
            g_ActiveMadEdit->SetInsertNewLineType(nltMAC);
            CHECK(content() == draft);
            frame->OpenFile("", false);
            g_ActiveMadEdit->SetText("second");
            g_ActiveMadEdit->SetEditMode(emHexMode);
            g_ActiveMadEdit->SetCaretPosition(4);
            frame->OpenFile("", false);
            frame->OpenFile(other, true, true);
            frame->SetPageFocus(1);
            CHECK(frame->Close() && !choices.prompts && !choices.warnings);
            CHECK(readBytes(original) == base && wxFileExists(batch));
            return;
        }
        if (step == "corrupt" || step == "disabled" || step == "private")
        {
            CHECK(choices.warnings == (step == "corrupt"));
            const auto before = wxFileExists(batch) ? readBytes(batch) : std::string{};
            if (step == "private")
            {
                choices.skip = true;
                CHECK(frame->ExecuteCommand("menuOptions") && g_DoNotSaveSettings && choices.reviews == 2);
                frame->ToggleFeature(MadFeature::PeriodicRecovery);
            }
            frame->OpenFile("", false);
            g_ActiveMadEdit->SetText("sensitive");
            CHECK(!frame->Recovery().Pending() && !wxDirExists(recovery));
            CHECK(!frame->Close() && choices.prompts == 1 && content() == "sensitive");
            choices.answer = wxID_NO;
            CHECK(frame->Close() && choices.prompts == 2);
            CHECK(before.empty() ? !wxFileExists(batch) : readBytes(batch) == before);
            return;
        }

        bool conflict = step == "conflict" || step == "missing";
        CHECK(choices.warnings == int(conflict) && choices.prompts == 0);
        CHECK(frame->OpenedFileCount() == 5 && g_ActiveMadEdit->IsModified());
        CHECK(frame->GetTitle().Contains("NoName1*"));
        CHECK(content() == draft && g_ActiveMadEdit->GetCaretPosition() == 3);
        CHECK(g_ActiveMadEdit->GetEditMode() == emColumnMode && g_ActiveMadEdit->HasBOM());
        CHECK(g_ActiveMadEdit->GetInsertNewLineType() == nltMAC);
        frame->SetPageFocus(2);
        CHECK(content() == "second" && g_ActiveMadEdit->GetCaretPosition() == 4);
        CHECK(g_ActiveMadEdit->GetEditMode() == emHexMode && g_ActiveMadEdit->IsModified());
        frame->SetPageFocus(3);
        CHECK(content().empty() && !g_ActiveMadEdit->IsModified());
        frame->SetPageFocus(4);
        CHECK(g_ActiveMadEdit->GetFileName() == other && !g_ActiveMadEdit->IsModified());
        frame->SetPageFocus(0);
        CHECK(content() == edited && g_ActiveMadEdit->IsModified());
        CHECK(g_ActiveMadEdit->GetEncodingName() == "BIG5" && g_ActiveMadEdit->GetCaretPosition() == 2);
        CHECK(conflict ? g_ActiveMadEdit->GetFileName().empty() : g_ActiveMadEdit->GetFileName() == original);
        if (step == "reopen")
        {
            CHECK(g_ActiveMadEdit->ViewCount() == 3);
            CHECK(frame->ExecuteCommand("menuOtherView") && g_ActiveMadEdit->GetCaretPosition() == 0);
            CHECK(frame->ExecuteCommand("menuOtherView") && frame->ExecuteCommand("menuOtherView"));
        }
        g_ActiveMadEdit->SetText("temporary");
        g_ActiveMadEdit->Undo();
        CHECK(content() == edited && g_ActiveMadEdit->IsModified());
        if (step == "reopen")
        {
            CHECK(readBytes(original) == base);
            const auto previous = readBytes(batch);
            CHECK(wxMkdir(folder + "/tabs.new"));
            CHECK(!frame->Close() && choices.prompts == 1 && choices.warnings == 1);
            CHECK(content() == edited && frame->OpenedFileCount() == 5 && readBytes(batch) == previous);
            CHECK(wxRmdir(folder + "/tabs.new"));
            cfg->Write("/MadEdit/MaxSizeToLoad", 1L);
            CHECK(!frame->Close() && choices.prompts == 2 && choices.warnings == 2);
            CHECK(content() == edited && readBytes(batch) == previous);
            cfg->Write("/MadEdit/MaxSizeToLoad", 20000000L);
            frame->SetPageFocus(1);
            CHECK(frame->Close() && choices.prompts == 2 && readBytes(original) == base);
            return;
        }
        if (step == "external")
        {
            auto stamp = wxFileName(original).GetModificationTime();
            writeBytes(original, "edit");
            CHECK(wxFileName(original).SetTimes(nullptr, &stamp, nullptr));
            frame->SetPageFocus(1);
            CHECK(frame->Close() && !choices.prompts);
            return;
        }
        CHECK(conflict && frame->GetTitle().Contains("Recovered"));
        const auto previous = readBytes(batch);
        frame->CloseFile(0);
        CHECK(choices.prompts == 1 && frame->OpenedFileCount() == 5 && readBytes(batch) == previous);
        choices.answer = wxID_YES;
        choices.destination = saved;
        {
            // Force a short write even when running as a privileged user.
            struct rlimit originalLimit;
            CHECK(!getrlimit(RLIMIT_FSIZE, &originalLimit));
            auto limit = originalLimit;
            limit.rlim_cur = 1;
            const auto previousHandler = std::signal(SIGXFSZ, SIG_IGN);
            wxLogNull quiet;
            CHECK(!setrlimit(RLIMIT_FSIZE, &limit));
            frame->CloseFile(0);
            CHECK(!setrlimit(RLIMIT_FSIZE, &originalLimit));
            std::signal(SIGXFSZ, previousHandler);
        }
        CHECK(readBytes(saved).size() == 1);
        CHECK(frame->OpenedFileCount() == 5 && content() == edited && g_ActiveMadEdit->IsModified());
        CHECK(readBytes(batch) == previous);
        CHECK(frame->ExecuteCommand("menuSaveAs"));
        CHECK(!g_ActiveMadEdit->IsModified() && readBytes(saved) == edited);
        CHECK(readBytes(batch).find(edited) == std::string::npos);
        choices.answer = wxID_NO;
        frame->CloseFile(1);
        CHECK(frame->OpenedFileCount() == 4 && readBytes(batch).find(draft) == std::string::npos);
        choices.enable = false;
        CHECK(frame->ExecuteCommand("menuOptions") && !cfg->ReadBool("/MadEdit/HotExit", true));
        CHECK(choices.reviews == 1 && frame->Close() && !wxFileExists(batch));
        CHECK(step == "missing" ? !wxFileExists(original) : readBytes(original) == "edit");
    }

public:
    bool OnInit() override
    {
        CHECK(wxGetEnv("MADEDIT_TEST_STEP", &step));
        choices.Register();
        if (!MadEditApp::OnInit()) return false;
        CHECK(GetAppDisplayName() == "MadEdit Nova");
        CHECK(GetAppName() == "madedit-nova");
        return true;
    }
    int OnRun() override
    {
        int result = 0;
        CallAfter([&] {
            try { exercise(); }
            catch (const std::exception &e)
            {
                fprintf(stderr, "Hot Exit %s failed at %s\n", step.ToStdString().c_str(), e.what());
                result = 1;
                ExitMainLoop();
            }
        });
        wxApp::OnRun();
        return result;
    }
};
wxIMPLEMENT_APP(SessionApp);
