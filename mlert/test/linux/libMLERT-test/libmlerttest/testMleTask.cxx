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

// Tests of MleTask, which runs a function on a thread.

// Include system header files.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <stdexcept>
#include <thread>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleTask.h"

namespace {

// Functions that wait for a gate hold their thread until the test opens it.
class Gate
{
  public:
    Gate() : m_open(false), m_waiting(0) {}

    void open()
    {
        std::lock_guard<std::mutex> lock(m_lock);
        m_open = true;
        m_changed.notify_all();
    }

    void wait()
    {
        std::unique_lock<std::mutex> lock(m_lock);
        m_waiting++;
        m_changed.notify_all();
        m_changed.wait(lock, [this] { return m_open; });
    }

    // False if there are not so many functions at the gate after 10 seconds.
    bool waitForWaiting(int count)
    {
        std::unique_lock<std::mutex> lock(m_lock);
        return m_changed.wait_for(lock, std::chrono::seconds(10),
            [this, count] { return m_waiting >= count; });
    }

  private:
    std::mutex m_lock;
    std::condition_variable m_changed;
    bool m_open;
    int m_waiting;
};

struct Work
{
    Work() : m_count(0) {}
    Gate m_gate;
    std::atomic<int> m_count;
    std::thread::id m_id;
};

void countFn(void *data)
{
    ((Work *)data)->m_count++;
}

void threadIdFn(void *data)
{
    ((Work *)data)->m_id = std::this_thread::get_id();
}

void gateFn(void *data)
{
    Work *work = (Work *)data;
    work->m_gate.wait();
    work->m_count++;
}

void slowFn(void *data)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ((Work *)data)->m_count++;
}

void throwFn(void *)
{
    throw std::runtime_error("expected by testMleTask");
}

void throwIntFn(void *)
{
    throw 7;
}

void throwOnceFn(void *data)
{
    if (((Work *)data)->m_count++ == 0)
        throw std::runtime_error("expected by testMleTask");
}

void nestedFn(void *data)
{
    MleTask inner(countFn, data, "inner");
    inner.invoke();
    inner.waitUntilDone();
    ((Work *)data)->m_count++;
}

} // namespace

TEST(MleTaskTest, NotInvoked) {
    Work work;
    {
        MleTask task(countFn, &work, "idle");
        EXPECT_FALSE(task.isRunning());
        EXPECT_TRUE(task.getException() == nullptr);
        // There is nothing to wait for.
        task.waitUntilDone();
    }
    EXPECT_EQ(0, work.m_count);
}

TEST(MleTaskTest, Name) {
    char name[] = "load";
    MleTask named(countFn, NULL, name);
    name[0] = 'r';
    EXPECT_STREQ("load", named.getName());

    MleTask unnamed(countFn, NULL);
    EXPECT_STREQ("", unnamed.getName());
}

TEST(MleTaskTest, RunsOnAnotherThread) {
    Work work;
    MleTask task(threadIdFn, &work);
    ASSERT_TRUE(task.invoke());
    task.waitUntilDone();
    EXPECT_NE(std::thread::id(), work.m_id);
    EXPECT_NE(std::this_thread::get_id(), work.m_id);
}

TEST(MleTaskTest, InvokeDoesNotWait) {
    Work work;
    MleTask task(gateFn, &work);
    ASSERT_TRUE(task.invoke());
    EXPECT_TRUE(task.isRunning());
    EXPECT_EQ(0, work.m_count);

    work.m_gate.open();
    task.waitUntilDone();
    EXPECT_FALSE(task.isRunning());
    EXPECT_EQ(1, work.m_count);
}

TEST(MleTaskTest, InvokeWhileRunningDoesNothing) {
    Work work;
    MleTask task(gateFn, &work);
    ASSERT_TRUE(task.invoke());
    EXPECT_FALSE(task.invoke());

    work.m_gate.open();
    task.waitUntilDone();
    EXPECT_EQ(1, work.m_count);
}

TEST(MleTaskTest, CanBeInvokedAgain) {
    Work work;
    MleTask task(countFn, &work);
    for (int i = 1; i <= 200; i++) {
        ASSERT_TRUE(task.invoke());
        task.waitUntilDone();
        ASSERT_EQ(i, work.m_count);
    }
}

// Each task has a thread of its own, however many there are.
TEST(MleTaskTest, TasksRunAtTheSameTime) {
    const int numTasks = 20;
    Work work;
    MleTask *tasks[numTasks];
    for (int i = 0; i < numTasks; i++) {
        tasks[i] = new MleTask(gateFn, &work);
        EXPECT_TRUE(tasks[i]->invoke());
    }
    EXPECT_TRUE(work.m_gate.waitForWaiting(numTasks));

    work.m_gate.open();
    for (int i = 0; i < numTasks; i++)
        delete tasks[i];
    EXPECT_EQ(numTasks, work.m_count);
}

TEST(MleTaskTest, DestructorWaits) {
    Work work;
    {
        MleTask task(slowFn, &work);
        ASSERT_TRUE(task.invoke());
    }
    EXPECT_EQ(1, work.m_count);
}

TEST(MleTaskTest, SeveralThreadsCanWait) {
    Work work;
    MleTask task(gateFn, &work);
    ASSERT_TRUE(task.invoke());

    std::atomic<int> seen(0);
    std::thread waiters[3];
    for (std::thread &waiter : waiters) {
        waiter = std::thread([&] {
            task.waitUntilDone();
            seen += work.m_count;
        });
    }
    work.m_gate.open();
    for (std::thread &waiter : waiters)
        waiter.join();
    EXPECT_EQ(3, seen);
}

TEST(MleTaskTest, KeepsTheException) {
    MleTask task(throwFn, NULL, "bad");
    ASSERT_TRUE(task.invoke());
    task.waitUntilDone();
    EXPECT_FALSE(task.isRunning());
    ASSERT_TRUE(task.getException() != nullptr);
    EXPECT_THROW(std::rethrow_exception(task.getException()), std::runtime_error);

    MleTask other(throwIntFn, NULL);
    ASSERT_TRUE(other.invoke());
    other.waitUntilDone();
    ASSERT_TRUE(other.getException() != nullptr);
    EXPECT_THROW(std::rethrow_exception(other.getException()), int);
}

TEST(MleTaskTest, InvokeClearsTheException) {
    Work work;
    MleTask task(throwOnceFn, &work);
    ASSERT_TRUE(task.invoke());
    task.waitUntilDone();
    EXPECT_TRUE(task.getException() != nullptr);

    ASSERT_TRUE(task.invoke());
    task.waitUntilDone();
    EXPECT_TRUE(task.getException() == nullptr);
    EXPECT_EQ(2, work.m_count);
}

TEST(MleTaskTest, ATaskCanUseATask) {
    Work work;
    MleTask task(nestedFn, &work);
    ASSERT_TRUE(task.invoke());
    task.waitUntilDone();
    EXPECT_EQ(2, work.m_count);
}
