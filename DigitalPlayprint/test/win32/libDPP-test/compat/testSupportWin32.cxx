// The Windows side of the DPP test support: the paths, the scratch directory,
// and running tools and code that may fail. The POSIX side is in
// ../../../linux/libDPP-test/libdpptest/libdpptest.cxx.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <crtdbg.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <thread>

#include "libdpptest.h"

#ifndef SIGKILL
#define SIGKILL 9
#define SIGALRM 14
#endif

namespace fs = std::filesystem;

namespace {

// The exit status of a child that its watchdog stopped.
const DWORD kChildTimedOut = 0xE0000001;

// What childExit() throws.
struct ChildExit { int status; };

std::string getEnv(const char *name)
{
    const char *value = getenv(name);
    return value != NULL ? value : "";
}

std::string mleRoot()
{
    std::string root = getEnv("MLE_ROOT");
    return root.empty() ? "C:/opt/MagicLantern" : root;
}

std::string lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return c == '\\' ? '/' : (char) tolower(c); });
    return text;
}

// Set up the process before any test runs.
struct ProcessSetup
{
    ProcessSetup()
    {
        // A failed assertion or a crash ends the process without a dialog.
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
        _set_error_mode(_OUT_TO_STDERR);
        _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
        for (int type : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT }) {
            _CrtSetReportMode(type, _CRTDBG_MODE_FILE);
            _CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
        }

        // An item keyword is looked up as the name of a DLL, so another Magic
        // Lantern installation must not be on the PATH.
        std::string root = lower(mleRoot()), path, entry;
        std::istringstream entries(getEnv("PATH"));
        while (std::getline(entries, entry, ';')) {
            std::string name = lower(entry);
            if (name.find("magiclantern/bin") != std::string::npos ||
                name.find("magiclantern/lib") != std::string::npos) {
                if (name.compare(0, root.size(), root) != 0)
                    continue;
            }
            path += (path.empty() ? "" : ";") + entry;
        }
        _putenv_s("PATH", path.c_str());
    }
} processSetup;

// Quote an argument as CommandLineToArgvW reads it.
std::string quote(const std::string &arg)
{
    if (! arg.empty() && arg.find_first_of(" \t\"") == std::string::npos)
        return arg;
    std::string quoted = "\"";
    size_t slashes = 0;
    for (char c : arg) {
        if (c == '\\') {
            slashes++;
            continue;
        }
        if (c == '"')
            quoted.append(slashes * 2 + 1, '\\');
        else
            quoted.append(slashes, '\\');
        slashes = 0;
        quoted += c;
    }
    quoted.append(slashes * 2, '\\');
    return quoted + "\"";
}

// Start a process with no input, and its output and errors in the handle.
bool start(const std::string &path, const std::string &commandLine,
           const std::string &workDir, HANDLE output, PROCESS_INFORMATION &process)
{
    SECURITY_ATTRIBUTES inherit = { sizeof(inherit), NULL, TRUE };
    HANDLE input = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ, &inherit, OPEN_EXISTING, 0, NULL);
    STARTUPINFOA startup = {};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = input;
    startup.hStdOutput = output;
    startup.hStdError = output;
    std::vector<char> line(commandLine.begin(), commandLine.end());
    line.push_back('\0');
    BOOL ok = CreateProcessA(path.c_str(), line.data(), NULL, NULL, TRUE, 0, NULL,
                             workDir.empty() ? NULL : workDir.c_str(), &startup, &process);
    CloseHandle(input);
    return ok != FALSE;
}

/*** Child processes ***/

// runInChild() runs its code in another copy of this program, which runs the
// same test. Starting one for every call would replay the test each time, so
// the child also runs the code of every later call, and writes each result to
// a file. When a call crashes or hangs, the next one starts a new child.
struct ChildState
{
    // In the parent: the test that the calls belong to, the number of the next
    // call, and the results that a child has reported.
    std::string test;
    int next = 0;
    std::map<int, dpptest::ChildResult> results;

    // In the child.
    bool running = false;            // Code of a call is running.
    std::atomic<int> current{ -1 };  // The call that the watchdog guards.
} state;

// The call that a child was started for, or -1 in the parent.
int firstCall()
{
    std::string value = getEnv("DPPTEST_CHILD");
    return value.empty() ? -1 : atoi(value.c_str());
}

