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

// Tests of MlePQ, the priority queue. It is a heap in which the item with the
// highest key comes out first.

#include <algorithm>
#include <functional>
#include <random>
#include <vector>

#include "fixtures.h"

// Include Magic Lantern header files.
#include "mle/MlePq.h"

static MlePQItem makeItem(int key, long data = 0)
{
    MlePQItem item;
    item.m_key = key;
    item.m_data = (void *)data;
    return item;
}

// The heap condition: no item has a higher key than its parent. peek is the
// only way to see the items, and index 1 is the top.
static ::testing::AssertionResult isAHeap(MlePQ &queue)
{
    MlePQItem item, parent;
    for (unsigned int k = 2; k <= queue.getNumItems(); k++)
    {
        if (!queue.peek(k, item) || !queue.peek(k / 2, parent))
            return ::testing::AssertionFailure() << "cannot peek " << k;
        if (item.m_key > parent.m_key)
            return ::testing::AssertionFailure() << "item " << k << " (" << item.m_key
                << ") is above its parent (" << parent.m_key << ")";
    }
    return ::testing::AssertionSuccess();
}

// All the keys, from the top down, by removing them.
static std::vector<int> drain(MlePQ &queue)
{
    std::vector<int> keys;
    MlePQItem item;
    while (queue.remove(item))
        keys.push_back(item.m_key);
    return keys;
}

/*** Empty queues ***/

TEST(MlePQTest, ADefaultQueueIsEmpty)
{
    MlePQ queue;
    EXPECT_EQ(0u, queue.getNumItems());
}

TEST(MlePQTest, RemoveFromAnEmptyQueueIsFalseAndGivesTheLowestKey)
{
    MlePQ queue;
    MlePQItem item = makeItem(5, 5);
    EXPECT_FALSE(queue.remove(item));
    EXPECT_EQ(MLE_MIN_QPRIORITY, item.m_key);
    EXPECT_TRUE(item.m_data == NULL);
    MlePQ sized(10);
    EXPECT_FALSE(sized.remove(item));
}

TEST(MlePQTest, PeekAtAnEmptyQueueIsFalse)
{
    MlePQ queue(4);
    MlePQItem item = makeItem(1, 1);
    EXPECT_FALSE(queue.peek(1, item));
    EXPECT_EQ(MLE_MIN_QPRIORITY, item.m_key);
    EXPECT_TRUE(item.m_data == NULL);
}

TEST(MlePQTest, TheOtherCallsOnAnEmptyQueueDoNothing)
{
    MlePQ queue;
    MlePQItem item = makeItem(1, 1);
    queue.destroy();
    queue.destroy(3);
    queue.destroyItem(1);
    EXPECT_FALSE(queue.changeItem(1, 2));
    EXPECT_FALSE(queue.inQueue(1));
    EXPECT_FALSE(queue.inQueue(item));
    EXPECT_EQ(0u, queue.findItem(1));
    queue.clear();
    EXPECT_EQ(0u, queue.getNumItems());
}

/*** Insert and remove ***/

TEST(MlePQTest, TheHighestKeyComesOutFirst)
{
    MlePQ queue;
    int keys[] = { 3, 9, 1, 7, 5 };
    for (int k : keys)
    {
        MlePQItem item = makeItem(k, k);
        queue.insert(item);
    }
    EXPECT_EQ(5u, queue.getNumItems());
    EXPECT_EQ((std::vector<int>{ 9, 7, 5, 3, 1 }), drain(queue));
}

TEST(MlePQTest, TheDataGoesWithTheKey)
{
    MlePQ queue;
    for (int k = 1; k <= 20; k++)
    {
        MlePQItem item = makeItem(k, k * 100);
        queue.insert(item);
    }
    MlePQItem out;
    for (int k = 20; k >= 1; k--)
    {
        ASSERT_TRUE(queue.remove(out));
        EXPECT_EQ(k, out.m_key);
        EXPECT_EQ((void *)(long)(k * 100), out.m_data);
    }
}

