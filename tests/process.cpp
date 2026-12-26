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
    return 0;
}
