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

// Tests of the threads of MleScheduler: useThread(), setWorkers() and post().

// Include system header files.
#include <signal.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleScheduler.h"
#include "mle/MleTask.h"

#include "fixtures.h"

namespace {

MleScheduler *g_sched;
MleSchedulerItem *g_item;

// Changed by functions on any thread.
std::atomic<int> g_count;
// Changed by functions on the title thread only.
int g_titleCount;
int g_seen;

std::mutex g_lock;
std::condition_variable g_changed;
int g_arrived;
bool g_open;
bool g_timedOut;
std::set<std::thread::id> g_ids;

void countFn(void *)
{
    g_count++;
}

void titleCountFn(void *)
{
    g_titleCount++;
}

void slowFn(void *)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    g_count++;
}

void throwFn(void *)
{
    throw std::runtime_error("expected by testMleSchedulerThreads");
}

void threadIdFn(void *)
{
    std::lock_guard<std::mutex> lock(g_lock);
    g_ids.insert(std::this_thread::get_id());
}

// Returns when two functions are here at the same time.
void meetFn(void *)
{
    std::unique_lock<std::mutex> lock(g_lock);
    g_arrived++;
    g_changed.notify_all();
    if (! g_changed.wait_for(lock, std::chrono::seconds(10), [] { return g_arrived >= 2; }))
        g_timedOut = true;
}

// Returns when the test opens the gate.
void gateFn(void *)
{
    std::unique_lock<std::mutex> lock(g_lock);
    g_changed.wait(lock, [] { return g_open; });
}

void openGate()
{
    std::lock_guard<std::mutex> lock(g_lock);
    g_open = true;
    g_changed.notify_all();
}

// Keeps what the threaded functions have counted.
void lookFn(void *)
{
    g_seen = g_count;
}

void removeItemFn(void *)
{
    g_sched->remove(g_item);
}

void postFn(void *)
{
    g_sched->post(titleCountFn, NULL);
}

void postThreadIdFn(void *)
{
    g_sched->post(threadIdFn, NULL);
}

void postRemovalFn(void *)
{
    g_count++;
    g_sched->post(removeItemFn, NULL);
}

void repostFn(void *)
{
    g_titleCount++;
    g_sched->post(titleCountFn, NULL);
}

class SchedulerThreadsTest : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
        g_count = 0;
        g_titleCount = 0;
        g_seen = -1;
        g_arrived = 0;
        g_open = false;
        g_timedOut = false;
        g_ids.clear();
        m_sched = new MleScheduler(2, 20);
        g_sched = m_sched;
        m_first = m_sched->insertPhase();
        m_second = m_sched->insertPhase();
    }

    virtual void TearDown()
    {
        delete m_sched;
        g_sched = NULL;
    }

    MleSchedulerItem *addThreaded(MleSchedulerPhase *phase, void (*fn)(void *),
                                  unsigned int interval = 1, unsigned int first = 1)
    {
        MleSchedulerItem *item = m_sched->insertFunc(phase, fn, NULL, NULL, interval, first);
        m_sched->useThread(item);
        return item;
    }

    MleSchedulerItem *add(MleSchedulerPhase *phase, void (*fn)(void *))
    {
        return m_sched->insertFunc(phase, fn, NULL, NULL);
    }

    MleScheduler *m_sched;
    MleSchedulerPhase *m_first;
    MleSchedulerPhase *m_second;
};

} // namespace

TEST_F(SchedulerThreadsTest, FunctionsRunAtTheSameTime)
{
    m_sched->setWorkers(1);
    addThreaded(m_first, meetFn);
    addThreaded(m_first, meetFn);
    m_sched->go(m_first);
    EXPECT_FALSE(g_timedOut);
}

TEST_F(SchedulerThreadsTest, ThePhaseEndsWhenAllFunctionsHaveEnded)
{
    m_sched->setWorkers(3);
    for (int i = 0; i < 8; i++)
        addThreaded(m_first, slowFn);
    add(m_second, lookFn);
    m_sched->goAll();
    EXPECT_EQ(8, g_seen);
}

