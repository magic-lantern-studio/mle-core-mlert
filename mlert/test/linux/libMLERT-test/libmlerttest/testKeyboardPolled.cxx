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
#include <new>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files. The headers that MleKeyboardPolled.h
// includes are included first: the tests use its private keyWentDown and
// keyWentUp, which the platform event handlers call, to make the key events
// (there is no window).
#include "mle/mlTypes.h"
#include "mle/MleEventDispatcher.h"
#include "mle/MleKeyMap.h"
#include "mle/mlPlatformData.h"
#define private public
#include "mle/MleKeyboardPolled.h"
#undef private

#if defined(_MSC_VER)
// The names that MSVC gives members have their access in them: these are the
// public names that the tests use, for the private members of the library.
#pragma comment(linker, "/alternatename:?keyWentDown@MleKeyboardPolled@@QEAAXI@Z=?keyWentDown@MleKeyboardPolled@@AEAAXI@Z")
#pragma comment(linker, "/alternatename:?keyWentUp@MleKeyboardPolled@@QEAAXI@Z=?keyWentUp@MleKeyboardPolled@@AEAAXI@Z")
#endif

#include "fixtures.h"

#if defined(_WIN32)
// The keys are Windows virtual key codes, and the platform data of a Windows
// title is MleWin32PlatformData.
#if !defined(MLE_REHEARSAL)
typedef MleWin32PlatformData MleIvPlatformData;
#endif
const unsigned int kKeyA = 0x41;
const unsigned int kKeyB = 0x42;
const unsigned int kKeyReturn = 0x0D;
#else
// The keys are X key symbols (MleKeyMap.h defines the MLE_KEY_ symbols only
// for an Xt, Qt or Windows build).
const unsigned int kKeyA = 0x41;
const unsigned int kKeyB = 0x42;
const unsigned int kKeyReturn = 0xFF0D;
#endif

namespace {

class KeyboardTest : public DirectorTest
{
  protected:
    virtual void SetUp()
    {
        DirectorTest::SetUp();
        m_platform = new MleIvPlatformData;
        g_theTitle->m_platformData = m_platform;
    }

    virtual void TearDown()
    {
        delete m_platform;
        DirectorTest::TearDown();
    }

    MleIvPlatformData *m_platform;
};

}

TEST_F(KeyboardTest, AManagerIsTheCurrentOneUntilItIsDeleted)
{
    EXPECT_FALSE(m_platform->hasKeyboardManager());
    MleKeyboardPolled *keyboard = new MleKeyboardPolled;
    EXPECT_EQ(keyboard, MleKeyboardPolled::g_keyboardManager);
    EXPECT_TRUE(m_platform->hasKeyboardManager());
    delete keyboard;
    EXPECT_TRUE(MleKeyboardPolled::g_keyboardManager == NULL);
    EXPECT_FALSE(m_platform->hasKeyboardManager());
    // Another one can be made when it is deleted.
    keyboard = new MleKeyboardPolled;
    EXPECT_EQ(keyboard, MleKeyboardPolled::g_keyboardManager);
    delete keyboard;
}

TEST_F(KeyboardTest, NoKeyIsDownAtFirst)
{
    MleKeyboardPolled keyboard;
    EXPECT_FALSE(keyboard.keyDown(kKeyA));
    EXPECT_FALSE(keyboard.keyDown(kKeyReturn));
}

TEST_F(KeyboardTest, AKeyIsDownFromWhenItGoesDownUntilItGoesUp)
{
    MleKeyboardPolled keyboard;
    keyboard.keyWentDown(kKeyA);
    EXPECT_TRUE(keyboard.keyDown(kKeyA));
    EXPECT_FALSE(keyboard.keyDown(kKeyB));
    keyboard.keyWentUp(kKeyA);
    EXPECT_FALSE(keyboard.keyDown(kKeyA));
}

// A key that repeats goes down again before it goes up: it is kept once.
TEST_F(KeyboardTest, AKeyThatRepeatsIsUpAfterOneKeyUp)
{
    MleKeyboardPolled keyboard;
    keyboard.keyWentDown(kKeyA);
    keyboard.keyWentDown(kKeyA);
    keyboard.keyWentDown(kKeyA);
    keyboard.keyWentUp(kKeyA);
    EXPECT_FALSE(keyboard.keyDown(kKeyA));
}

TEST_F(KeyboardTest, KeysThatAreDownTogetherAreEachDown)
{
    MleKeyboardPolled keyboard;
    for (unsigned int k = 1; k <= MLE_MAX_NUMBER_OF_SIMULTANEOUS_KEYS_DOWN; k++)
        keyboard.keyWentDown(0x100 + k);
    for (unsigned int k = 1; k <= MLE_MAX_NUMBER_OF_SIMULTANEOUS_KEYS_DOWN; k++)
        EXPECT_TRUE(keyboard.keyDown(0x100 + k)) << k;
    keyboard.keyWentUp(0x105);
    EXPECT_FALSE(keyboard.keyDown(0x105));
    EXPECT_TRUE(keyboard.keyDown(0x104));
    EXPECT_TRUE(keyboard.keyDown(0x106));
    // The entry that was freed is used again.
    keyboard.keyWentDown(kKeyA);
    EXPECT_TRUE(keyboard.keyDown(kKeyA));
    EXPECT_TRUE(keyboard.keyDown(0x101));
}

