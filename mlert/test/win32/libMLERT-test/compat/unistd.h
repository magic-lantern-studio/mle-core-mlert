// The parts of <unistd.h> that the Runtime Engine tests use, for Windows. CMake
// adds this directory to the include path of the Windows build only.

#ifndef _MLERTTEST_WIN32_UNISTD_H_
#define _MLERTTEST_WIN32_UNISTD_H_

#include <io.h>
#include <process.h>
#include <signal.h>
#include <stdlib.h>

#ifndef SIGKILL
#define SIGKILL 9
#define SIGALRM 14
#endif

#define getpid _getpid

#endif /* _MLERTTEST_WIN32_UNISTD_H_ */
