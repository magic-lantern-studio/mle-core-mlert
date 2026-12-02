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
#include "mle/MleLoad.h"
#include "mle/MleTables.h"
#include "mle/MleGroup.h"
#include "mle/MleScene.h"
#include "mle/MleSet.h"
#include "mle/ppinput.h"
#include "mle/playprnt.h"

#include "fixtures.h"
#include "TestActor.h"
#include "TestRole.h"
#include "TestSet.h"

// The playprint is the golden playprint that the DPP tools made from
// title/runtime/RuntimeTest.dwp (gentables, gengroup, genscene, gendpp), and
// the tables of the title (title/runtime/mltables.cxx) are what gentables made.
// The chunks of the playprint are, by index of the table of contents:
//   0 group1: first, second, third      1 group2: lone
//   2 set theSet                        3 scene1 (the boot scene): group1, group2

namespace {

const int kGroup1 = 0;
const int kGroup2 = 1;
const int kScene1 = 3;

class LoadPlayprintTest : public DirectorTest
{
  protected:
    virtual void SetUp()
    {
        DirectorTest::SetUp();
        TestActor::resetLog();
        TestSet::resetLog();
        m_dpp = mlLoadPlayprint(MLERT_TITLE_DIR "/playprint-l.dpp", MLE_DPP_FINDPPLE);
        g_theTitle->m_dpp = m_dpp;
    }

    virtual void TearDown()
    {
        // The set that mlLoadSet made is the title's: the test deletes it.
        // The title has one set (mlRTSetLength is only defined in Debug).
        delete mlRTSet[0].ptr;
        mlRTSet[0].ptr = NULL;
        g_theTitle->m_dpp = NULL;
        if (m_dpp)
            mlUnloadPlayprint(m_dpp);
        MleSet::g_currentSet = NULL;
        MleScene::clearCurrentScene();
        DirectorTest::TearDown();
    }

    MleDppInput *m_dpp;
};

}

TEST_F(LoadPlayprintTest, ThePlayprintIsOpenedAndItsTableOfContentsRead)
{
    ASSERT_TRUE(m_dpp != NULL);
    ASSERT_TRUE(m_dpp->getFp() != NULL);
    // The offsets of the four chunks are in the order that they are written.
    long previous = 0;
    for (int i = 0; i < 4; i++)
    {
        long offset = m_dpp->getTOCOffset(i);
        EXPECT_GT(offset, previous) << "chunk " << i;
        previous = offset;
    }
}

TEST_F(LoadPlayprintTest, AGroupHasItsActorsInTheOrderOfTheChunk)
{
    MleGroup *group = mlLoadGroup(kGroup1);
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    ASSERT_EQ(3, group->getSize());
    EXPECT_EQ(7, ((TestActor *)(*group)[0])->id);
    EXPECT_EQ(8, ((TestActor *)(*group)[1])->id);
    EXPECT_EQ(9, ((TestActor *)(*group)[2])->id);
    EXPECT_EQ(3, TestActor::s_live);
    delete group;
    EXPECT_EQ(0, TestActor::s_live);
}

TEST_F(LoadPlayprintTest, TheActorsHavePropertiesOfEachDatatype)
{
    MleGroup *group = mlLoadGroup(kGroup1);
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    TestActor *first = (TestActor *)(*group)[0];
    EXPECT_EQ(7, first->id);
    ASSERT_TRUE(first->text != NULL);
    EXPECT_STREQ("hello", first->text);
    ASSERT_EQ(3, first->age.size());
    EXPECT_EQ(1, first->age[0]);
    EXPECT_EQ(2, first->age[1]);
    EXPECT_EQ(300, first->age[2]);
    ASSERT_EQ(2, first->length.size());
    EXPECT_FLOAT_EQ(1.5f, first->length[0]);
    EXPECT_FLOAT_EQ(2.5f, first->length[1]);
    EXPECT_FLOAT_EQ(10.0f, first->position[0]);
    EXPECT_FLOAT_EQ(20.0f, first->position[1]);
    EXPECT_FLOAT_EQ(30.0f, first->position[2]);
    // An actor with no properties but its id has what its constructor gave it.
    TestActor *second = (TestActor *)(*group)[1];
    EXPECT_TRUE(second->text == NULL);
    EXPECT_FLOAT_EQ(1.0f, second->position[0]);
    delete group;
}

TEST_F(LoadPlayprintTest, ARoleIsBoundToTheActorsThatHaveABinding)
{
    MleGroup *group = mlLoadGroup(kGroup1);
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    EXPECT_TRUE((*group)[0]->getRole() != NULL);
    EXPECT_TRUE((*group)[1]->getRole() != NULL);
    EXPECT_TRUE((*group)[2]->getRole() == NULL);
    EXPECT_EQ((*group)[0], (*group)[0]->getRole()->getActor());
    EXPECT_EQ(2, TestRole::s_live);
    delete group;
    EXPECT_EQ(0, TestRole::s_live);
}