// When more keys are down than the table holds, the table is emptied and
// holds the last key only.
TEST_F(KeyboardTest, AKeyMoreThanTheTableHoldsEmptiesTheTable)
{
    MleKeyboardPolled keyboard;
    for (unsigned int k = 1; k <= MLE_MAX_NUMBER_OF_SIMULTANEOUS_KEYS_DOWN; k++)
        keyboard.keyWentDown(0x100 + k);
    keyboard.keyWentDown(kKeyA);
    EXPECT_TRUE(keyboard.keyDown(kKeyA));
    for (unsigned int k = 1; k <= MLE_MAX_NUMBER_OF_SIMULTANEOUS_KEYS_DOWN; k++)
        EXPECT_FALSE(keyboard.keyDown(0x100 + k)) << k;
}

TEST_F(KeyboardTest, AKeyThatIsNotDownGoingUpChangesNothing)
{
    MleKeyboardPolled keyboard;
    keyboard.keyWentDown(kKeyA);
    keyboard.keyWentUp(kKeyB);
    EXPECT_TRUE(keyboard.keyDown(kKeyA));
    EXPECT_FALSE(keyboard.keyDown(kKeyB));
}

// Zero marks a free entry of the table: it is never a key that is down (it
// was, whenever an entry was free).
TEST_F(KeyboardTest, ZeroIsNeverAKeyThatIsDown)
{
    MleKeyboardPolled keyboard;
    EXPECT_FALSE(keyboard.keyDown(0));
    keyboard.keyWentDown(0);
    EXPECT_FALSE(keyboard.keyDown(0));
    keyboard.keyWentDown(kKeyA);
    EXPECT_FALSE(keyboard.keyDown(0));
}

TEST_F(KeyboardTest, TheKeyboardIsActiveWhenThePlatformSaysSo)
{
    MleKeyboardPolled keyboard;
    EXPECT_FALSE(keyboard.keyboardIsActive());
#if defined(_WIN32)
    // Windows asks which window has the focus, and there is none.
    EXPECT_FALSE(keyboard.keyboardIsActive());
#else
    m_platform->m_keyboardActive = TRUE;
#if defined(MLE_REHEARSAL)
    // The rehearsal player sets it from the focus of its window.
    EXPECT_TRUE(keyboard.keyboardIsActive());
#else
    // There is no window system in this build: it is never active.
    EXPECT_FALSE(keyboard.keyboardIsActive());
#endif
#endif
}

// The platform data is made with no manager and no window (its members were
// not set by anything: a keyboard manager asserted that there was none).
TEST(KeyboardPlatformTest, ThePlatformDataHasNoManagerWhenItIsMade)
{
    alignas(MleIvPlatformData) unsigned char buffer[sizeof(MleIvPlatformData)];
    memset(buffer, 0xff, sizeof(buffer));
    MleIvPlatformData *platform = new (buffer) MleIvPlatformData;
    EXPECT_FALSE(platform->hasKeyboardManager());
    EXPECT_FALSE(platform->hasMouseManager());
    EXPECT_FALSE(platform->hasJoystickManager());
    EXPECT_EQ(0, platform->m_focusEventHandlerRefCount);
#if !defined(_WIN32) || defined(MLE_REHEARSAL)
    EXPECT_FALSE(platform->m_inFocus);
    EXPECT_FALSE(platform->m_keyboardActive);
#endif
    EXPECT_TRUE(platform->m_widget == NULL);
    platform->~MleIvPlatformData();
}

#if defined(MLE_DEBUG)
namespace {
void makeTwoManagers()
{
    MleDirector director;
    memset(&director, 0, sizeof(director));
    g_theTitle = &director;
    MleIvPlatformData platform;
    director.m_platformData = &platform;
    new MleKeyboardPolled;
    new MleKeyboardPolled;
    _exit(0);
}

void getInputString()
{
    MleDirector director;
    memset(&director, 0, sizeof(director));
    g_theTitle = &director;
    MleIvPlatformData platform;
    director.m_platformData = &platform;
    MleKeyboardPolled keyboard;
    char buffer[8];
    keyboard.getInputString(buffer, sizeof(buffer), '\n', 10);
    _exit(0);
}
}

// Only one keyboard manager is allowed at a time.
TEST(KeyboardDebugTest, ASecondManagerAsserts)
{
    ChildResult r = runInChild(makeTwoManagers);
    EXPECT_FALSE(r.exited && r.code == 0);
}

// getInputString is not implemented: it asserts in a debug build.
TEST(KeyboardDebugTest, GetInputStringAsserts)
{
    ChildResult r = runInChild(getInputString);
    EXPECT_FALSE(r.exited && r.code == 0);
}
#else
// getInputString is not implemented: it gives FALSE.
TEST_F(KeyboardTest, GetInputStringGivesFalse)
{
    MleKeyboardPolled keyboard;
    char buffer[8];
    EXPECT_FALSE(keyboard.getInputString(buffer, sizeof(buffer), '\n', 10));
}
#endif /* MLE_DEBUG */
