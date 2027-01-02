/** @defgroup MleFoundation Magic Lantern Runtime Engine Foundation Library API */

/**
 * @file MleTask.h
 * @ingroup MleFoundation
 *
 * This file defines the class that runs a function on a thread.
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
//  For information concerning this header file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

#ifndef __MLE_TASK_H_
#define __MLE_TASK_H_

// Include system header files.
#include <exception>

// Include Runtime Engine header files.
#include "mle/MleRuntime.h"

// The thread of a task and its lock. Its use is internal.
struct MleTaskThread;

/**
 * MleTask runs a function on a thread of its own.
 *
 * Any code can use a task. It does not need a scheduler, a phase or a title.
 *
 * The rest of the Runtime Engine is made for one thread. The function of a
 * task must therefore follow these rules:
 *   - Use only data that no other code changes before the task has ended,
 *     and change only data that no other code uses before then.
 *   - Do not use actors, roles, sets, the stage, widgets or Open Inventor
 *     nodes.
 *   - Do not use the scheduler, except MleScheduler::post(), or the event
 *     dispatcher.
 *   - Do not create, delete or load Magic Lantern objects.
 *   - Do not wait for this task, and do not delete it.
 *
 * The function may use other tasks, allocate memory and write log messages.
 *
 * The functions of this class may be called by any thread, but the task must
 * not be deleted while another thread uses it. Do not make a task a static
 * object: on Windows, waiting for a thread while a DLL is unloaded can hang.
 */
class MLE_RUNTIME_API MleTask
{
  public:

    /**
     * The constructor. It does not run the function.
     *
     * @param func The function to run.
     * @param data The argument of the function.
     * @param name The name of the task, for log messages. It is copied, and
     * may be NULL.
     */
    MleTask(void (*func)(void *),void *data,const char *name = NULL);

    /**
     * The destructor. It waits until the function has ended.
     */
    virtual ~MleTask();

    /**
     * Run the function on a new thread, without waiting for it. A task can
     * be invoked again when it has ended.
     *
     * @return <b>true</b> is returned if the function was started. If the
     * task is still running, or no thread can be started, then nothing is
     * done and <b>false</b> is returned.
     */
    bool invoke();

    /**
     * Determine whether the task is running.
     *
     * @return <b>true</b> is returned from a successful invoke() until the
     * function has ended.
     */
    bool isRunning() const;

    /**
     * Wait until the task is not running. This returns at once if it is not.
     */
    void waitUntilDone();

    /**
     * Get the exception that ended the function. It is also logged.
     *
     * @return The exception is returned, or a null pointer if the function
     * returned normally, is still running or was not invoked.
     */
    std::exception_ptr getException() const;

    /**
     * Get the name of the task.
     *
     * @return The name is returned. It is empty if the task has none.
     */
    const char *getName() const;

  private:

    // A task cannot be copied.
    MleTask(const MleTask &);
    MleTask &operator=(const MleTask &);

    MleTaskThread *m_thread;
};

#endif /* __MLE_TASK_H_ */
