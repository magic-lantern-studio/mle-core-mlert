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
#include <unistd.h>
#include <vector>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleNotifier.h"

#include "fixtures.h"

namespace {

struct Call
{
    const void *key;
    const void *client;
};

std::vector<Call> g_calls;

void record(const void *key, const void *client)
{
    Call c = { key, client };
    g_calls.push_back(c);
}

class NotifierTest : public ::testing::Test
{
  protected:
    virtual void SetUp() { g_calls.clear(); }
};

// Keys and clients are only compared, so any addresses will do.
char k[8];
char c[8];

}

TEST_F(NotifierTest, NotifyCallsTheWatcherWithTheKeyAndTheClient)
{
    MleNotifier notifier(8, 4);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.notify(&k[0]);
    ASSERT_EQ(1u, g_calls.size());
    EXPECT_EQ(&k[0], g_calls[0].key);
    EXPECT_EQ(&c[0], g_calls[0].client);
}

TEST_F(NotifierTest, AKeyWithNoWatcherCallsNothing)
{
    MleNotifier notifier(8, 4);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.notify(&k[1]);
    EXPECT_EQ(0u, g_calls.size());
}

TEST_F(NotifierTest, NotifyOnAnEmptyNotifierIsSafe)
{
    MleNotifier notifier(8, 4);
    notifier.notify(&k[0]);
    notifier.notify(NULL);
    EXPECT_EQ(0u, g_calls.size());
}

TEST_F(NotifierTest, WatchersAreCalledInTheOrderTheyWereAdded)
{
    MleNotifier notifier(8, 4);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.addCallback(&k[0], record, &c[1]);
    notifier.addCallback(&k[0], record, &c[2]);
    notifier.notify(&k[0]);
    ASSERT_EQ(3u, g_calls.size());
    EXPECT_EQ(&c[0], g_calls[0].client);
    EXPECT_EQ(&c[1], g_calls[1].client);
    EXPECT_EQ(&c[2], g_calls[2].client);
}

TEST_F(NotifierTest, TheSameRequestTwiceIsCalledTwice)
{
    MleNotifier notifier(8, 4);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.notify(&k[0]);
    EXPECT_EQ(2u, g_calls.size());
}

TEST_F(NotifierTest, ANullKeyIsAKey)
{
    MleNotifier notifier(8, 4);
    notifier.addCallback(NULL, record, &c[0]);
    notifier.notify(NULL);
    EXPECT_EQ(1u, g_calls.size());
}

TEST_F(NotifierTest, RemoveCallbackRemovesOnlyThatRequest)
{
    MleNotifier notifier(8, 4);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.addCallback(&k[0], record, &c[1]);
    notifier.addCallback(&k[0], record, &c[2]);
    notifier.removeCallback(&k[0], record, &c[1]);
    notifier.notify(&k[0]);
    ASSERT_EQ(2u, g_calls.size());
    EXPECT_EQ(&c[0], g_calls[0].client);
    EXPECT_EQ(&c[2], g_calls[1].client);
}

TEST_F(NotifierTest, RemoveCallbackOfTwoIdenticalRequestsRemovesOne)
{
    MleNotifier notifier(8, 4);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.removeCallback(&k[0], record, &c[0]);
    notifier.notify(&k[0]);
    EXPECT_EQ(1u, g_calls.size());
}

TEST_F(NotifierTest, RemoveCallbacksRemovesTheKeyAndNoOther)
{
    MleNotifier notifier(8, 4);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.addCallback(&k[1], record, &c[1]);
    notifier.addCallback(&k[0], record, &c[2]);
    notifier.removeCallbacks(&k[0]);
    notifier.notify(&k[0]);
    EXPECT_EQ(0u, g_calls.size());
    notifier.notify(&k[1]);
    ASSERT_EQ(1u, g_calls.size());
    EXPECT_EQ(&c[1], g_calls[0].client);
}

TEST_F(NotifierTest, RemoveCallbacksOfAKeyWithNoWatcherIsSafe)
{
    MleNotifier notifier(8, 4);
    notifier.removeCallbacks(&k[0]);
    SUCCEED();
}

// One bucket: every key is in the same list.
TEST_F(NotifierTest, KeysThatShareABucketAreKeptApart)
{
    MleNotifier notifier(1, 4);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.addCallback(&k[1], record, &c[1]);
    notifier.addCallback(&k[0], record, &c[2]);
    notifier.notify(&k[0]);
    ASSERT_EQ(2u, g_calls.size());
    EXPECT_EQ(&c[0], g_calls[0].client);
    EXPECT_EQ(&c[2], g_calls[1].client);
    notifier.removeCallbacks(&k[0]);
    g_calls.clear();
    notifier.notify(&k[1]);
    EXPECT_EQ(1u, g_calls.size());
}

