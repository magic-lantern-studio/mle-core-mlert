// The limit of memory that the tests of damaged files set, for Windows.

#ifndef _MLERTTEST_WIN32_SYS_RESOURCE_H_
#define _MLERTTEST_WIN32_SYS_RESOURCE_H_

#include <stddef.h>

#define RLIMIT_AS 9

struct rlimit
{
    size_t rlim_cur;
    size_t rlim_max;
};

// Only RLIMIT_AS: it limits the memory that the process can commit.
int setrlimit(int resource, const struct rlimit *limit);

#endif /* _MLERTTEST_WIN32_SYS_RESOURCE_H_ */
