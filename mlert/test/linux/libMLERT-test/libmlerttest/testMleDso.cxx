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
#include <string.h>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleDsoLoader.h"
#include "mle/MleDso.h"

// mlLoadDSO(type) finds the initClass of the class "type" (in a library
// already loaded, in "type.so" or "libtype.so" on the search path, or in the
// program) and calls it. Zero is returned when it did. The libraries of the
// tests are built in the directory MLERT_DSO_DIR, which is not on the
// default search path ("", "./" and "$MLE_ROOT/lib/").

// The loader of mlLoadDSO.
extern MleDSOLoader g_loader;

// The initClass of the classes in the libraries call this.
static int g_initCount = 0;
static char g_initNames[8][32];

extern "C" void mlertTestDsoInitialized(const char *name)
{
    if (g_initCount < 8)
    {
        strncpy(g_initNames[g_initCount], name, 31);
        g_initNames[g_initCount][31] = 0;
    }
    g_initCount++;
}

// A class of the program, not of a library.
class DsoInProgram
{
  public:
    static void initClass(void);
};

void DsoInProgram::initClass(void)
{
    mlertTestDsoInitialized("DsoInProgram");
}

namespace {

char *g_testPath[] = { (char *)MLERT_DSO_DIR "/", NULL };

class DsoTest : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
        g_initCount = 0;
    }

    virtual void TearDown()
    {
        // The default search path.
        g_loader.setSearchList(NULL);
    }

    void useTestPath()
    {
        g_loader.setSearchList(g_testPath);
    }
};

}

TEST_F(DsoTest, AClassWithoutANameIsNotLoaded)
{
    EXPECT_NE(0, mlLoadDSO(NULL));
}

TEST_F(DsoTest, AClassInALibraryThatIsNotOnTheSearchPathIsNotLoaded)
{
    EXPECT_NE(0, mlLoadDSO("DsoClass"));
    fflush(stdout);
    EXPECT_EQ(0, g_initCount);
}

TEST_F(DsoTest, AClassInALibraryOnTheSearchPathIsLoadedAndInitialized)
{
    useTestPath();
    EXPECT_EQ(0, mlLoadDSO("DsoClass"));
    fflush(stdout);
    ASSERT_EQ(1, g_initCount);
    EXPECT_STREQ("DsoClass", g_initNames[0]);
}

TEST_F(DsoTest, TheLibraryCanBeNamedWithTheLibPrefix)
{
    useTestPath();
    EXPECT_EQ(0, mlLoadDSO("DsoLibClass"));
    fflush(stdout);
    ASSERT_EQ(1, g_initCount);
    EXPECT_STREQ("DsoLibClass", g_initNames[0]);
}

// DsoOther has no library of its own: it is found in DsoClass.so, which was
// loaded for DsoClass.
TEST_F(DsoTest, AnotherClassOfALibraryThatIsLoadedIsFoundInIt)
{
    useTestPath();
    ASSERT_EQ(0, mlLoadDSO("DsoClass"));
    EXPECT_EQ(0, mlLoadDSO("DsoOther"));
    fflush(stdout);
    ASSERT_EQ(2, g_initCount);
    EXPECT_STREQ("DsoOther", g_initNames[1]);
}

TEST_F(DsoTest, AClassOfALibraryThatIsNotLoadedIsNotFoundByAnotherName)
{
    useTestPath();
    EXPECT_NE(0, mlLoadDSO("DsoOther"));
    fflush(stdout);
    EXPECT_EQ(0, g_initCount);
}

// initClass is called on each load: a class must guard against a second
// registration (mleRegisterActorClass does).
TEST_F(DsoTest, AClassIsInitializedAgainEachTimeItIsLoaded)
{
    useTestPath();
    EXPECT_EQ(0, mlLoadDSO("DsoClass"));
    EXPECT_EQ(0, mlLoadDSO("DsoClass"));
    fflush(stdout);
    EXPECT_EQ(2, g_initCount);
}

TEST_F(DsoTest, ALibraryWithNoInitClassForTheClassIsAnError)
{
    useTestPath();
    EXPECT_NE(0, mlLoadDSO("DsoNoInit"));
    fflush(stdout);
    EXPECT_EQ(0, g_initCount);
}

TEST_F(DsoTest, AClassOfTheProgramIsFoundWithNoLibrary)
{
    EXPECT_EQ(0, mlLoadDSO("DsoInProgram"));
    fflush(stdout);
    ASSERT_EQ(1, g_initCount);
    EXPECT_STREQ("DsoInProgram", g_initNames[0]);
}

TEST_F(DsoTest, AClassThatIsNowhereIsAnError)
{
    useTestPath();
    EXPECT_NE(0, mlLoadDSO("NoSuchDsoClass"));
    fflush(stdout);
    EXPECT_EQ(0, g_initCount);
}
