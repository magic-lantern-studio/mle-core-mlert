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

// Tests that the test project itself works: the library links against the
// stand-in title and the director fixture makes the title elements.

#include "fixtures.h"

// Include Magic Lantern header files.
#include "mle/MleScheduler.h"

TEST(InfrastructureTest, TheLibraryLinks)
{
    // The scheduler and the event dispatcher are in libmlert.
    MleScheduler *scheduler = new MleScheduler();
    EXPECT_TRUE(scheduler != NULL);
    delete scheduler;
}

TEST_F(DirectorTest, TheFixtureMakesTheTitle)
{
    ASSERT_TRUE(g_theTitle != NULL);
    EXPECT_EQ(m_director, g_theTitle);
    EXPECT_TRUE(g_theTitle->m_theScheduler != NULL);
    EXPECT_TRUE(g_theTitle->m_theEventMgr != NULL);
    EXPECT_TRUE(g_theTitle->m_dpp == NULL);
}

TEST_F(DirectorTest, TheSchedulerHasTheSixPhases)
{
    EXPECT_TRUE(g_thePreRolePhase != NULL);
    EXPECT_TRUE(g_theActorPhase != NULL);
    EXPECT_TRUE(g_thePostActorPhase != NULL);
    EXPECT_TRUE(g_theRolePhase != NULL);
    EXPECT_TRUE(g_theSetPhase != NULL);
    EXPECT_TRUE(g_theStagePhase != NULL);
    // The phases are different.
    EXPECT_NE(g_thePreRolePhase, g_theActorPhase);
    EXPECT_NE(g_theActorPhase, g_theStagePhase);
}
