// The Windows side of the Runtime Engine test support: running code that may
// fail in a child process, the memory limit and the heap in use. The POSIX
// side is in ../../../linux/libMLERT-test/libmlerttest/fixtures.cxx.

#include <windows.h>
#include <crtdbg.h>
#include <malloc.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include <string>

#include "fixtures.h"
#include "sys/resource.h"

namespace {

// The exit status of a child that ended with abort() (a failed assertion).
const DWORD kChildAborted = 0xE0000002;
// The exit status of a child that its parent stopped.
const DWORD kChildTimedOut = 0xE0000001;

void abortHandler(int)
{
    TerminateProcess(GetCurrentProcess(), kChildAborted);
}

// A failed assertion or a crash ends the process without a dialog.
struct ProcessSetup
{
    ProcessSetup()
    {
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX |
                     SEM_NOOPENFILEERRORBOX);
        _set_error_mode(_OUT_TO_STDERR);
        _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
        for (int type : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT })
        {
            _CrtSetReportMode(type, _CRTDBG_MODE_FILE);
            _CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
        }
    }
} processSetup;

// The number of the runInChild() calls of the running test so far.
std::string g_test;
int g_calls = 0;

// The call that this process was started to run, or -1 in the parent.
int childCall()
{
    static const int call = [] {
        const char *value = getenv("MLERTTEST_CHILD");
        int n = value != NULL ? atoi(value) : -1;
        // A process that the child starts is not the child.
        _putenv_s("MLERTTEST_CHILD", "");
        return n;
    }();
    return call;
}

std::string currentTest()
{
    const ::testing::TestInfo *info =
        ::testing::UnitTest::GetInstance()->current_test_info();
    return std::string(info->test_suite_name()) + "." + info->name();
}

int nextCall()
{
    std::string test = currentTest();
    if (test != g_test)
    {
        g_test = test;
        g_calls = 0;
    }
    return g_calls;
}

} // anonymous namespace

bool childSkipsNextCall()
{
    return childCall() >= 0 && nextCall() < childCall();
}

// Windows has no fork(), so the child is another copy of this program that
// runs the same test up to this call, and then runs the function. Each call
// gets its own process, so it starts with the state that a forked child has.
ChildResult runInChild(void (*fn)(void), unsigned int seconds)
{
    ChildResult result = { false, -1, 0 };
    int child = childCall();
    nextCall();
    int call = g_calls++;

    if (child >= 0)
    {
        if (call < child)
        {
            // An earlier call: another process runs it.
            result.exited = true;
            result.code = 0;
            return result;
        }
        signal(SIGABRT, abortHandler);
        // An exception must not go back to the test in the child.
        try
        {
            fn();
        }
        catch (...)
        {
            fflush(stdout);
            _exit(kChildThrew);
        }
        fflush(stdout);
        _exit(0);
    }

    fflush(NULL);
    char self[MAX_PATH];
    GetModuleFileNameA(NULL, self, MAX_PATH);
    std::string line = "\"" + std::string(self) + "\" \"--gtest_filter=" + g_test +
        "\" --gtest_catch_exceptions=0";

    SECURITY_ATTRIBUTES inherit = { sizeof(inherit), NULL, TRUE };
    HANDLE nul = CreateFileA("NUL", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_EXISTING, 0, NULL);
    STARTUPINFOA startup = {};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = nul;
    startup.hStdOutput = nul;
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process = {};

    _putenv_s("MLERTTEST_CHILD", std::to_string(call).c_str());
    BOOL started = CreateProcessA(self, &line[0], NULL, NULL, TRUE, 0, NULL, NULL,
                                  &startup, &process);
    _putenv_s("MLERTTEST_CHILD", "");
    CloseHandle(nul);
    if (! started)
        return result;

    // The time limit, and time to start the program and to get to the call.
    DWORD status = 0;
    if (WaitForSingleObject(process.hProcess, (seconds + 10) * 1000) != WAIT_OBJECT_0)
    {
        TerminateProcess(process.hProcess, kChildTimedOut);
        WaitForSingleObject(process.hProcess, INFINITE);
    }
    GetExitCodeProcess(process.hProcess, &status);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);

    if (status == kChildTimedOut)
        result.signal = SIGALRM;
    else if (status == kChildAborted)
        result.signal = SIGABRT;
    else if (status >= 0xC0000000)
        result.signal = SIGSEGV;
    else
    {
        result.exited = true;
        result.code = static_cast<int>(status);
    }
    return result;
}

int setrlimit(int resource, const struct rlimit *limit)
{
    if (resource != RLIMIT_AS)
        return -1;
    HANDLE job = CreateJobObjectA(NULL, NULL);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info = {};
    info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_PROCESS_MEMORY;
    info.ProcessMemoryLimit = limit->rlim_cur;
    // The job lasts as long as the process, so its handle is not closed.
    return job != NULL &&
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &info, sizeof(info)) &&
        AssignProcessToJobObject(job, GetCurrentProcess()) ? 0 : -1;
}

struct mallinfo2 mallinfo2(void)
{
    struct mallinfo2 info = { 0 };
#if defined(_DEBUG)
    // The debug heap counts the bytes of the blocks that were not freed.
    _CrtMemState state;
    _CrtMemCheckpoint(&state);
    info.uordblks = state.lSizes[_NORMAL_BLOCK] + state.lSizes[_CLIENT_BLOCK];
#else
    _HEAPINFO entry = {};
    while (_heapwalk(&entry) == _HEAPOK)
        if (entry._useflag == _USEDENTRY)
            info.uordblks += entry._size;
#endif
    return info;
}
