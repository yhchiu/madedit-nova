// Exercise the actual child launcher on Linux and both Wine profiles.
#include "MadProcess.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " << #x << '\n'; return 1; } } while (0)

#ifdef _WIN32
int wmain(int argc, wchar_t **argv)
#else
int main(int argc, char **argv)
#endif
{
    if (argc > 1)
    {
        if (argc == 2)
        {
            const auto mode = fs::path(argv[1]).u8string();
            if (mode == "echo")
            {
                std::cout << std::string(128 * 1024, 'x') << std::flush;
                std::cerr << "diagnostic";
                std::cout << std::cin.rdbuf();
                return 0;
            }
            if (mode == "skip") return 0;
            std::cout << "ready\n" << std::flush;
            std::this_thread::sleep_for(std::chrono::seconds(10));
            return 2;
        }
        CHECK(argc == 5 && fs::path(argv[1]).u8string() == u8"原始 檔");
        CHECK(fs::path(argv[2]).empty() && fs::path(argv[3]).u8string() == "end\\");
        CHECK(fs::path(argv[4]).u8string() == "say \"ok\" & $x");
        CHECK(fs::exists("fixture.txt"));
        std::cout << "stdout" << std::flush;
        std::cerr << "stderr";
        return 7;
    }

    const auto exe = fs::absolute(argv[0]).u8string();
    auto home = fs::current_path();
    auto dir = home / fs::u8path(u8"process 測試 " + std::to_string(Clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    struct Cleanup
    {
        fs::path dir;
        ~Cleanup() { fs::remove_all(dir); }
    } cleanup{dir};
    std::ofstream(dir / "fixture.txt") << "test";
    std::string output;
    auto capture = [&](const char *s, size_t n) { output.append(s, n); return true; };
    CHECK(MadProcess::Run({exe, u8"原始 檔", "", "end\\", "say \"ok\" & $x"}, dir.u8string(),
                          true, {}, capture) == 7);
    CHECK(output == "stdoutstderr" && fs::current_path() == home);
    CHECK(MadProcess::Run({"not-a-madedit-program"}, dir.u8string(), true, {}, capture)
          == MadProcess::Unavailable);
    output.clear();
    auto start = Clock::now();
    CHECK(MadProcess::Run({exe, "wait"}, dir.u8string(), true, [&] { return !output.empty(); }, capture)
          == MadProcess::Failed);
    CHECK(output.find("ready") != std::string::npos && Clock::now() - start < std::chrono::seconds(5));
    CHECK(MadProcess::Run({exe, "wait"}, dir.u8string(), true, [] { return true; }, capture)
          == MadProcess::Failed);
    // Both directions exceed typical pipe buffers. The child writes first.
    std::string payload(512 * 1024, 'a');
    payload += u8"中文";
    auto deadline = Clock::now() + std::chrono::seconds(8);
    auto expired = [&] { return Clock::now() >= deadline; };
    for (const auto &cwd : {dir.u8string(), std::string()})
    {
        output.clear();
        CHECK(MadProcess::Run({exe, "echo"}, cwd, false, expired, capture, payload) == 0);
        CHECK(output == std::string(128 * 1024, 'x') + payload);
    }
    output.clear();
    CHECK(MadProcess::Run({exe, "echo"}, dir.u8string(), false, expired, capture, {}) == 0);
    CHECK(output == std::string(128 * 1024, 'x'));
    CHECK(MadProcess::Run({exe, "skip"}, dir.u8string(), false, expired, capture, payload)
          == MadProcess::Failed);
    CHECK(MadProcess::Run({exe, "echo"}, dir.u8string(), false, expired,
          [](const char *, size_t) { return false; }, payload) == MadProcess::Failed);
    output.clear();
    CHECK(MadProcess::Run({exe, "wait"}, dir.u8string(), false,
          [&] { return !output.empty() || expired(); }, capture, payload) == MadProcess::Failed);
    CHECK(!expired() && output.find("ready") != std::string::npos);
    return 0;
}
