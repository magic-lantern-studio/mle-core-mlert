/**
 * @file testLoader.cxx
 *
 * The Runtime Engine without a loader, and with one (mle/MleLoader.h).
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2026 Wizzer Works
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
//  For information concerning this source code, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

#include "gtest/gtest.h"

#include "mle/MleLoader.h"
#include "mle/MleLoad.h"
#include "mle/MleSet.h"

#include "fixtures.h"

class LoaderTest : public DirectorTest
{
  protected:
    virtual void SetUp()
    {
        DirectorTest::SetUp();
        mlSetLoader(NULL);
    }
};

#if defined(MLE_DIGITAL_PLAYPRINT)

namespace {
int g_asked = -1;
MleSet *recordIndex(int index) { g_asked = index; return NULL; }
}

TEST_F(LoaderTest, WithoutALoaderNoSetIsLoaded)
{
    EXPECT_TRUE(mlGetLoader() == NULL);
    EXPECT_TRUE(mlLoadSet(0) == NULL);
}

TEST_F(LoaderTest, ASetIsAskedOfTheLoaderByItsIndex)
{
    static const MleLoader loader = {
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, recordIndex };
    mlSetLoader(&loader);
    EXPECT_EQ(&loader, mlGetLoader());
    mlLoadSet(3);
    EXPECT_EQ(3, g_asked);
}

#else

namespace {
std::string g_asked;
MleSet *recordName(const char *name) { g_asked = name; return NULL; }
}

TEST_F(LoaderTest, WithoutALoaderNothingIsLoaded)
{
    EXPECT_TRUE(mlGetLoader() == NULL);
    EXPECT_TRUE(mlLoadSet("theSet") == NULL);
    EXPECT_TRUE(mlLoadGroup("group1") == NULL);
    EXPECT_TRUE(mlLoadScene("scene1") == NULL);
    EXPECT_TRUE(mlLoadMediaRef("media", NULL) == NULL);
}

TEST_F(LoaderTest, ASetIsAskedOfTheLoaderByItsName)
{
    static const MleLoader loader = {
        NULL, NULL, NULL, NULL, NULL, NULL, recordName, NULL };
    mlSetLoader(&loader);
    EXPECT_EQ(&loader, mlGetLoader());
    mlLoadSet("theSet");
    EXPECT_EQ("theSet", g_asked);
}

#endif