TEST(MlePQTest, OneItem)
{
    MlePQ queue;
    MlePQItem item = makeItem(4, 44);
    queue.insert(item);
    EXPECT_EQ(1u, queue.getNumItems());
    MlePQItem out;
    ASSERT_TRUE(queue.remove(out));
    EXPECT_EQ(4, out.m_key);
    EXPECT_EQ(0u, queue.getNumItems());
    EXPECT_FALSE(queue.remove(out));
}

TEST(MlePQTest, NegativeAndZeroKeysAreKeys)
{
    MlePQ queue;
    int keys[] = { -5, 0, 3, -1, 0, -100 };
    for (int k : keys)
    {
        MlePQItem item = makeItem(k);
        queue.insert(item);
    }
    EXPECT_EQ((std::vector<int>{ 3, 0, 0, -1, -5, -100 }), drain(queue));
}

TEST(MlePQTest, EqualKeysAllComeOutTogether)
{
    MlePQ queue;
    for (int i = 0; i < 30; i++)
    {
        MlePQItem item = makeItem(i % 3, i);
        queue.insert(item);
    }
    std::vector<int> keys = drain(queue);
    ASSERT_EQ(30u, keys.size());
    EXPECT_TRUE(std::is_sorted(keys.begin(), keys.end(), std::greater<int>()));
    EXPECT_EQ(10, std::count(keys.begin(), keys.end(), 2));
}

TEST(MlePQTest, EqualKeysKeepAllTheirData)
{
    MlePQ queue;
    for (int i = 0; i < 10; i++)
    {
        MlePQItem item = makeItem(7, i);
        queue.insert(item);
    }
    std::vector<long> data;
    MlePQItem out;
    while (queue.remove(out))
        data.push_back((long)out.m_data);
    std::sort(data.begin(), data.end());
    for (int i = 0; i < 10; i++)
        EXPECT_EQ(i, data[i]);
}

TEST(MlePQTest, TheQueueGrowsPastItsInitialSize)
{
    MlePQ queue(2);
    for (int i = 0; i < 200; i++)
    {
        MlePQItem item = makeItem(i);
        queue.insert(item);
    }
    EXPECT_EQ(200u, queue.getNumItems());
    EXPECT_TRUE(isAHeap(queue));
    std::vector<int> keys = drain(queue);
    ASSERT_EQ(200u, keys.size());
    EXPECT_EQ(199, keys.front());
    EXPECT_EQ(0, keys.back());
}

TEST(MlePQTest, ADefaultQueueGrowsByTheIncrement)
{
    MlePQ queue;
    for (int i = 0; i < 3 * MLE_INC_QSIZE + 5; i++)
    {
        MlePQItem item = makeItem(i);
        queue.insert(item);
    }
    EXPECT_EQ((unsigned int)(3 * MLE_INC_QSIZE + 5), queue.getNumItems());
    EXPECT_TRUE(isAHeap(queue));
}

TEST(MlePQTest, ASizeOfZeroGrows)
{
    MlePQ queue(0);
    for (int i = 0; i < 10; i++)
    {
        MlePQItem item = makeItem(i);
        queue.insert(item);
    }
    EXPECT_EQ(10u, queue.getNumItems());
    EXPECT_TRUE(isAHeap(queue));
}

// A random sequence of inserts and removes, checked against a sorted copy,
// with the heap condition checked after every step.
TEST(MlePQTest, ARandomSequenceAgreesWithASortedList)
{
    std::mt19937 rng(12345);
    MlePQ queue(4);
    std::vector<int> model;
    for (int step = 0; step < 2000; step++)
    {
        if (model.empty() || rng() % 3 != 0)
        {
            int k = (int)(rng() % 50) - 25;
            MlePQItem item = makeItem(k, step);
            queue.insert(item);
            model.push_back(k);
        }
        else
        {
            MlePQItem out;
            ASSERT_TRUE(queue.remove(out));
            std::vector<int>::iterator top = std::max_element(model.begin(), model.end());
            ASSERT_EQ(*top, out.m_key) << "step " << step;
            model.erase(top);
        }
        ASSERT_EQ(model.size(), queue.getNumItems());
        ASSERT_TRUE(isAHeap(queue)) << "step " << step;
    }
}

/*** Remove by priority, destroy ***/

