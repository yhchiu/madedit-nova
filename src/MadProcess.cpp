#include "MadProcess.h"
#include <filesystem>
#include <algorithm>
#ifdef _WIN32
#include <windows.h>
#else
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

namespace MadProcess
{
namespace
{
#ifdef _WIN32
struct Handle
{
    HANDLE value = nullptr;
    void Close() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); value = nullptr; }
    ~Handle() { Close(); }
};

// Windows CRT quoting doubles trailing backslashes and those preceding
// an embedded quote. Always quote, including empty arguments.
std::wstring Quote(const std::wstring &arg)
{
    std::wstring result = L"\"";
    size_t slashes = 0;
    for (wchar_t c : arg)
    {
        if (c == L'\\') { ++slashes; continue; }
        result.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0;
        result += c;
    }
    result.append(slashes * 2, L'\\');
    return result + L'"';
}
#else
// Debian 10's posix_spawn has no chdir action. Prepare the executable
// search before fork and use only async-signal-safe calls in the child.
pid_t Spawn(char **argv, const std::string &directory, int writer, bool mergeErrors)
{
    if (directory.empty())
    {
        posix_spawn_file_actions_t actions;
        if (posix_spawn_file_actions_init(&actions)) return -1;
        posix_spawnattr_t attr;
        pid_t pid = -1;
        if (!posix_spawnattr_init(&attr))
        {
            if (!posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0) &&
                !posix_spawn_file_actions_adddup2(&actions, writer, STDOUT_FILENO) &&
                !(mergeErrors ? posix_spawn_file_actions_adddup2(&actions, writer, STDERR_FILENO) :
                  posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0)) &&
                !posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETPGROUP) &&
                !posix_spawnattr_setpgroup(&attr, 0) &&
                posix_spawnp(&pid, *argv, &actions, &attr, argv, environ)) pid = -1;
            posix_spawnattr_destroy(&attr);
        }
        posix_spawn_file_actions_destroy(&actions);
        return pid;
    }

    std::string program(*argv);
    if (program.find('/') == std::string::npos)
    {
        const char *path = std::getenv("PATH");
        std::string paths = path ? path : "/bin:/usr/bin";
        for (size_t i = 0; ; )
        {
            auto end = paths.find(':', i);
            auto dir = paths.substr(i, end - i);
            if (dir.empty() || dir[0] != '/') dir = directory + "/" + dir;
            auto candidate = dir + "/" + program;
            std::error_code ec;
            if (!access(candidate.c_str(), X_OK) && std::filesystem::is_regular_file(candidate, ec))
            {
                program = candidate;
                break;
            }
            if (end == std::string::npos) return -1;
            i = end + 1;
        }
    }
    const char *exe = program.c_str(), *cwd = directory.c_str();
    pid_t pid = fork();
    if (!pid)
    {
        if (setpgid(0, 0) || chdir(cwd) || dup2(writer, STDOUT_FILENO) < 0 ||
            (mergeErrors && dup2(writer, STDERR_FILENO) < 0)) _exit(126);
        close(STDIN_FILENO);
        if (open("/dev/null", O_RDONLY) != STDIN_FILENO) _exit(126);
        for (int fd = 3; fd < FD_SETSIZE; ++fd) close(fd);
        execv(exe, argv);
        _exit(127);
    }
    if (pid > 0) setpgid(pid, pid);
    return pid;
}
#endif
}

