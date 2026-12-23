// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2016 - 2018 Wizzer Works
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//  For information concerning this header file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

#include <string.h>
#include <signal.h>
#include <unistd.h>
#ifndef _WIN32
#include <sys/resource.h>
#include <sys/wait.h>
#endif

#include <malloc.h>

#include "fixtures.h"
#include "titleLoader.h"
#include "mle/MleLoader.h"

void DirectorTest::SetUp()
{
    m_director = new MleDirector();
    memset(m_director, 0, sizeof(MleDirector));
    m_director->m_quit = FALSE;
    // As a title does: init makes the six phases and sets the global
    // phase handles.
    m_director->m_theScheduler = new MleScheduler();
    m_director->m_theScheduler->init();
    m_director->m_theEventMgr = new MleEventDispatcher();
    g_theTitle = m_director;
    installTitleLoader();
}

void DirectorTest::TearDown()
{
    mlSetLoader(NULL);
    delete m_director->m_theEventMgr;
    delete m_director->m_theScheduler;
    delete m_director;
    g_theTitle = NULL;
    g_theActorPhase = g_thePostActorPhase = g_thePreRolePhase = NULL;
    g_theRolePhase = g_theSetPhase = g_theStagePhase = NULL;
}


// Windows has no fork(): its runInChild() is in
// ../../win32/libMLERT-test/compat/testSupportWin32.cxx.
#ifndef _WIN32
ChildResult runInChild(void (*fn)(void), unsigned int seconds)
{
    ChildResult result = { false, -1, 0 };
    fflush(stdout);
    fflush(stderr);
    pid_t pid = fork();
    if (pid < 0)
        return result;
    if (pid == 0)
    {
        // A crash must end at once and not leave a core file.
        struct rlimit noCore = { 0, 0 };
        setrlimit(RLIMIT_CORE, &noCore);
        alarm(seconds);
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
    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status))
    {
        result.exited = true;
        result.code = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status))
        result.signal = WTERMSIG(status);
    return result;
}
#endif


size_t heapBytesInUse()
{
    return mallinfo2().uordblks;
}


long heapGrowthSince(size_t before)
{
    return (long)heapBytesInUse() - (long)before;
}
