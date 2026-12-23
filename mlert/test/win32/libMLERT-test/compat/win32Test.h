// What the test sources use from Linux, under Windows names. CMake includes
// this file before each of them (/FI).

#ifndef _MLERTTEST_WIN32_H_
#define _MLERTTEST_WIN32_H_

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <process.h>
#include <signal.h>
#include <stddef.h>

#ifndef SIGKILL
#define SIGKILL 9
#define SIGALRM 14
#endif

#define getpid _getpid

// The heap in use, as mallinfo2() of glibc reports it.
struct mallinfo2
{
    size_t uordblks;
};
struct mallinfo2 mallinfo2(void);

#endif /* _MLERTTEST_WIN32_H_ */
