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
#include <new>
#include <vector>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleMonitor.h"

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

class Watched : public MleMonitor
{
  public:
    virtual ~Watched() {}
};

class MonitorTest : public ::testing::Test
{
  protected:
    virtual void SetUp() { g_calls.clear(); }
};

char c[4];

}

TEST_F(MonitorTest, DeletingTheObjectTellsTheWatcher)
{
    Watched *object = new Watched;
    const void *key = object;
    MleMonitor::g_deleteNotifier.addCallback(key, record, &c[0]);
    delete object;
    ASSERT_EQ(1u, g_calls.size());
    EXPECT_EQ(key, g_calls[0].key);
    EXPECT_EQ(&c[0], g_calls[0].client);
}

TEST_F(MonitorTest, TheWatchersAreCalledInTheOrderTheyWereAdded)
{
    Watched *object = new Watched;
    MleMonitor::g_deleteNotifier.addCallback(object, record, &c[0]);
    MleMonitor::g_deleteNotifier.addCallback(object, record, &c[1]);
    delete object;
    ASSERT_EQ(2u, g_calls.size());
    EXPECT_EQ(&c[0], g_calls[0].client);
    EXPECT_EQ(&c[1], g_calls[1].client);
}

TEST_F(MonitorTest, ADifferentObjectIsNotTold)
{
    Watched *watched = new Watched;
    Watched *other = new Watched;
    MleMonitor::g_deleteNotifier.addCallback(watched, record, &c[0]);
    delete other;
    EXPECT_EQ(0u, g_calls.size());
    delete watched;
    EXPECT_EQ(1u, g_calls.size());
}

TEST_F(MonitorTest, AnObjectWithNoWatcherCanBeDeleted)
{
    Watched *object = new Watched;
    delete object;
    EXPECT_EQ(0u, g_calls.size());
}

// The watchers of an object are gone when the object is: a new object at the
// same address is not watched.
TEST_F(MonitorTest, TheWatchersAreRemovedWithTheObject)
{
    alignas(Watched) char storage[sizeof(Watched)];
    Watched *object = ::new (storage) Watched;
    MleMonitor::g_deleteNotifier.addCallback(object, record, &c[0]);
    object->~Watched();
    EXPECT_EQ(1u, g_calls.size());

    object = ::new (storage) Watched;
    object->~Watched();
    EXPECT_EQ(1u, g_calls.size());
}