// Add a line to the file of results: the call, how it ended and the status.
void report(int call, char how, int value)
{
    std::ofstream out(getEnv("DPPTEST_RESULTS"), std::ios::app);
    out << call << ' ' << how << ' ' << value << '\n';
}

void reportAbort(int)
{
    report(state.current, 's', SIGABRT);
    TerminateProcess(GetCurrentProcess(), 0);
}

dpptest::ChildResult exitedWith(int status)
{
    return { true, status, false, 0, false };
}

dpptest::ChildResult killedBy(int signal)
{
    return { false, 0, true, signal, signal == SIGALRM };
}

dpptest::ChildResult runInThisChild(int call, const std::function<void()> &code,
                                    int timeoutSeconds)
{
    signal(SIGABRT, reportAbort);
    state.current = call;
    std::thread([call, timeoutSeconds] {
        Sleep(timeoutSeconds * 1000);
        if (state.current == call)
            TerminateProcess(GetCurrentProcess(), kChildTimedOut);
    }).detach();

    int status = 0;
    state.running = true;
    try {
        code();
    } catch (const ChildExit &e) {
        status = e.status;
    } catch (...) {
        status = dpptest::kChildException;
    }
    state.running = false;
    state.current = -1;
    report(call, 'e', status);
    return exitedWith(status);
}

// Start a child at the call, and collect what it reports.
void runChildFrom(int call, const std::string &scratch)
{
    char self[MAX_PATH];
    GetModuleFileNameA(NULL, self, MAX_PATH);
    std::string results = scratch + "/child-results-" + std::to_string(GetCurrentProcessId()) + ".txt";
    DeleteFileA(results.c_str());

    _putenv_s("DPPTEST_CHILD", std::to_string(call).c_str());
    _putenv_s("DPPTEST_RESULTS", results.c_str());
    _putenv_s("DPPTEST_SCRATCH", scratch.c_str());

    SECURITY_ATTRIBUTES inherit = { sizeof(inherit), NULL, TRUE };
    HANDLE output = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &inherit, OPEN_EXISTING, 0, NULL);
    PROCESS_INFORMATION process = {};
    DWORD status = 1;
    bool started = start(self, quote(self) + " " + quote("--gtest_filter=" + state.test),
                         "", output, process);
    CloseHandle(output);
    _putenv_s("DPPTEST_CHILD", "");
    _putenv_s("DPPTEST_RESULTS", "");
    _putenv_s("DPPTEST_SCRATCH", "");
    if (! started)
        return;
    if (WaitForSingleObject(process.hProcess, 300 * 1000) != WAIT_OBJECT_0) {
        TerminateProcess(process.hProcess, kChildTimedOut);
        WaitForSingleObject(process.hProcess, INFINITE);
    }
    GetExitCodeProcess(process.hProcess, &status);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);

    std::ifstream in(results);
    int n, value, last = call - 1;
    char how;
    while (in >> n >> how >> value) {
        state.results[n] = how == 'e' ? exitedWith(value) : killedBy(value);
        last = n;
    }
    in.close();
    DeleteFileA(results.c_str());

    // A call that did not report is the one that ended the child.
    if (! state.results.count(call) || status == kChildTimedOut || status >= 0xC0000000)
        state.results.emplace(last + 1, status == kChildTimedOut ? killedBy(SIGALRM) : killedBy(SIGSEGV));
}

std::string currentTest()
{
    const ::testing::TestInfo *info = ::testing::UnitTest::GetInstance()->current_test_info();
    return std::string(info->test_suite_name()) + "." + info->name();
}

// The scratch directory of the running test.
std::string currentScratch;

} // anonymous namespace

/*** <unistd.h> ***/

unsigned int sleep(unsigned int seconds)
{
    Sleep(seconds * 1000);
    return 0;
}

int setenv(const char *name, const char *value, int overwrite)
{
    if (! overwrite && getenv(name) != NULL)
        return 0;
    return _putenv_s(name, value);
}

int unsetenv(const char *name)
{
    return _putenv_s(name, "");
}