int Run(const std::vector<std::string> &args, const std::string &directory,
        bool mergeErrors, const Stop &stop, const Consume &consume)
{
    if (args.empty() || args.front().empty() || (stop && stop())) return Failed;
    char buffer[16384];
    bool ok = true;
    auto running = [&] { return ok && !(stop && stop()); };
    auto receive = [&](size_t n) {
        // Even allocation failures in a consumer must reap the child.
        try { ok = consume(buffer, n); }
        catch (...) { ok = false; }
    };
#ifdef _WIN32
    namespace fs = std::filesystem;
    const auto cwd = fs::u8path(directory);
    auto exe = fs::u8path(args.front());
    if (exe.has_parent_path()) exe = cwd / exe;
    else
    {
        wchar_t path[32768], binary[32768];
        DWORD length = GetEnvironmentVariableW(L"PATH", path, 32768);
        if (!length || length >= 32768) return Unavailable;
        length = SearchPathW(path, exe.c_str(), L".exe", 32768, binary, nullptr);
        if (!length || length >= 32768) return Unavailable;
        exe = binary;
    }
    std::wstring line;
    for (auto &arg : args)
    {
        if (!line.empty()) line += L' ';
        line += Quote(fs::u8path(arg).wstring());
    }
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    Handle reader, writer, null, job;
    if (!CreatePipe(&reader.value, &writer.value, &sa, 0) ||
        !SetHandleInformation(reader.value, HANDLE_FLAG_INHERIT, 0)) return Failed;
    null.value = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             &sa, OPEN_EXISTING, 0, nullptr);
    if (null.value == INVALID_HANDLE_VALUE) return Failed;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = null.value;
    startup.hStdOutput = writer.value;
    startup.hStdError = mergeErrors ? writer.value : null.value;
    PROCESS_INFORMATION process{};
    // Start suspended to contain compiler children before any can spawn.
    if (!directory.empty())
    {
        job.value = CreateJobObjectW(nullptr, nullptr);
        if (!job.value) return Failed;
    }
    if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, TRUE,
                        CREATE_NO_WINDOW | (job.value ? CREATE_SUSPENDED : 0),
                        nullptr, directory.empty() ? nullptr : cwd.c_str(), &startup, &process))
        return Unavailable;
    Handle child{process.hProcess}, thread{process.hThread};
    writer.Close();
    if (job.value && (!AssignProcessToJobObject(job.value, child.value) ||
                      ResumeThread(thread.value) == DWORD(-1)))
    {
        TerminateProcess(child.value, 1);
        return Failed;
    }
    while (running())
    {
        DWORD ready = 0;
        if (!PeekNamedPipe(reader.value, nullptr, 0, nullptr, &ready, nullptr))
        {
            ok = GetLastError() == ERROR_BROKEN_PIPE;
            break;
        }
        if (ready)
        {
            DWORD n = 0;
            if (!ReadFile(reader.value, buffer, sizeof(buffer), &n, nullptr)) { ok = false; break; }
            receive(n);
        }
        else if (WaitForSingleObject(child.value, 15) == WAIT_OBJECT_0)
        {
            if (!PeekNamedPipe(reader.value, nullptr, 0, nullptr, &ready, nullptr) || !ready) break;
        }
    }
    while (running() && WaitForSingleObject(child.value, 15) == WAIT_TIMEOUT) {}
    if (!running())
    {
        if (job.value) TerminateJobObject(job.value, 1);
        else TerminateProcess(child.value, 1);
        WaitForSingleObject(child.value, 2000);
        return Failed;
    }
    DWORD code;
    return GetExitCodeProcess(child.value, &code) ? int(code) : Failed;
#else
    std::vector<char *> argv;
    for (const auto &arg : args) argv.push_back(const_cast<char *>(arg.c_str()));
    argv.push_back(nullptr);
    int fd[2];
#ifdef __linux__
    if (pipe2(fd, O_CLOEXEC)) return Failed;
#else
    if (pipe(fd)) return Failed;
    fcntl(fd[0], F_SETFD, FD_CLOEXEC);
    fcntl(fd[1], F_SETFD, FD_CLOEXEC);
#endif
    pid_t pid = Spawn(argv.data(), directory, fd[1], mergeErrors);
    close(fd[1]);
    if (pid < 0) { close(fd[0]); return Unavailable; }
    int code = 0;
    bool finished = false;
    while (running())
    {
        pollfd stream{fd[0], POLLIN, 0};
        int ready = poll(&stream, 1, 20);
        if (ready < 0 && errno == EINTR) continue;
        if (ready < 0) break;
        if (!ready) continue;
        {
            auto n = read(fd[0], buffer, sizeof(buffer));
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) break;
            if (n) { receive(size_t(n)); continue; }
        }
        auto child = waitpid(pid, &code, WNOHANG);
        if (child == pid) { finished = true; break; }
        if (child < 0 && errno != EINTR) { ok = false; finished = true; break; }
        poll(nullptr, 0, 15);
    }
    close(fd[0]);
    if (!finished)
    {
        kill(-pid, SIGKILL);
        while (waitpid(pid, &code, 0) < 0 && errno == EINTR) {}
        return Failed;
    }
    return ok && WIFEXITED(code) ? WEXITSTATUS(code) : Failed;
#endif
}
}
