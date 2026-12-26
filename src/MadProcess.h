#ifndef MADEDIT_PROCESS_H
#define MADEDIT_PROCESS_H

#include <functional>
#include <string>
#include <vector>

// Worker-only child process. Arguments are literal UTF-8 strings. The
// consumer must bound its storage and can return false to abort the child.
namespace MadProcess
{
using Stop = std::function<bool()>;
using Consume = std::function<bool(const char *, size_t)>;
constexpr int Failed = -1, Unavailable = -2;
int Run(const std::vector<std::string> &args, const std::string &directory,
        bool mergeErrors, const Stop &stop, const Consume &consume,
        const std::string &input = {});
}
#endif