TEST(MlePQTest, RemoveByPriorityGivesAllItemsOfThatPriority)
{
    MlePQ queue;
    for (int i = 0; i < 20; i++)
    {
        MlePQItem item = makeItem(i % 4, i);
        queue.insert(item);
    }
    MlePQItem *items = NULL;
    unsigned int num = 0;
    ASSERT_TRUE(queue.remove(2, &items, &num));
    ASSERT_EQ(5u, num);
    std::vector<long> data;
    for (unsigned int i = 0; i < num; i++)
    {
        EXPECT_EQ(2, items[i].m_key);
        data.push_back((long)items[i].m_data);
    }
    std::sort(data.begin(), data.end());
    EXPECT_EQ((std::vector<long>{ 2, 6, 10, 14, 18 }), data);
    delete [] items;
    EXPECT_EQ(15u, queue.getNumItems());
    EXPECT_FALSE(queue.inQueue(2));
    EXPECT_TRUE(isAHeap(queue));
}

TEST(MlePQTest, RemoveByAPriorityThatIsNotThereIsFalse)
{
    MlePQ queue;
    MlePQItem item = makeItem(1);
    queue.insert(item);
    MlePQItem *items = (MlePQItem *)0x1;
    unsigned int num = 99;
    EXPECT_FALSE(queue.remove(5, &items, &num));
    EXPECT_TRUE(items == NULL);
    EXPECT_EQ(0u, num);
    EXPECT_EQ(1u, queue.getNumItems());
}

TEST(MlePQTest, DestroyDropsTheTop)
{
    MlePQ queue;
    for (int k : { 1, 5, 3 })
    {
        MlePQItem item = makeItem(k);
        queue.insert(item);
    }
    queue.destroy();
    EXPECT_EQ((std::vector<int>{ 3, 1 }), drain(queue));
}

TEST(MlePQTest, DestroyByPriorityDropsAllItemsOfThatPriority)
{
    MlePQ queue;
    for (int i = 0; i < 12; i++)
    {
        MlePQItem item = makeItem(i % 3, i);
        queue.insert(item);
    }
    queue.destroy(1);
    EXPECT_EQ(8u, queue.getNumItems());
    EXPECT_FALSE(queue.inQueue(1));
    EXPECT_TRUE(queue.inQueue(0));
    EXPECT_TRUE(queue.inQueue(2));
    EXPECT_TRUE(isAHeap(queue));
    // A priority that is not there changes nothing.
    queue.destroy(9);
    EXPECT_EQ(8u, queue.getNumItems());
}

TEST(MlePQTest, DestroyAnItemAtAnyPlaceKeepsTheHeap)
{
    for (unsigned int k = 1; k <= 31; k++)
    {
        MlePQ queue;
        std::mt19937 rng(k);
        for (int i = 0; i < 31; i++)
        {
            MlePQItem item = makeItem((int)(rng() % 100), i);
            queue.insert(item);
        }
        queue.destroyItem(k);
        EXPECT_EQ(30u, queue.getNumItems()) << k;
        EXPECT_TRUE(isAHeap(queue)) << k;
    }
}

TEST(MlePQTest, DestroyAnItemThatIsNotThereDoesNothing)
{
    MlePQ queue;
    MlePQItem item = makeItem(1);
    queue.insert(item);
    queue.destroyItem(0);
    queue.destroyItem(2);
    EXPECT_EQ(1u, queue.getNumItems());
    queue.destroyItem(1);
    EXPECT_EQ(0u, queue.getNumItems());
}

/*** Find, in, peek ***/

TEST(MlePQTest, FindByPriorityGivesAnIndexOrZero)
{
    MlePQ queue;
    for (int k : { 5, 8, 2 })
    {
        MlePQItem item = makeItem(k, k);
        queue.insert(item);
    }
    unsigned int k = queue.findItem(8);
    EXPECT_EQ(1u, k);
    MlePQItem item;
    ASSERT_TRUE(queue.peek(queue.findItem(2), item));
    EXPECT_EQ(2, item.m_key);
    EXPECT_EQ(0u, queue.findItem(99));
}

