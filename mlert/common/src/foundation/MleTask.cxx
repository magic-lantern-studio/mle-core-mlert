/** @defgroup MleFoundation Magic Lantern Runtime Engine Foundation Library API */

/**
 * @file MleTask.cxx
 * @ingroup MleFoundation
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2027 Wizzer Works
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
//  For information concerning this source file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

// Include system header files.
#include <condition_variable>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>

// Include Magic Lantern header files.
#include "mle/mlAssert.h"
#include "mle/mlLog.h"

// Include Runtime Engine header files.
#include "mle/MleTask.h"

struct MleTaskThread
{
    // These do not change after construction.
    void (*m_func)(void *);
    void *m_data;
    std::string m_name;

    // Guards the members below.
    std::mutex m_lock;
    // Notified when m_running becomes false.
    std::condition_variable m_done;
    bool m_running;
    std::exception_ptr m_exception;
    std::thread m_thread;

    // The function of the thread.
    void run();
};

void MleTaskThread::run()
{
    // An exception that leaves a thread would end the program.
    std::exception_ptr exception;
    try
    {
        m_func(m_data);
    } catch (const std::exception &ex)
    {
        exception = std::current_exception();
        MLE_LOG_ERROR("mlert","MleTask: exception in task '%s': %s",m_name.c_str(),ex.what());
    } catch (...)
    {
        exception = std::current_exception();
        MLE_LOG_ERROR("mlert","MleTask: exception in task '%s'",m_name.c_str());
    }

    std::lock_guard<std::mutex> lock(m_lock);
    m_exception = exception;
    m_running = false;
    m_done.notify_all();
}

MleTask::MleTask(void (*func)(void *),void *data,const char *name)
  : m_thread(new MleTaskThread)
{
    MLE_ASSERT(func);

    m_thread->m_func = func;
    m_thread->m_data = data;
    m_thread->m_name = (name != NULL) ? name : "";
    m_thread->m_running = false;
}

MleTask::~MleTask()
{
    // This waits for the function as well.
    if (m_thread->m_thread.joinable())
        m_thread->m_thread.join();
    delete m_thread;
}

bool MleTask::invoke()
{
    std::lock_guard<std::mutex> lock(m_thread->m_lock);

    if (m_thread->m_running)
        return false;

    // The previous thread no longer needs the lock, and is about to end.
    if (m_thread->m_thread.joinable())
        m_thread->m_thread.join();

    m_thread->m_exception = nullptr;
    try
    {
        m_thread->m_thread = std::thread(&MleTaskThread::run,m_thread);
    } catch (const std::system_error &ex)
    {
        MLE_LOG_ERROR("mlert","MleTask: cannot start a thread for task '%s': %s",
            m_thread->m_name.c_str(),ex.what());
        return false;
    }

    // The new thread cannot clear this first: it needs the lock to do so.
    m_thread->m_running = true;
    return true;
}

bool MleTask::isRunning() const
{
    std::lock_guard<std::mutex> lock(m_thread->m_lock);
    return m_thread->m_running;
}

void MleTask::waitUntilDone()
{
    std::unique_lock<std::mutex> lock(m_thread->m_lock);
    while (m_thread->m_running)
        m_thread->m_done.wait(lock);
}

std::exception_ptr MleTask::getException() const
{
    std::lock_guard<std::mutex> lock(m_thread->m_lock);
    return m_thread->m_exception;
}

const char *MleTask::getName() const
{
    return m_thread->m_name.c_str();
}