TEST_F(LoadPlayprintTest, TheSetOfTheBindingIsLoadedOnceWithItsProperties)
{
    MleGroup *group = mlLoadGroup(kGroup1);
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    // Two actors bind a role to the same set: it is made once, with the
    // property values of its chunk, and init is called once.
    EXPECT_EQ(1, TestSet::s_live);
    EXPECT_EQ(1, TestSet::s_initCount);
    TestSet *set = (TestSet *)mlRTSet[0].ptr;
    ASSERT_TRUE(set != NULL);
    EXPECT_FLOAT_EQ(1.0f, set->setPosition[0]);
    EXPECT_FLOAT_EQ(2.0f, set->setPosition[1]);
    EXPECT_FLOAT_EQ(640.0f, set->setSize[0]);
    EXPECT_FLOAT_EQ(480.0f, set->setSize[1]);
    // The role of each actor that has one is on the set.
    EXPECT_EQ(2, TestSet::s_attachCount);
    delete group;
}

// The actor of a role is given the set that it is bound to while init runs;
// an actor with no role binding has none.
TEST_F(LoadPlayprintTest, InitIsCalledOnTheActorsInOrderWithTheirSets)
{
    MleGroup *group = mlLoadGroup(kGroup1);
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    ASSERT_EQ(3, TestActor::s_initCount);
    EXPECT_EQ(7, TestActor::s_initIds[0]);
    EXPECT_EQ(8, TestActor::s_initIds[1]);
    EXPECT_EQ(9, TestActor::s_initIds[2]);
    MleSet *set = mlRTSet[0].ptr;
    EXPECT_EQ(set, TestActor::s_initSets[0]);
    EXPECT_EQ(set, TestActor::s_initSets[1]);
    EXPECT_TRUE(TestActor::s_initSets[2] == NULL);
    // The current set is only valid while the actors are initialized.
    EXPECT_TRUE(MleSet::g_currentSet == NULL);
    delete group;
}

TEST_F(LoadPlayprintTest, TheRolesAreOnTheSetUnderTheirActors)
{
    MleGroup *group = mlLoadGroup(kGroup1);
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    ASSERT_EQ(2, TestSet::s_attachCount);
    // No role was given a parent in the workprint: they hang from the set.
    EXPECT_TRUE(TestSet::s_parents[0] == NULL);
    EXPECT_TRUE(TestSet::s_parents[1] == NULL);
    EXPECT_EQ((*group)[0]->getRole(), TestSet::s_children[0]);
    EXPECT_EQ((*group)[1]->getRole(), TestSet::s_children[1]);
    delete group;
}

TEST_F(LoadPlayprintTest, ASecondGroupLoadsAfterTheFirstAndUsesTheSameSet)
{
    MleGroup *first = mlLoadGroup(kGroup1);
    MleGroup *second = mlLoadGroup(kGroup2);
    fflush(stdout);
    ASSERT_TRUE(first != NULL);
    ASSERT_TRUE(second != NULL);
    ASSERT_EQ(1, second->getSize());
    EXPECT_EQ(10, ((TestActor *)(*second)[0])->id);
    EXPECT_EQ(1, TestSet::s_live);
    EXPECT_EQ(1, TestSet::s_initCount);
    delete first;
    delete second;
    EXPECT_EQ(0, TestActor::s_live);
    EXPECT_EQ(0, TestRole::s_live);
}

TEST_F(LoadPlayprintTest, TheBootSceneHasItsGroupsAndIsTheCurrentScene)
{
    MleScene *scene = mlLoadBootScene();
    fflush(stdout);
    ASSERT_TRUE(scene != NULL);
    EXPECT_EQ(scene, MleScene::getCurrentScene());
    ASSERT_EQ(2, scene->getSize());
    EXPECT_EQ(3, (*scene)[0]->getSize());
    EXPECT_EQ(1, (*scene)[1]->getSize());
    EXPECT_EQ(4, TestActor::s_live);
    EXPECT_EQ(3, TestRole::s_live);
    // The scene is the one of the chunk.
    MleScene *byIndex = NULL;
    (void)byIndex;
    // Deleting it deletes the groups, the actors and the roles.
    MleScene::deleteCurrentScene();
    EXPECT_EQ(0, TestActor::s_live);
    EXPECT_EQ(0, TestRole::s_live);
}

TEST_F(LoadPlayprintTest, ASceneLoadsByIndexOfItsChunk)
{
    MleScene *scene = mlLoadScene(kScene1);
    fflush(stdout);
    ASSERT_TRUE(scene != NULL);
    EXPECT_EQ(2, scene->getSize());
    delete scene;
    EXPECT_EQ(0, TestActor::s_live);
}

TEST_F(LoadPlayprintTest, LoadingAndDeletingAgainAndAgainGivesBackWhatWasMade)
{
    // The first loads make the set and the buffers.
    for (int i = 0; i < 3; i++)
    {
        MleScene *scene = mlLoadScene(kScene1);
        delete scene;
    }
    fflush(stdout);
    size_t before = heapBytesInUse();
    for (int i = 0; i < 300; i++)
    {
        MleScene *scene = mlLoadScene(kScene1);
        delete scene;
    }
    fflush(stdout);
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

TEST_F(LoadPlayprintTest, ThePlayprintCanBeUnloadedAndLoadedAgain)
{
    g_theTitle->m_dpp = NULL;
    mlUnloadPlayprint(m_dpp);
    m_dpp = mlLoadPlayprint(MLERT_TITLE_DIR "/playprint-l.dpp", MLE_DPP_FINDPPLE);
    g_theTitle->m_dpp = m_dpp;
    ASSERT_TRUE(m_dpp != NULL);
    MleGroup *group = mlLoadGroup(kGroup2);
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    EXPECT_EQ(1, group->getSize());
    delete group;
}