TEST(MlePQTest, FindByItemNeedsTheKeyAndTheData)
{
    MlePQ queue;
    for (int i = 0; i < 5; i++)
    {
        MlePQItem item = makeItem(3, i);
        queue.insert(item);
    }
    MlePQItem wanted = makeItem(3, 2);
    EXPECT_NE(0u, queue.findItem(wanted));
    EXPECT_TRUE(queue.inQueue(wanted));
    MlePQItem other = makeItem(3, 9);
    EXPECT_EQ(0u, queue.findItem(other));
    EXPECT_FALSE(queue.inQueue(other));
    MlePQItem otherKey = makeItem(4, 2);
    EXPECT_FALSE(queue.inQueue(otherKey));
}

static MlBoolean dataIs(MlePQItem &item, void *clientData)
{
    return item.m_data == clientData;
}

TEST(MlePQTest, FindByACallback)
{
    MlePQ queue;
    for (int i = 1; i <= 6; i++)
    {
        MlePQItem item = makeItem(i, i * 10);
        queue.insert(item);
    }
    unsigned int k = queue.findItem(dataIs, (void *)40L);
    ASSERT_NE(0u, k);
    MlePQItem item;
    ASSERT_TRUE(queue.peek(k, item));
    EXPECT_EQ(4, item.m_key);
    EXPECT_EQ(0u, queue.findItem(dataIs, (void *)41L));
}

TEST(MlePQTest, InQueueByPriority)
{
    MlePQ queue;
    MlePQItem item = makeItem(6);
    queue.insert(item);
    EXPECT_TRUE(queue.inQueue(6));
    EXPECT_FALSE(queue.inQueue(7));
}

TEST(MlePQTest, PeekDoesNotRemove)
{
    MlePQ queue;
    for (int k : { 4, 9 })
    {
        MlePQItem item = makeItem(k, k);
        queue.insert(item);
    }
    MlePQItem item;
    ASSERT_TRUE(queue.peek(1, item));
    EXPECT_EQ(9, item.m_key);
    EXPECT_EQ(2u, queue.getNumItems());
    EXPECT_FALSE(queue.peek(0, item));
    EXPECT_FALSE(queue.peek(3, item));
}

/*** Change, replace ***/

TEST(MlePQTest, ChangeItemMovesAnItemAndKeepsItsData)
{
    MlePQ queue;
    for (int k : { 1, 2, 3, 4, 5 })
    {
        MlePQItem item = makeItem(k, k * 100);
        queue.insert(item);
    }
    // Make the lowest the highest.
    unsigned int low = queue.findItem(1);
    ASSERT_TRUE(queue.changeItem(low, 50));
    MlePQItem top;
    ASSERT_TRUE(queue.peek(1, top));
    EXPECT_EQ(50, top.m_key);
    EXPECT_EQ((void *)100L, top.m_data);
    EXPECT_EQ(5u, queue.getNumItems());
    EXPECT_TRUE(isAHeap(queue));
    // And the highest the lowest.
    ASSERT_TRUE(queue.changeItem(1, -7));
    EXPECT_EQ((std::vector<int>{ 5, 4, 3, 2, -7 }), drain(queue));
}

TEST(MlePQTest, ChangeItemAtAnIndexThatIsNotThereIsFalse)
{
    MlePQ queue;
    MlePQItem item = makeItem(1);
    queue.insert(item);
    EXPECT_FALSE(queue.changeItem(0, 5));
    EXPECT_FALSE(queue.changeItem(2, 5));
    EXPECT_EQ(1u, queue.getNumItems());
}

// replace puts a new item in place of the top, unless the new item is higher
// than the top.
TEST(MlePQTest, ReplaceExchangesTheTopForALowerItem)
{
    MlePQ queue;
    for (int k : { 10, 8, 6 })
    {
        MlePQItem item = makeItem(k, k);
        queue.insert(item);
    }
    MlePQItem lower = makeItem(7, 77);
    EXPECT_TRUE(queue.replace(lower));
    EXPECT_EQ(3u, queue.getNumItems());
    EXPECT_FALSE(queue.inQueue(10));
    EXPECT_TRUE(queue.inQueue(lower));
    EXPECT_TRUE(isAHeap(queue));
    EXPECT_EQ((std::vector<int>{ 8, 7, 6 }), drain(queue));
}