namespace dpptest {

void childExit(int status)
{
    if (state.running)
        throw ChildExit{ status };
    _exit(status);
}

/*** Paths ***/

std::string toolPath(const char *name)
{
    std::string path = mleRoot() + "/bin64/" + name + ".exe";
    std::replace(path.begin(), path.end(), '\\', '/');
    return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES ? path : std::string();
}

/*** Scratch directory ***/

void ScratchFixture::SetUp()
{
    // A child uses the directory of its parent.
    m_dir = getEnv("DPPTEST_SCRATCH");
    if (m_dir.empty()) {
        static int count = 0;
        m_dir = std::string(DPPTEST_TMP_DIR) + "/dpptest-" +
                std::to_string(GetCurrentProcessId()) + "-" + std::to_string(count++);
        std::error_code ec;
        fs::remove_all(m_dir, ec);
        fs::create_directories(m_dir, ec);
        ASSERT_FALSE(ec) << "cannot create " << m_dir;
    }
    currentScratch = m_dir;
}

/*** Running tools and code that may fail ***/

ToolResult runTool(const std::string &tool,
                   const std::vector<std::string> &args,
                   const std::string &workDir,
                   int timeoutSeconds)
{
    ToolResult result = { -1, 0, false, "" };

    // A name without a directory is a tool in $MLE_ROOT/bin64.
    std::string path = tool.find_first_of("/\\") == std::string::npos ? toolPath(tool.c_str()) : tool;
    if (path.empty()) {
        result.output = "tool not installed: " + tool;
        return result;
    }

    SECURITY_ATTRIBUTES inherit = { sizeof(inherit), NULL, TRUE };
    HANDLE readEnd, writeEnd;
    if (! CreatePipe(&readEnd, &writeEnd, &inherit, 0)) {
        result.output = "cannot create a pipe";
        return result;
    }
    SetHandleInformation(readEnd, HANDLE_FLAG_INHERIT, 0);

    std::string line = quote(path);
    for (const std::string &arg : args)
        line += " " + quote(arg);
    _putenv_s("MLE_ROOT", mleRoot().c_str());
    PROCESS_INFORMATION process = {};
    bool started = start(path, line, workDir, writeEnd, process);
    CloseHandle(writeEnd);
    if (! started) {
        CloseHandle(readEnd);
        result.output = "cannot run " + path;
        return result;
    }

    // Read the output in a thread, so that the wait for the tool has a limit.
    std::thread reader([&] {
        char buffer[4096];
        DWORD n;
        while (ReadFile(readEnd, buffer, sizeof(buffer), &n, NULL) && n > 0)
            result.output.append(buffer, n);
    });
    if (WaitForSingleObject(process.hProcess, timeoutSeconds * 1000) != WAIT_OBJECT_0) {
        result.timedOut = true;
        TerminateProcess(process.hProcess, 1);
        WaitForSingleObject(process.hProcess, INFINITE);
    }
    reader.join();
    CloseHandle(readEnd);

    DWORD status = 0;
    GetExitCodeProcess(process.hProcess, &status);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
    if (result.timedOut)
        result.signal = SIGKILL;
    else if (status >= 0xC0000000) {
        result.signal = SIGSEGV;
        result.output += "the tool ended with the exception " + std::to_string(status) + "\n";
    }
    else
        result.status = static_cast<int>(status);

    // Text is written with CR LF line ends on Windows.
    result.output.erase(std::remove(result.output.begin(), result.output.end(), '\r'),
                        result.output.end());
    return result;
}

ChildResult runInChild(const std::function<void()> &code, int timeoutSeconds)
{
    std::string test = currentTest();
    if (state.test != test) {
        state.test = test;
        state.next = 0;
        state.results.clear();
    }
    int call = state.next++;

    int first = firstCall();
    if (first >= 0) {
        // The calls before the first were run by an earlier child.
        return call < first ? exitedWith(0) : runInThisChild(call, code, timeoutSeconds);
    }

    fflush(NULL);
    if (! state.results.count(call)) {
        fs::path scratch = currentScratch;
        std::error_code ec;
        if (currentScratch.empty() || ! fs::exists(scratch, ec)) {
            currentScratch = DPPTEST_TMP_DIR;
        }
        runChildFrom(call, currentScratch);
    }
    auto found = state.results.find(call);
    return found != state.results.end() ? found->second : ChildResult{ false, 0, false, 0, false };
}

} // namespace dpptest
