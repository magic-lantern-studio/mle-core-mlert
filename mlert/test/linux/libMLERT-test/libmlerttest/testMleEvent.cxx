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
// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleEvent.h"

TEST(MleEventTest, TheGroupAndTheIdComeBack)
{
    int cid = mleMakeId(3, 7);
    EXPECT_EQ(3, mleGetGroupId(cid));
    EXPECT_EQ(7, mleGetEventId(cid));
}

// The id is a short, so it is more than one byte.
TEST(MleEventTest, AnIdOfTwoBytesComesBack)
{
    int cid = mleMakeId(1, 0x1234);
    EXPECT_EQ(1, mleGetGroupId(cid));
    EXPECT_EQ(0x1234, mleGetEventId(cid));
}

TEST(MleEventTest, TheLargestIdAndGroupComeBack)
{
    int cid = mleMakeId(0x7FFF, 0x7FFF);
    EXPECT_EQ(0x7FFF, mleGetGroupId(cid));
    EXPECT_EQ(0x7FFF, mleGetEventId(cid));
}

// A negative id has its sign bits in the group if it is not masked.
TEST(MleEventTest, ANegativeIdDoesNotChangeTheGroup)
{
    int cid = mleMakeId(5, -1);
    EXPECT_EQ(5, mleGetGroupId(cid));
    EXPECT_EQ(-1, mleGetEventId(cid));
}

TEST(MleEventTest, ANegativeGroupComesBack)
{
    int cid = mleMakeId(-2, 9);
    EXPECT_EQ(-2, mleGetGroupId(cid));
    EXPECT_EQ(9, mleGetEventId(cid));
}

TEST(MleEventTest, DifferentIdsAreDifferent)
{
    EXPECT_NE(mleMakeId(1, 2), mleMakeId(1, 3));
    EXPECT_NE(mleMakeId(1, 2), mleMakeId(2, 2));
    EXPECT_NE(mleMakeId(1, 0x102), mleMakeId(1, 0x202));
}