TEST(MlePQTest, ReplaceWithAHigherItemChangesNothing)
{
    MlePQ queue;
    for (int k : { 10, 8, 6 })
    {
        MlePQItem item = makeItem(k, k);
        queue.insert(item);
    }
    MlePQItem higher = makeItem(11, 111);
    EXPECT_FALSE(queue.replace(higher));
    EXPECT_EQ(3u, queue.getNumItems());
    EXPECT_FALSE(queue.inQueue(higher));
    EXPECT_EQ((std::vector<int>{ 10, 8, 6 }), drain(queue));
}

TEST(MlePQTest, ReplaceInAQueueThatWasNeverFilledIsFalse)
{
    MlePQ queue;
    MlePQItem item = makeItem(1, 1);
    EXPECT_FALSE(queue.replace(item));
    EXPECT_EQ(0u, queue.getNumItems());
}

/*** Copy, join, sort, assign, clear ***/

TEST(MlePQTest, CopyQueueIsACopy)
{
    MlePQ queue;
    for (int k : { 3, 1, 2 })
    {
        MlePQItem item = makeItem(k, k);
        queue.insert(item);
    }
    MlePQItem *copy = NULL;
    ASSERT_EQ(3u, queue.copyQueue(&copy));
    ASSERT_TRUE(copy != NULL);
    std::vector<int> keys;
    for (int i = 0; i < 3; i++)
        keys.push_back(copy[i].m_key);
    std::sort(keys.begin(), keys.end());
    EXPECT_EQ((std::vector<int>{ 1, 2, 3 }), keys);
    // The copy is not the queue.
    copy[0].m_key = 100;
    EXPECT_FALSE(queue.inQueue(100));
    delete [] copy;
}

TEST(MlePQTest, CopyQueueOfAnEmptyQueueIsNull)
{
    MlePQ queue;
    MlePQItem *copy = (MlePQItem *)0x1;
    EXPECT_EQ(0u, queue.copyQueue(&copy));
    EXPECT_TRUE(copy == NULL);
}

TEST(MlePQTest, JoinMakesOneQueueOfTwo)
{
    MlePQ one, two;
    for (int k : { 5, 1, 9 })
    {
        MlePQItem item = makeItem(k);
        one.insert(item);
    }
    for (int k : { 4, 10 })
    {
        MlePQItem item = makeItem(k);
        two.insert(item);
    }
    MlePQ *joined = MlePQ::join(one, two);
    ASSERT_TRUE(joined != NULL);
    EXPECT_EQ(5u, joined->getNumItems());
    EXPECT_EQ((std::vector<int>{ 10, 9, 5, 4, 1 }), drain(*joined));
    // The queues that were joined are not changed.
    EXPECT_EQ(3u, one.getNumItems());
    EXPECT_EQ(2u, two.getNumItems());
    delete joined;
}

TEST(MlePQTest, JoinWithAnEmptyQueue)
{
    MlePQ one, empty;
    MlePQItem item = makeItem(3);
    one.insert(item);
    MlePQ *joined = MlePQ::join(one, empty);
    ASSERT_TRUE(joined != NULL);
    EXPECT_EQ(1u, joined->getNumItems());
    delete joined;
    joined = MlePQ::join(empty, one);
    ASSERT_TRUE(joined != NULL);
    EXPECT_EQ(1u, joined->getNumItems());
    delete joined;
}

TEST(MlePQTest, JoinOfTwoEmptyQueuesIsNull)
{
    MlePQ one, two;
    EXPECT_TRUE(MlePQ::join(one, two) == NULL);
}

TEST(MlePQTest, SortPutsTheLowestFirst)
{
    MlePQItem items[6] = { makeItem(4, 1), makeItem(-2, 2), makeItem(9, 3),
        makeItem(0, 4), makeItem(4, 5), makeItem(7, 6) };
    MlePQ::sort(items, 6);
    int expected[6] = { -2, 0, 4, 4, 7, 9 };
    for (int i = 0; i < 6; i++)
        EXPECT_EQ(expected[i], items[i].m_key) << i;
}

