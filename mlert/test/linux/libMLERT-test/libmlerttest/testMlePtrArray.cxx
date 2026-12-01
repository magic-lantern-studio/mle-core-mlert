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

// Tests of MlePtrArray, the growing array of pointers.

#include "fixtures.h"

// Include Magic Lantern header files.
#include "mle/MlePtrArray.h"

static int g_items[300];

static void *item(int i)
{
    return &g_items[i];
}

TEST(MlePtrArrayTest, ANewArrayIsEmpty)
{
    MlePtrArray array(4);
    EXPECT_EQ(0, array.getSize());
}

TEST(MlePtrArrayTest, AddKeepsTheOrder)
{
    MlePtrArray array(4);
    array.add(item(0));
    array.add(item(1));
    array.add(item(2));
    ASSERT_EQ(3, array.getSize());
    EXPECT_EQ(item(0), array[0]);
    EXPECT_EQ(item(1), array[1]);
    EXPECT_EQ(item(2), array[2]);
}

TEST(MlePtrArrayTest, TheArrayGrowsPastItsInitialSize)
{
    MlePtrArray array(2);
    for (int i = 0; i < 300; i++)
        array.add(item(i));
    ASSERT_EQ(300, array.getSize());
    for (int i = 0; i < 300; i++)
        EXPECT_EQ(item(i), array[i]) << i;
}

TEST(MlePtrArrayTest, AnElementCanBeChangedThroughTheIndex)
{
    MlePtrArray array(4);
    array.add(item(0));
    array.add(item(1));
    array[1] = item(7);
    EXPECT_EQ(item(7), array[1]);
    EXPECT_EQ(2, array.getSize());
}

TEST(MlePtrArrayTest, NullIsAnElement)
{
    MlePtrArray array(4);
    array.add(NULL);
    array.add(item(1));
    EXPECT_EQ(2, array.getSize());
    EXPECT_TRUE(array[0] == NULL);
    array.remove(NULL);
    EXPECT_EQ(1, array.getSize());
    EXPECT_EQ(item(1), array[0]);
}

TEST(MlePtrArrayTest, RemoveClosesTheGap)
{
    MlePtrArray array(4);
    for (int i = 0; i < 5; i++)
        array.add(item(i));
    array.remove(item(2));
    ASSERT_EQ(4, array.getSize());
    EXPECT_EQ(item(0), array[0]);
    EXPECT_EQ(item(1), array[1]);
    EXPECT_EQ(item(3), array[2]);
    EXPECT_EQ(item(4), array[3]);
}

TEST(MlePtrArrayTest, RemoveTheFirstAndTheLastElement)
{
    MlePtrArray array(4);
    for (int i = 0; i < 3; i++)
        array.add(item(i));
    array.remove(item(0));
    array.remove(item(2));
    ASSERT_EQ(1, array.getSize());
    EXPECT_EQ(item(1), array[0]);
    array.remove(item(1));
    EXPECT_EQ(0, array.getSize());
}

TEST(MlePtrArrayTest, RemoveOfAPointerThatIsNotThereChangesNothing)
{
    MlePtrArray array(4);
    array.add(item(0));
    array.add(item(1));
    array.remove(item(9));
    EXPECT_EQ(2, array.getSize());
    MlePtrArray empty(4);
    empty.remove(item(0));
    EXPECT_EQ(0, empty.getSize());
}

TEST(MlePtrArrayTest, RemoveTakesOutTheFirstOfEqualPointers)
{
    MlePtrArray array(4);
    array.add(item(0));
    array.add(item(1));
    array.add(item(0));
    array.remove(item(0));
    ASSERT_EQ(2, array.getSize());
    EXPECT_EQ(item(1), array[0]);
    EXPECT_EQ(item(0), array[1]);
}

TEST(MlePtrArrayTest, AnArrayCanBeEmptiedAndFilledAgain)
{
    MlePtrArray array(2);
    for (int round = 0; round < 3; round++)
    {
        for (int i = 0; i < 10; i++)
            array.add(item(i));
        for (int i = 0; i < 10; i++)
            array.remove(item(i));
        EXPECT_EQ(0, array.getSize());
    }
}

TEST(MlePtrArrayTest, TheObjectIsMadeAndFreedByTheOverloadedOperators)
{
    MlePtrArray *array = new MlePtrArray(4);
    array->add(item(1));
    EXPECT_EQ(1, array->getSize());
    delete array;
}

static void addToAnArrayOfSizeZero(void)
{
    MlePtrArray array(0);
    for (int i = 0; i < 20; i++)
        array.add(item(i));
    if (array.getSize() != 20)
        _exit(1);
    for (int i = 0; i < 20; i++)
        if (array[i] != item(i))
            _exit(2);
}

// The size that is given is a first size, so an array of no elements can be
// made, and must still grow.
TEST(MlePtrArrayTest, AnArrayOfSizeZeroCanGrow)
{
    ChildResult r = runInChild(addToAnArrayOfSizeZero);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

/*** Indexes that are not in the array ***/

// A slot after the last element still holds the pointer that was there before
// a remove, so a read past the end that is not checked finds it.
TEST(MlePtrArrayTest, AnIndexPastTheEndGivesNull)
{
    MlePtrArray array(8);
    array.add(item(0));
    array.add(item(1));
    array.add(item(2));
    array.remove(item(0));
    ASSERT_EQ(2, array.getSize());
    EXPECT_TRUE(array[2] == NULL);
    EXPECT_TRUE(array[7] == NULL);
    EXPECT_TRUE(array[1000000] == NULL);
}

TEST(MlePtrArrayTest, ANegativeIndexGivesNull)
{
    MlePtrArray array(4);
    array.add(item(0));
    EXPECT_TRUE(array[-1] == NULL);
    EXPECT_TRUE(array[-1000000] == NULL);
}

TEST(MlePtrArrayTest, AnEmptyArrayHasNoIndex)
{
    MlePtrArray array(4);
    EXPECT_TRUE(array[0] == NULL);
}

TEST(MlePtrArrayTest, AValueAssignedToAnIndexThatIsNotThereIsLost)
{
    MlePtrArray array(8);
    array.add(item(0));
    array.add(item(1));
    array.add(item(2));
    array.remove(item(2));
    array[2] = item(9);
    array[-1] = item(9);
    array[500000] = item(9);
    ASSERT_EQ(2, array.getSize());
    EXPECT_EQ(item(0), array[0]);
    EXPECT_EQ(item(1), array[1]);
    // It is not read back, from there or from another index that is not there.
    EXPECT_TRUE(array[2] == NULL);
    EXPECT_TRUE(array[3] == NULL);
    // And it does not appear when the array grows.
    array.add(item(3));
    EXPECT_EQ(item(3), array[2]);
}

TEST(MlePtrArrayTest, TheLastIndexAndTheFirstAreInTheArray)
{
    MlePtrArray array(4);
    array.add(item(0));
    array.add(item(1));
    EXPECT_EQ(item(0), array[0]);
    EXPECT_EQ(item(1), array[1]);
}
