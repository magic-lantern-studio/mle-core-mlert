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

// Tests of MlePtrDict, the hash table that maps a pointer to a pointer, and
// of MlePtrDictPool, the pool that it takes its entries from.

// The header comes first: it has to compile without another header before it
// (it used size_t without declaring it).
// Include system header files.
#include <string>
#include <vector>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/mlErrno.h"
#include "mle/MleEventDispatcher.h"

#include "fixtures.h"

namespace {

std::vector<std::string> g_log;

struct Seen
{
    MleEvent event;
    void *callData;
    void *clientData;
};
Seen g_seen;

int logCb(MleEvent, void *, void *client)
{
    g_log.push_back((const char *)client);
    return 0;
}

int failCb(MleEvent, void *, void *client)
{
    g_log.push_back((const char *)client);
    return 5;
}

int seeCb(MleEvent event, void *callData, void *client)
{
    g_seen.event = event;
    g_seen.callData = callData;
    g_seen.clientData = client;
    return 0;
}

// What the callbacks that change the dispatcher work on.
MleEventDispatcher *g_dispatcher;
MleEvent g_event;
MleCallbackId g_target;

int uninstallTargetCb(MleEvent, void *, void *client)
{
    g_log.push_back((const char *)client);
    g_dispatcher->uninstallEventCB(g_event, g_target);
    return 0;
}

int uninstallEventCb(MleEvent, void *, void *client)
{
    g_log.push_back((const char *)client);
    g_dispatcher->uninstallEvent(g_event);
    return 0;
}

int dispatchOtherCb(MleEvent, void *, void *client)
{
    g_log.push_back((const char *)client);
    g_dispatcher->dispatchEvent(g_event + 1, NULL);
    return 0;
}

class DispatcherTest : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
        g_log.clear();
        m_dispatcher = new MleEventDispatcher();
        g_dispatcher = m_dispatcher;
    }
    virtual void TearDown() { delete m_dispatcher; }
    MleEventDispatcher *m_dispatcher;
};

char a[] = "a";
char b[] = "b";
char c[] = "c";

}

TEST_F(DispatcherTest, DispatchOfACallbackThatSucceedsReturnsZero)
{
    m_dispatcher->installEventCB(1, logCb, a);
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(1, NULL));
    ASSERT_EQ(1u, g_log.size());
    EXPECT_EQ("a", g_log[0]);
}

TEST_F(DispatcherTest, AnEventThatWasNotInstalledFails)
{
    m_dispatcher->installEventCB(1, logCb, a);
    EXPECT_EQ(MLE_E_EVMGR_FAILEDDISPATCH, m_dispatcher->dispatchEvent(2, NULL));
    EXPECT_EQ(0u, g_log.size());
}

TEST_F(DispatcherTest, ACallbackThatFailsReturnsFailedCallback)
{
    m_dispatcher->installEventCB(1, failCb, a);
    EXPECT_EQ(MLE_E_EVMGR_FAILEDCALLBACK, m_dispatcher->dispatchEvent(1, NULL));
    EXPECT_EQ(1u, g_log.size());
}

TEST_F(DispatcherTest, ADisabledEventCallsNothingUntilItIsEnabled)
{
    m_dispatcher->installEventCB(1, logCb, a);
    EXPECT_TRUE(m_dispatcher->disableEvent(1));
    EXPECT_EQ(MLE_E_EVMGR_DISABLEDDISPATCH, m_dispatcher->dispatchEvent(1, NULL));
    EXPECT_EQ(0u, g_log.size());
    EXPECT_TRUE(m_dispatcher->enableEvent(1));
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(1, NULL));
    EXPECT_EQ(1u, g_log.size());
}

TEST_F(DispatcherTest, ADisabledCallbackIsNotCalledButTheOthersAre)
{
    MleCallbackId first = m_dispatcher->installEventCB(1, logCb, a);
    m_dispatcher->installEventCB(1, logCb, b);
    EXPECT_TRUE(m_dispatcher->disableEventCB(1, first));
    m_dispatcher->dispatchEvent(1, NULL);
    ASSERT_EQ(1u, g_log.size());
    EXPECT_EQ("b", g_log[0]);
    EXPECT_TRUE(m_dispatcher->enableEventCB(1, first));
    g_log.clear();
    m_dispatcher->dispatchEvent(1, NULL);
    EXPECT_EQ(2u, g_log.size());
}

TEST_F(DispatcherTest, TheCallbackGetsTheEventTheCallDataAndTheClientData)
{
    char data[] = "data";
    m_dispatcher->installEventCB(-7, seeCb, b);
    m_dispatcher->dispatchEvent(-7, data);
    EXPECT_EQ(-7, g_seen.event);
    EXPECT_EQ((void *)data, g_seen.callData);
    EXPECT_EQ((void *)b, g_seen.clientData);
}