TEST(MlePQTest, SortOfNothingAndOfOneItem)
{
    MlePQItem one = makeItem(3, 3);
    MlePQ::sort(&one, 1);
    EXPECT_EQ(3, one.m_key);
    MlePQ::sort(&one, 0);
    EXPECT_EQ(3, one.m_key);
}

TEST(MlePQTest, AssignmentCopiesTheItemsAndDropsTheOldOnes)
{
    MlePQ from, to;
    for (int k : { 3, 6, 9 })
    {
        MlePQItem item = makeItem(k);
        from.insert(item);
    }
    MlePQItem old = makeItem(100);
    to.insert(old);
    to = from;
    EXPECT_EQ(3u, to.getNumItems());
    EXPECT_FALSE(to.inQueue(100));
    EXPECT_EQ(3u, from.getNumItems());
    EXPECT_EQ((std::vector<int>{ 9, 6, 3 }), drain(to));
}

TEST(MlePQTest, AssignmentToItselfKeepsTheItems)
{
    MlePQ queue;
    for (int k : { 3, 6, 9 })
    {
        MlePQItem item = makeItem(k);
        queue.insert(item);
    }
    MlePQ &same = queue;
    queue = same;
    EXPECT_EQ(3u, queue.getNumItems());
}

TEST(MlePQTest, ClearEmptiesTheQueueAndItCanBeUsedAgain)
{
    MlePQ queue(4);
    for (int i = 0; i < 10; i++)
    {
        MlePQItem item = makeItem(i);
        queue.insert(item);
    }
    queue.clear();
    EXPECT_EQ(0u, queue.getNumItems());
    MlePQItem out;
    EXPECT_FALSE(queue.remove(out));
    MlePQItem item = makeItem(2);
    queue.insert(item);
    EXPECT_EQ(1u, queue.getNumItems());
}

TEST(MlePQTest, TheObjectIsMadeAndFreedByTheOverloadedOperators)
{
    MlePQ *queue = new MlePQ(4);
    MlePQItem item = makeItem(1);
    queue->insert(item);
    EXPECT_EQ(1u, queue->getNumItems());
    delete queue;
}

/*** The limits of the keys ***/

static void insertTheHighestKey(void)
{
    MlePQ queue;
    for (int k : { 3, 1, 2 })
    {
        MlePQItem item = makeItem(k);
        queue.insert(item);
    }
    MlePQItem top = makeItem(MLE_MAX_QPRIORITY, 7);
    queue.insert(top);
    MlePQItem out;
    if (!queue.remove(out) || out.m_key != MLE_MAX_QPRIORITY)
        _exit(1);
    if (!queue.remove(out) || out.m_key != 3)
        _exit(2);
}

// The highest key is the sentinel that stops the loop of the heap, so an item
// with it must still be put at the top, and not loop for ever.
TEST(MlePQTest, TheHighestKeyCanBeInserted)
{
    ChildResult r = runInChild(insertTheHighestKey);
    EXPECT_TRUE(r.exited) << "signal " << r.signal << " (" << SIGALRM << " is the time limit)";
    EXPECT_EQ(0, r.code);
}

static void changeAnItemToTheHighestKey(void)
{
    MlePQ queue;
    for (int k : { 3, 1, 2 })
    {
        MlePQItem item = makeItem(k);
        queue.insert(item);
    }
    if (!queue.changeItem(queue.findItem(1), MLE_MAX_QPRIORITY))
        _exit(1);
    MlePQItem out;
    if (!queue.remove(out) || out.m_key != MLE_MAX_QPRIORITY)
        _exit(2);
}

TEST(MlePQTest, AnItemCanBeChangedToTheHighestKey)
{
    ChildResult r = runInChild(changeAnItemToTheHighestKey);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

TEST(MlePQTest, TheLowestKeyCanBeInserted)
{
    MlePQ queue;
    for (int k : { 3, MLE_MIN_QPRIORITY, 2 })
    {
        MlePQItem item = makeItem(k);
        queue.insert(item);
    }
    EXPECT_EQ((std::vector<int>{ 3, 2, MLE_MIN_QPRIORITY }), drain(queue));
}