TEST_F(SchedulerThreadsTest, ThreadedFunctionsRunAfterTheOthers)
{
    m_sched->setWorkers(2);
    addThreaded(m_first, countFn);
    addThreaded(m_first, countFn);
    add(m_first, lookFn);
    m_sched->go(m_first);
    EXPECT_EQ(0, g_seen);
    EXPECT_EQ(2, g_count);
}

TEST_F(SchedulerThreadsTest, WithoutWorkersAllRunsOnTheTitleThread)
{
    m_sched->setWorkers(0);
    for (int i = 0; i < 8; i++)
        addThreaded(m_first, threadIdFn);
    m_sched->go(m_first);
    EXPECT_EQ(std::set<std::thread::id>({ std::this_thread::get_id() }), g_ids);
}

TEST_F(SchedulerThreadsTest, OtherFunctionsStayOnTheTitleThread)
{
    m_sched->setWorkers(4);
    for (int i = 0; i < 4; i++)
    {
        addThreaded(m_first, countFn);
        add(m_first, threadIdFn);
    }
    m_sched->go(m_first);
    EXPECT_EQ(4, g_count);
    EXPECT_EQ(std::set<std::thread::id>({ std::this_thread::get_id() }), g_ids);
}

TEST_F(SchedulerThreadsTest, UseThreadCanBeTurnedOff)
{
    m_sched->setWorkers(4);
    for (int i = 0; i < 8; i++)
        m_sched->useThread(addThreaded(m_first, threadIdFn), false);
    m_sched->go(m_first);
    EXPECT_EQ(std::set<std::thread::id>({ std::this_thread::get_id() }), g_ids);
}

TEST_F(SchedulerThreadsTest, IntervalsAreKept)
{
    m_sched->setWorkers(2);
    addThreaded(m_first, countFn, 2, 3);
    addThreaded(m_first, countFn, 2, 3);
    const int expected[] = { 0, 0, 2, 2, 4, 4, 6 };
    for (int count : expected)
    {
        m_sched->go(m_first);
        EXPECT_EQ(count, g_count);
    }
}

TEST_F(SchedulerThreadsTest, ThePassGoesOnAfterAnException)
{
    m_sched->setWorkers(2);
    addThreaded(m_first, throwFn);
    addThreaded(m_first, countFn);
    add(m_second, titleCountFn);
    m_sched->goAll();
    m_sched->goAll();
    EXPECT_EQ(2, g_count);
    EXPECT_EQ(2, g_titleCount);
}

TEST_F(SchedulerThreadsTest, AFunctionRemovedByAnotherDoesNotRun)
{
    m_sched->setWorkers(2);
    // One is removed after the scheduler has come to it, and one before.
    g_item = addThreaded(m_first, countFn);
    add(m_first, removeItemFn);
    m_sched->go(m_first);
    EXPECT_EQ(0, g_count);

    add(m_second, removeItemFn);
    g_item = addThreaded(m_second, countFn);
    m_sched->go(m_second);
    EXPECT_EQ(0, g_count);
}

// An item is used again after it was removed. It must not keep its thread.
TEST_F(SchedulerThreadsTest, ANewFunctionIsNotThreaded)
{
    m_sched->setWorkers(4);
    for (int i = 0; i < 20; i++)
        m_sched->remove(addThreaded(m_first, countFn));
    for (int i = 0; i < 20; i++)
        add(m_first, threadIdFn);
    m_sched->go(m_first);
    EXPECT_EQ(std::set<std::thread::id>({ std::this_thread::get_id() }), g_ids);
}

TEST_F(SchedulerThreadsTest, WorkersCanBeChangedBetweenPasses)
{
    for (int i = 0; i < 10; i++)
        addThreaded(m_first, countFn);
    for (unsigned int i = 0; i < 50; i++)
    {
        m_sched->setWorkers(i % 5);
        m_sched->go(m_first);
        m_sched->go(m_first);
    }
    EXPECT_EQ(50 * 2 * 10, g_count);
}

TEST_F(SchedulerThreadsTest, ManySchedulers)
{
    for (int i = 0; i < 50; i++)
    {
        MleScheduler sched(1, 10);
        sched.setWorkers(3);
        MleSchedulerPhase *phase = sched.insertPhase();
        for (int j = 0; j < 10; j++)
            sched.useThread(sched.insertFunc(phase, countFn, NULL, NULL));
        sched.go(phase);
        sched.go(phase);
    }
    EXPECT_EQ(50 * 2 * 10, g_count);
}