TEST_F(DispatcherTest, EventZeroAndNegativeEventsAreEvents)
{
    m_dispatcher->installEventCB(0, logCb, a);
    m_dispatcher->installEventCB(-5, logCb, b);
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(0, NULL));
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(-5, NULL));
    ASSERT_EQ(2u, g_log.size());
    EXPECT_EQ("a", g_log[0]);
    EXPECT_EQ("b", g_log[1]);
}

TEST_F(DispatcherTest, TheCallbacksRunInTheOrderOfTheirPriority)
{
    MleCallbackId ia = m_dispatcher->installEventCB(1, logCb, a);
    MleCallbackId ib = m_dispatcher->installEventCB(1, logCb, b);
    MleCallbackId ic = m_dispatcher->installEventCB(1, logCb, c);
    EXPECT_TRUE(m_dispatcher->changeEventCBPriority(1, ia, 1));
    EXPECT_TRUE(m_dispatcher->changeEventCBPriority(1, ib, 3));
    EXPECT_TRUE(m_dispatcher->changeEventCBPriority(1, ic, 2));
    m_dispatcher->dispatchEvent(1, NULL);
    ASSERT_EQ(3u, g_log.size());
    EXPECT_EQ("b", g_log[0]);
    EXPECT_EQ("c", g_log[1]);
    EXPECT_EQ("a", g_log[2]);
}

// More callbacks than the queue of an event starts with.
TEST_F(DispatcherTest, ManyCallbacksOfOneEventAreAllCalled)
{
    for (int i = 0; i < 25; i++)
        EXPECT_TRUE(m_dispatcher->installEventCB(1, logCb, a) != NULL);
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(1, NULL));
    EXPECT_EQ(25u, g_log.size());
}

TEST_F(DispatcherTest, TheEventsOfATableAreInstalledWithTheirFlags)
{
    MleEventEntry table[2] = {
        { 1, logCb, a, MLE_EVMGR_SYSALLOC | MLE_EVMGR_IMMEDIATE | MLE_EVMGR_ENABLED },
        { 2, logCb, b, MLE_EVMGR_SYSALLOC | MLE_EVMGR_IMMEDIATE | MLE_EVMGR_DISABLED }
    };
    EXPECT_TRUE(m_dispatcher->installEventCB(table, 2));
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(1, NULL));
    EXPECT_EQ(MLE_E_EVMGR_DISABLEDDISPATCH, m_dispatcher->dispatchEvent(2, NULL));
    EXPECT_EQ(1u, g_log.size());
}

TEST_F(DispatcherTest, ACallbackThatUninstallsItselfIsCalledOnce)
{
    g_event = 1;
    g_target = m_dispatcher->installEventCB(1, uninstallTargetCb, a);
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(1, NULL));
    m_dispatcher->dispatchEvent(1, NULL);
    EXPECT_EQ(1u, g_log.size());
}

// The callbacks are copied before they are called; one that was uninstalled
// by a callback must not be called from the copy.
TEST_F(DispatcherTest, ACallbackThatWasUninstalledByACallbackIsNotCalled)
{
    g_event = 1;
    MleCallbackId first = m_dispatcher->installEventCB(1, uninstallTargetCb, a);
    g_target = m_dispatcher->installEventCB(1, logCb, b);
    m_dispatcher->changeEventCBPriority(1, first, 2);
    m_dispatcher->changeEventCBPriority(1, g_target, 1);
    m_dispatcher->dispatchEvent(1, NULL);
    ASSERT_EQ(1u, g_log.size());
    EXPECT_EQ("a", g_log[0]);
}

TEST_F(DispatcherTest, ACallbackThatUninstallsItsEventEndsTheDispatch)
{
    g_event = 1;
    MleCallbackId first = m_dispatcher->installEventCB(1, uninstallEventCb, a);
    MleCallbackId second = m_dispatcher->installEventCB(1, logCb, b);
    m_dispatcher->changeEventCBPriority(1, first, 2);
    m_dispatcher->changeEventCBPriority(1, second, 1);
    m_dispatcher->dispatchEvent(1, NULL);
    ASSERT_EQ(1u, g_log.size());
    EXPECT_EQ("a", g_log[0]);
    EXPECT_EQ(MLE_E_EVMGR_FAILEDDISPATCH, m_dispatcher->dispatchEvent(1, NULL));
}

TEST_F(DispatcherTest, ACallbackCanDispatchAnotherEvent)
{
    g_event = 1;
    m_dispatcher->installEventCB(1, dispatchOtherCb, a);
    m_dispatcher->installEventCB(2, logCb, b);
    m_dispatcher->dispatchEvent(1, NULL);
    ASSERT_EQ(2u, g_log.size());
    EXPECT_EQ("a", g_log[0]);
    EXPECT_EQ("b", g_log[1]);
}

