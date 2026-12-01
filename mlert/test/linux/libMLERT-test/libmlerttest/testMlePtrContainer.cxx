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

// Tests of MlePtrContainer, the array of pointers that Groups and Scenes are
// made from.

#include "fixtures.h"

// Include Magic Lantern header files.
#include "mle/MlePtrContainer.h"

static int g_items[8];

// MlePtrContainer is abstract: init is for the subclass.
class TestContainer : public MlePtrContainer<int *>
{
  public:
    TestContainer() : MlePtrContainer<int *>() {}
    TestContainer(int size) : MlePtrContainer<int *>(size) {}
    virtual void init(void) {}
};

TEST(MlePtrContainerTest, ADefaultContainerIsEmpty)
{
    TestContainer container;
    EXPECT_EQ(0, container.getSize());
}

TEST(MlePtrContainerTest, AddAndIndexUseTheItemType)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    ASSERT_EQ(2, container.getSize());
    int *first = container[0];
    EXPECT_EQ(&g_items[0], first);
    EXPECT_EQ(&g_items[1], container[1]);
}

TEST(MlePtrContainerTest, TheContainerGrows)
{
    TestContainer container(1);
    int values[40];
    for (int i = 0; i < 40; i++)
        container.add(&values[i]);
    ASSERT_EQ(40, container.getSize());
    EXPECT_EQ(&values[39], container[39]);
}

TEST(MlePtrContainerTest, FindGivesTheIndexOrMinusOne)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    container.add(&g_items[2]);
    EXPECT_EQ(0, container.MlePtrContainer<int *>::find(&g_items[0]));
    EXPECT_EQ(2, container.MlePtrContainer<int *>::find(&g_items[2]));
    EXPECT_EQ(-1, container.MlePtrContainer<int *>::find(&g_items[5]));
}

TEST(MlePtrContainerTest, ClearByIndexLeavesANullAndTheSize)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    container.add(&g_items[2]);
    container.clear(1);
    ASSERT_EQ(3, container.getSize());
    EXPECT_TRUE(container[1] == NULL);
    EXPECT_EQ(&g_items[0], container[0]);
    EXPECT_EQ(&g_items[2], container[2]);
}

static void clearIndexesThatAreNotThere(void)
{
    int values[3];
    {
        TestContainer container;
        container.add(&values[0]);
        container.add(&values[1]);
        container.clear(-1);
        container.clear(-100000);
        container.clear(2);
        container.clear(1000000);
        if (container.getSize() != 2 || container[0] != &values[0] || container[1] != &values[1])
            _exit(1);
    }
}

// Clear with an index that is not in the container does not write outside it.
TEST(MlePtrContainerTest, ClearOfAnIndexThatIsNotThereChangesNothing)
{
    ChildResult r = runInChild(clearIndexesThatAreNotThere);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

TEST(MlePtrContainerTest, ClearOfTheFirstAndTheLastIndex)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    container.clear(0);
    container.clear(1);
    EXPECT_EQ(2, container.getSize());
    EXPECT_TRUE(container[0] == NULL);
    EXPECT_TRUE(container[1] == NULL);
}

TEST(MlePtrContainerTest, ClearByPointerLeavesANullAndTheSize)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    container.clear(&g_items[1]);
    ASSERT_EQ(2, container.getSize());
    EXPECT_TRUE(container[1] == NULL);
    // A pointer that is not there changes nothing.
    container.clear(&g_items[4]);
    EXPECT_EQ(&g_items[0], container[0]);
}

TEST(MlePtrContainerTest, RemoveClosesTheGap)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    container.add(&g_items[2]);
    container.remove(&g_items[1]);
    ASSERT_EQ(2, container.getSize());
    EXPECT_EQ(&g_items[0], container[0]);
    EXPECT_EQ(&g_items[2], container[1]);
}

#ifdef MLE_DIGITAL_WORKPRINT

// A workprint build finds an item by name. The dictionary has (name, 1 + index)
// pairs: how the loaders register what they load.
TEST(MlePtrContainerTest, FindByNameUsesTheDictionary)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    container.m_dictionary.set("first", (void *)(size_t)1);
    container.m_dictionary.set("second", (void *)(size_t)2);
    EXPECT_EQ(&g_items[0], container.find("first"));
    EXPECT_EQ(&g_items[1], container.find("second"));
}

// A name in the dictionary whose item is not in the container any more (a
// Group that was removed) does not lead outside the container.
TEST(MlePtrContainerTest, FindByANameWhoseItemWasRemovedGivesNull)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    container.m_dictionary.set("second", (void *)(size_t)2);
    container.remove(&g_items[1]);
    EXPECT_TRUE(container.find("second") == NULL);
    container.m_dictionary.set("far", (void *)(size_t)100000);
    EXPECT_TRUE(container.find("far") == NULL);
}

TEST(MlePtrContainerTest, FindByANameThatIsNotThereGivesNull)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.m_dictionary.set("first", (void *)(size_t)1);
    EXPECT_TRUE(container.find("other") == NULL);
}

#else /* MLE_DIGITAL_WORKPRINT */

// A playprint build finds an item by its index.
TEST(MlePtrContainerTest, FindByIdIsTheIndex)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    EXPECT_EQ(&g_items[0], container.find(0));
    EXPECT_EQ(&g_items[1], container.find(1));
}

TEST(MlePtrContainerTest, FindByAnIdThatIsNotThereIsNull)
{
    TestContainer container;
    container.add(&g_items[0]);
    container.add(&g_items[1]);
    container.remove(&g_items[1]);
    EXPECT_TRUE(container.find(1) == NULL);
    EXPECT_TRUE(container.find(-1) == NULL);
    EXPECT_TRUE(container.find(100000) == NULL);
    EXPECT_EQ(&g_items[0], container.find(0));
}

#endif /* MLE_DIGITAL_WORKPRINT */