TEST_F(SchedulerThreadsTest, PostedFunctionsRunOnTheTitleThread)
{
    m_sched->setWorkers(4);
    for (int i = 0; i < 8; i++)
        addThreaded(m_first, postThreadIdFn);
    m_sched->go(m_first);
    EXPECT_EQ(std::set<std::thread::id>({ std::this_thread::get_id() }), g_ids);
}

TEST_F(SchedulerThreadsTest, EveryPostedFunctionRunsOnce)
{
    m_sched->setWorkers(4);
    for (int i = 0; i < 20; i++)
        addThreaded(m_first, postFn);
    for (int i = 1; i <= 100; i++)
    {
        m_sched->go(m_first);
        ASSERT_EQ(20 * i, g_titleCount);
    }
}

TEST_F(SchedulerThreadsTest, AFunctionPostedByAPostedFunctionWaits)
{
    m_sched->post(repostFn, NULL);
    EXPECT_EQ(0, g_titleCount);
    m_sched->go(m_first);
    EXPECT_EQ(1, g_titleCount);
    m_sched->go(m_first);
    EXPECT_EQ(2, g_titleCount);
    m_sched->go(m_first);
    EXPECT_EQ(2, g_titleCount);
}

TEST_F(SchedulerThreadsTest, AThreadedFunctionCanPostItsRemoval)
{
    m_sched->setWorkers(2);
    g_item = addThreaded(m_first, postRemovalFn);
    addThreaded(m_first, slowFn);
    m_sched->go(m_first);
    EXPECT_EQ(2, g_count);
    m_sched->go(m_first);
    EXPECT_EQ(3, g_count);
}

TEST_F(SchedulerThreadsTest, AnotherThreadCanPostDuringAPass)
{
    m_sched->setWorkers(2);
    for (int i = 0; i < 4; i++)
        addThreaded(m_first, countFn);
    std::thread other([this] {
        for (int i = 0; i < 2000; i++)
            m_sched->post(titleCountFn, NULL);
    });
    for (int i = 0; i < 500; i++)
        m_sched->goAll();
    other.join();
    m_sched->goAll();
    EXPECT_EQ(2000, g_titleCount);
}

TEST_F(SchedulerThreadsTest, ATaskCanPostItsResult)
{
    MleTask task(postFn, NULL);
    ASSERT_TRUE(task.invoke());
    task.waitUntilDone();
    EXPECT_EQ(0, g_titleCount);
    m_sched->go(m_first);
    EXPECT_EQ(1, g_titleCount);
}

// A task does not use the workers.
TEST_F(SchedulerThreadsTest, ALongTaskDoesNotHoldUpAPhase)
{
    m_sched->setWorkers(1);
    addThreaded(m_first, countFn);
    addThreaded(m_first, countFn);

    MleTask first(gateFn, NULL);
    MleTask second(gateFn, NULL);
    ASSERT_TRUE(first.invoke());
    EXPECT_TRUE(second.invoke());
    m_sched->go(m_first);
    EXPECT_EQ(2, g_count);
    EXPECT_TRUE(first.isRunning());
    EXPECT_TRUE(second.isRunning());
    openGate();
}

#if defined(MLE_DEBUG)
void insertFn(void *data)
{
    g_sched->insertFunc((MleSchedulerPhase *)data, countFn, NULL, NULL);
}

void insertFromThreadedFunction()
{
    MleScheduler sched(1, 4);
    g_sched = &sched;
    sched.setWorkers(0);
    MleSchedulerPhase *phase = sched.insertPhase();
    sched.useThread(sched.insertFunc(phase, insertFn, phase, NULL));
    sched.go(phase);
}

// In a debug build an assertion fails.
TEST(SchedulerThreadsAssertTest, AThreadedFunctionMayNotChangeTheScheduler)
{
    ChildResult result = runInChild(insertFromThreadedFunction);
    EXPECT_FALSE(result.exited);
    EXPECT_EQ(SIGABRT, result.signal);
}
#endif