// An id belongs to an event: with the id of another event, or one that was
// uninstalled, there is nothing to enable or disable.
TEST_F(DispatcherTest, AnIdOfAnotherEventIsNotEnabledOrDisabled)
{
    MleCallbackId one = m_dispatcher->installEventCB(1, logCb, a);
    MleCallbackId two = m_dispatcher->installEventCB(2, logCb, b);
    EXPECT_FALSE(m_dispatcher->disableEventCB(1, two));
    EXPECT_FALSE(m_dispatcher->enableEventCB(1, two));
    EXPECT_FALSE(m_dispatcher->uninstallEventCB(1, two));
    EXPECT_FALSE(m_dispatcher->changeEventCBPriority(1, two, 4));
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(2, NULL));
    ASSERT_EQ(1u, g_log.size());
    EXPECT_EQ("b", g_log[0]);
    EXPECT_TRUE(m_dispatcher->disableEventCB(1, one));
}

TEST_F(DispatcherTest, AnIdThatWasUninstalledIsNotFound)
{
    m_dispatcher->installEventCB(1, logCb, b);
    MleCallbackId id = m_dispatcher->installEventCB(1, logCb, a);
    EXPECT_TRUE(m_dispatcher->uninstallEventCB(1, id));
    EXPECT_FALSE(m_dispatcher->uninstallEventCB(1, id));
    EXPECT_FALSE(m_dispatcher->disableEventCB(1, id));
    EXPECT_FALSE(m_dispatcher->enableEventCB(1, id));
    EXPECT_FALSE(m_dispatcher->changeEventCBPriority(1, id, 1));
    m_dispatcher->dispatchEvent(1, NULL);
    ASSERT_EQ(1u, g_log.size());
    EXPECT_EQ("b", g_log[0]);
}

TEST_F(DispatcherTest, ANullIdIsNotFound)
{
    m_dispatcher->installEventCB(1, logCb, a);
    EXPECT_FALSE(m_dispatcher->disableEventCB(1, NULL));
    EXPECT_FALSE(m_dispatcher->enableEventCB(1, NULL));
    EXPECT_FALSE(m_dispatcher->uninstallEventCB(1, NULL));
}

TEST_F(DispatcherTest, AnEventThatWasNotInstalledCannotBeChanged)
{
    MleCallbackId id = m_dispatcher->installEventCB(1, logCb, a);
    EXPECT_FALSE(m_dispatcher->uninstallEvent(2));
    EXPECT_FALSE(m_dispatcher->enableEvent(2));
    EXPECT_FALSE(m_dispatcher->disableEvent(2));
    EXPECT_FALSE(m_dispatcher->uninstallEventCB(2, id));
    EXPECT_FALSE(m_dispatcher->enableEventCB(2, id));
    EXPECT_FALSE(m_dispatcher->disableEventCB(2, id));
    EXPECT_FALSE(m_dispatcher->changeEventCBPriority(2, id, 1));
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(1, NULL));
}

// The first, the middle and the last of the events are uninstalled, and
// events installed after that are found.
TEST_F(DispatcherTest, EventsAreUninstalledFromEveryPlaceInTheList)
{
    for (int e = 1; e <= 5; e++)
        m_dispatcher->installEventCB(e, logCb, a);
    EXPECT_TRUE(m_dispatcher->uninstallEvent(3));    // middle
    EXPECT_TRUE(m_dispatcher->uninstallEvent(5));    // last
    EXPECT_TRUE(m_dispatcher->uninstallEvent(1));    // first
    m_dispatcher->installEventCB(6, logCb, b);
    for (int e = 1; e <= 6; e++)
    {
        bool installed = (e == 2 || e == 4 || e == 6);
        EXPECT_EQ(installed ? 0 : MLE_E_EVMGR_FAILEDDISPATCH,
                  m_dispatcher->dispatchEvent(e, NULL)) << "event " << e;
    }
    EXPECT_TRUE(m_dispatcher->uninstallEvent(2));
    EXPECT_TRUE(m_dispatcher->uninstallEvent(4));
    EXPECT_TRUE(m_dispatcher->uninstallEvent(6));    // the only one
    m_dispatcher->installEventCB(7, logCb, c);
    EXPECT_EQ(0, m_dispatcher->dispatchEvent(7, NULL));
}

TEST_F(DispatcherTest, AnEventWithNoCallbackLeftFails)
{
    MleCallbackId id = m_dispatcher->installEventCB(1, logCb, a);
    EXPECT_TRUE(m_dispatcher->uninstallEventCB(1, id));
    EXPECT_EQ(MLE_E_EVMGR_FAILEDDISPATCH, m_dispatcher->dispatchEvent(1, NULL));
}

// The events, the queues and the callbacks are given back.
TEST(DispatcherMemoryTest, ADispatcherGivesBackWhatItMade)
{
    for (int i = 0; i < 2; i++)
    {
        MleEventDispatcher warm;
        warm.installEventCB(1, logCb, a);
    }
    size_t before = heapBytesInUse();
    for (int i = 0; i < 1000; i++)
    {
        MleEventDispatcher *d = new MleEventDispatcher();
        for (int e = 0; e < 10; e++)
            for (int n = 0; n < 12; n++)
                d->installEventCB(e, logCb, a);
        d->uninstallEvent(3);
        delete d;
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}