// A pool of two entries has to grow.
TEST_F(NotifierTest, ThePoolGrowsWhenItIsFull)
{
    MleNotifier notifier(4, 2);
    std::vector<char> keys(100);
    for (size_t i = 0; i < keys.size(); i++)
        notifier.addCallback(&keys[i], record, &c[0]);
    for (size_t i = 0; i < keys.size(); i++)
        notifier.notify(&keys[i]);
    EXPECT_EQ(keys.size(), g_calls.size());
    for (size_t i = 0; i < keys.size(); i++)
        notifier.removeCallbacks(&keys[i]);
    g_calls.clear();
    for (size_t i = 0; i < keys.size(); i++)
        notifier.notify(&keys[i]);
    EXPECT_EQ(0u, g_calls.size());
    // The entries that were given back are used again.
    notifier.addCallback(&keys[5], record, &c[0]);
    notifier.notify(&keys[5]);
    EXPECT_EQ(1u, g_calls.size());
}

// The list of a key is walked by recursion, one call for each watcher.
TEST_F(NotifierTest, ManyWatchersOfOneKeyAreAllCalled)
{
    MleNotifier notifier(4, 64);
    for (int i = 0; i < 20000; i++)
        notifier.addCallback(&k[0], record, &c[0]);
    notifier.notify(&k[0]);
    EXPECT_EQ(20000u, g_calls.size());
}

namespace {
MleNotifier *g_self;
void removeSelf(const void *key, const void *client)
{
    record(key, client);
    g_self->removeCallback(key, removeSelf, client);
}
void addAnother(const void *key, const void *client)
{
    record(key, client);
    g_self->addCallback(key, record, client);
}
}

TEST_F(NotifierTest, AWatcherThatRemovesItselfIsCalledOnce)
{
    MleNotifier notifier(8, 4);
    g_self = &notifier;
    notifier.addCallback(&k[0], removeSelf, &c[0]);
    notifier.notify(&k[0]);
    notifier.notify(&k[0]);
    EXPECT_EQ(1u, g_calls.size());
}

// A watcher that is added by a watcher is not called by the same notify.
TEST_F(NotifierTest, AWatcherAddedByAWatcherWaitsForTheNextNotify)
{
    MleNotifier notifier(8, 4);
    g_self = &notifier;
    notifier.addCallback(&k[0], addAnother, &c[0]);
    notifier.notify(&k[0]);
    EXPECT_EQ(1u, g_calls.size());
    notifier.notify(&k[0]);
    EXPECT_EQ(3u, g_calls.size());
}

// Two notifiers can share a pool.
TEST_F(NotifierTest, TwoNotifiersCanShareAPool)
{
    MleNotifier *owner = new MleNotifier(8, 4);
    MleNotifier *second = new MleNotifier(8, owner->getPool());
    owner->addCallback(&k[0], record, &c[0]);
    second->addCallback(&k[0], record, &c[1]);
    owner->notify(&k[0]);
    ASSERT_EQ(1u, g_calls.size());
    EXPECT_EQ(&c[0], g_calls[0].client);
    second->notify(&k[0]);
    ASSERT_EQ(2u, g_calls.size());
    EXPECT_EQ(&c[1], g_calls[1].client);
    delete second;
    delete owner;
}

// What the notifier made (the buckets and the pool) is given back.
TEST_F(NotifierTest, ANotifierGivesBackWhatItMade)
{
    for (int i = 0; i < 2; i++)
    {
        MleNotifier warm(8, 4);
        warm.addCallback(&k[0], record, &c[0]);
    }
    size_t before = heapBytesInUse();
    for (int i = 0; i < 2000; i++)
    {
        MleNotifier *notifier = new MleNotifier(8, 4);
        for (int n = 0; n < 6; n++)    // more than the pool has
            notifier->addCallback(&k[n], record, &c[n]);
        delete notifier;
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

namespace {
void zeroSizes()
{
    g_calls.clear();
    MleNotifier notifier(0, 0);
    notifier.addCallback(&k[0], record, &c[0]);
    notifier.addCallback(&k[1], record, &c[1]);
    notifier.notify(&k[0]);
    notifier.notify(&k[1]);
    if (g_calls.size() != 2)
        _exit(1);
    MleNotifierPool pool(0);
    MleNotifier second(0, &pool);
    second.addCallback(&k[0], record, &c[0]);
    second.notify(&k[0]);
    if (g_calls.size() != 3)
        _exit(2);
}
}

// A hash size of 0 divides by zero; a pool size of 0 writes before the pool.
TEST_F(NotifierTest, SizesOfZeroDoNotCrash)
{
    ChildResult r = runInChild(zeroSizes);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}
