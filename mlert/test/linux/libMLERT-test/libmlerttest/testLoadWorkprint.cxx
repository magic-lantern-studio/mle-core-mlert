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
#include <stdio.h>
#include <string.h>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleLoad.h"
#include "mle/MleGroup.h"
#include "mle/MleScene.h"
#include "mle/MleSet.h"
#include "mle/MleGroupClass.h"
#include "mle/MleSceneClass.h"
#include "mle/DwpInput.h"
#include "mle/DwpLoad.h"
#include "mle/DwpFinder.h"
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpActor.h"
#include "mle/MleDsoLoader.h"
#include "mle/MleActorClass.h"
#if defined(MLE_REHEARSAL)
#include "mle/player.h"
#endif

#include "fixtures.h"
#include "TestActor.h"
#include "TestRole.h"
#include "TestSet.h"

// The workprint loaders (mlLoadGroup, mlLoadScene, mlLoadBootScene, mlLoadSet)
// are given the workprint of title/workprint/WorkprintTest.dwp: scene1 has
// group1 (first, second, third, templated) and group2 (lone). The actors that
// have a RoleBinding bind TestRole to the set theSet; the actor second is
// attached under first (RoleAttachment); templated is an actor of the
// template TemplateActor.

namespace {

MleGroup *createGroup() { return new MleGroup; }
MleScene *createScene() { return new MleScene; }

const char *g_workprintFile = "WorkprintTest.dwp";
int g_errors = 0;
char g_errorNames[8][32];

MleDwpItem *readWorkprint()
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", MLERT_TITLE_DIR, g_workprintFile);
    MleDwpInput in;
    if (in.openFile(path) != 0)
        return NULL;
    return MleDwpItem::readAll(&in);
}

void loadError(MleDwpActor *wpActor)
{
    if (g_errors < 8)
    {
        strncpy(g_errorNames[g_errors], wpActor->getName(), 31);
        g_errorNames[g_errors][31] = 0;
    }
    g_errors++;
}

#if defined(MLE_REHEARSAL)
// The rehearsal player gives the loaders a workprint for each request: the
// loader deletes it when it has released the item.
MleDwpItem *giveWorkprint(const char *)
{
    return readWorkprint();
}
#endif

class LoadWorkprintTest : public DirectorTest
{
  protected:
    virtual void SetUp()
    {
        DirectorTest::SetUp();
        g_workprintFile = "WorkprintTest.dwp";
        g_errors = 0;
        // The classes of the workprint.
        TestActor::initClass();
        TestRole::initClass();
        TestSet::initClass();
        new MleGroupClass("MleGroup", createGroup, "");
        new MleSceneClass("MleScene", createScene, "");
        TestActor::resetLog();
        TestSet::resetLog();
        m_root = NULL;
        openWorkprint();
    }

    virtual void TearDown()
    {
        // The set that mlLoadSet made is not owned by anything.
        delete (MleSet *)MleSet::getInstanceRegistry()->find("theSet");
        MleSet::g_currentSet = NULL;
        MleScene::clearCurrentScene();
        mlSetLoadErrorCallback(NULL);
        closeWorkprint();
        DirectorTest::TearDown();
    }

    // Makes the loaders find the workprint file that g_workprintFile names.
    void openWorkprint()
    {
#if defined(MLE_REHEARSAL)
        mlInitPlayer();
        mlAddGetWorkprintGroup(giveWorkprint);
        mlAddGetWorkprintScene(giveWorkprint);
        mlAddGetWorkprintMediaRef(giveWorkprint);
        mlAddGetWorkprintSet(giveWorkprint);
#else
        // The title sets the workprint, and keeps it.
        m_root = readWorkprint();
        mlSetWorkprint(m_root);
#endif
    }

    void closeWorkprint()
    {
#if defined(MLE_REHEARSAL)
        mlClosePlayer();
#else
        mlSetWorkprint(NULL);
        delete m_root;
        m_root = NULL;
#endif
    }

    // Another workprint file.
    void useWorkprint(const char *file)
    {
        closeWorkprint();
        g_workprintFile = file;
        openWorkprint();
    }

    MleDwpItem *m_root;
};

const char *nameOf(MleGroup *group, int i) { return (*group)[i]->getName(); }

// The library of DsoActor is in MLERT_DSO_DIR (testMleDso.cxx).
char *g_dsoPath[] = { (char *)MLERT_DSO_DIR "/", NULL };

}

TEST_F(LoadWorkprintTest, AGroupLoadedByNameHasItsActorsInTheOrderOfTheWorkprint)
{
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    ASSERT_EQ(4, group->getSize());
    EXPECT_STREQ("first", nameOf(group, 0));
    EXPECT_STREQ("second", nameOf(group, 1));
    EXPECT_STREQ("third", nameOf(group, 2));
    EXPECT_STREQ("templated", nameOf(group, 3));
    EXPECT_STREQ("group1", group->getName());
    EXPECT_EQ(4, TestActor::s_live);
    delete group;
    EXPECT_EQ(0, TestActor::s_live);
    EXPECT_EQ(0, TestRole::s_live);
}

TEST_F(LoadWorkprintTest, TheActorsAreInTheInstanceRegistryByName)
{
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    EXPECT_EQ((void *)(*group)[0], MleActor::getInstanceRegistry()->find("first"));
    EXPECT_EQ((void *)group, MleGroup::getInstanceRegistry()->find("group1"));
    delete group;
    EXPECT_TRUE(MleActor::getInstanceRegistry()->find("first") == NULL);
    EXPECT_TRUE(MleGroup::getInstanceRegistry()->find("group1") == NULL);
}

TEST_F(LoadWorkprintTest, TheActorsHaveTheirPropertiesAndThoseOfTheirTemplate)
{
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    TestActor *first = (TestActor *)(*group)[0];
    EXPECT_EQ(3, first->cameraType);
    EXPECT_FLOAT_EQ(10.0f, first->position[0]);
    EXPECT_FLOAT_EQ(20.0f, first->position[1]);
    EXPECT_FLOAT_EQ(30.0f, first->position[2]);
    // Not set in the workprint: what the constructor gave.
    TestActor *second = (TestActor *)(*group)[1];
    EXPECT_EQ(4, second->cameraType);
    EXPECT_FLOAT_EQ(100.0f, second->position[0]);
    // The template is applied first, then the properties of the actor.
    TestActor *templated = (TestActor *)(*group)[3];
    EXPECT_EQ(77, templated->cameraType);
    EXPECT_FLOAT_EQ(6.0f, templated->position[0]);
    delete group;
}

TEST_F(LoadWorkprintTest, ARoleIsBoundToTheActorsThatHaveABinding)
{
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    EXPECT_TRUE((*group)[0]->getRole() != NULL);
    EXPECT_TRUE((*group)[1]->getRole() != NULL);
    EXPECT_TRUE((*group)[2]->getRole() == NULL);
    EXPECT_TRUE((*group)[3]->getRole() == NULL);
    EXPECT_EQ(2, TestRole::s_live);
    delete group;
    EXPECT_EQ(0, TestRole::s_live);
}

TEST_F(LoadWorkprintTest, TheSetOfTheBindingIsLoadedOnceWithItsProperties)
{
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    EXPECT_EQ(1, TestSet::s_live);
    EXPECT_EQ(1, TestSet::s_initCount);
    TestSet *set = (TestSet *)MleSet::getInstanceRegistry()->find("theSet");
    ASSERT_TRUE(set != NULL);
    EXPECT_FLOAT_EQ(1.0f, set->setPosition[0]);
    EXPECT_FLOAT_EQ(2.0f, set->setPosition[1]);
    EXPECT_FLOAT_EQ(640.0f, set->setSize[0]);
    // The role of the actor is given the set while the group is loaded.
    EXPECT_EQ((MleSet *)set, (*group)[0]->getRole()->m_set);
    EXPECT_EQ((MleSet *)set, (*group)[1]->getRole()->m_set);
    delete group;
}

TEST_F(LoadWorkprintTest, InitIsCalledOnTheActorsInOrderWithTheirSets)
{
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    ASSERT_EQ(4, TestActor::s_initCount);
    EXPECT_STREQ("first", TestActor::s_initNames[0]);
    EXPECT_STREQ("second", TestActor::s_initNames[1]);
    EXPECT_STREQ("third", TestActor::s_initNames[2]);
    EXPECT_STREQ("templated", TestActor::s_initNames[3]);
    MleSet *set = (MleSet *)MleSet::getInstanceRegistry()->find("theSet");
    EXPECT_EQ(set, TestActor::s_initSets[0]);
    EXPECT_EQ(set, TestActor::s_initSets[1]);
    // An actor with no role binding has no set: not the one of the actor before.
    EXPECT_TRUE(TestActor::s_initSets[2] == NULL);
    EXPECT_TRUE(TestActor::s_initSets[3] == NULL);
    // The current set is not left set after the group is loaded.
    EXPECT_TRUE(MleSet::g_currentSet == NULL);
    delete group;
}

// first is the parent of second (RoleAttachment): the set attaches second
// under first, and what is left, first, to the set itself.
TEST_F(LoadWorkprintTest, ARoleAttachmentMakesTheChildARoleOfTheParent)
{
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    MleRole *first = (*group)[0]->getRole();
    MleRole *second = (*group)[1]->getRole();
    ASSERT_EQ(2, TestSet::s_attachCount);
    EXPECT_EQ(first, TestSet::s_parents[0]);
    EXPECT_EQ(second, TestSet::s_children[0]);
    EXPECT_TRUE(TestSet::s_parents[1] == NULL);
    EXPECT_EQ(first, TestSet::s_children[1]);
    delete group;
}

TEST_F(LoadWorkprintTest, AGroupLoadedFromItsWorkprintItemIsTheSameGroup)
{
    MleDwpItem *root = readWorkprint();
    ASSERT_TRUE(root != NULL);
    MleDwpFinder finder(MleDwpGroup::typeId, "group2", 0);
    MleDwpGroup *wpGroup = (MleDwpGroup *)finder.find(root);
    ASSERT_TRUE(wpGroup != NULL);
    MleGroup *group = mlLoadGroup(wpGroup);
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    ASSERT_EQ(1, group->getSize());
    EXPECT_STREQ("lone", nameOf(group, 0));
    delete group;
    delete root;
}

TEST_F(LoadWorkprintTest, AGroupThatIsNotInTheWorkprintIsNotLoaded)
{
    MleGroup *group = mlLoadGroup("noSuchGroup");
    fflush(stdout);
    EXPECT_TRUE(group == NULL);
    MleDwpGroup *none = NULL;
    EXPECT_TRUE(mlLoadGroup(none) == NULL);
    EXPECT_EQ(0, TestActor::s_live);
}

TEST_F(LoadWorkprintTest, ASceneHasItsGroupsAndIsTheCurrentScene)
{
    MleScene *scene = mlLoadScene("scene1");
    fflush(stdout);
    ASSERT_TRUE(scene != NULL);
    EXPECT_EQ(scene, MleScene::getCurrentScene());
    ASSERT_EQ(2, scene->getSize());
    EXPECT_EQ(4, (*scene)[0]->getSize());
    EXPECT_EQ(1, (*scene)[1]->getSize());
    EXPECT_EQ(5, TestActor::s_live);
    EXPECT_EQ(3, TestRole::s_live);
    // The set is shared by the groups, and made once.
    EXPECT_EQ(1, TestSet::s_live);
    MleScene::deleteCurrentScene();
    EXPECT_EQ(0, TestActor::s_live);
    EXPECT_EQ(0, TestRole::s_live);
}

TEST_F(LoadWorkprintTest, ASceneThatIsNotInTheWorkprintIsNotLoaded)
{
    MleScene *scene = mlLoadScene("noSuchScene");
    fflush(stdout);
    EXPECT_TRUE(scene == NULL);
    MleDwpScene *none = NULL;
    EXPECT_TRUE(mlLoadScene(none) == NULL);
}

TEST_F(LoadWorkprintTest, TheBootSceneIsTheFirstSceneOfTheWorkprint)
{
    MleDwpItem *root = readWorkprint();
    ASSERT_TRUE(root != NULL);
    MleScene *scene = mlLoadBootScene(root);
    fflush(stdout);
    ASSERT_TRUE(scene != NULL);
    EXPECT_STREQ("scene1", scene->getName());
    EXPECT_EQ(2, scene->getSize());
    delete scene;
    delete root;
}

TEST_F(LoadWorkprintTest, LoadingAndDeletingAgainAndAgainGivesBackWhatWasMade)
{
    for (int i = 0; i < 3; i++)
        delete mlLoadScene("scene1");
    fflush(stdout);
    size_t before = heapBytesInUse();
    for (int i = 0; i < 200; i++)
        delete mlLoadScene("scene1");
    fflush(stdout);
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

/*** Errors ***/

TEST_F(LoadWorkprintTest, ActorThatCannotBeMadeIsReportedAndSkipped)
{
    useWorkprint("WorkprintMissing.dwp");
    mlSetLoadErrorCallback(loadError);
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    // The callback is told of the actor that could not be made, and the
    // actors before and after it are loaded.
    ASSERT_EQ(1, g_errors);
    EXPECT_STREQ("missing", g_errorNames[0]);
    ASSERT_EQ(2, group->getSize());
    EXPECT_STREQ("before", nameOf(group, 0));
    EXPECT_STREQ("after", nameOf(group, 1));
    delete group;
}

TEST_F(LoadWorkprintTest, ActorThatCannotBeMadeIsSkippedWithNoCallback)
{
    useWorkprint("WorkprintMissing.dwp");
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    EXPECT_EQ(2, group->getSize());
    delete group;
}

TEST_F(LoadWorkprintTest, ASceneOfAClassThatIsNotThereIsNotLoaded)
{
    useWorkprint("WorkprintMissing.dwp");
    MleScene *scene = mlLoadScene("scene2");
    fflush(stdout);
    EXPECT_TRUE(scene == NULL);
}

TEST_F(LoadWorkprintTest, AGroupOfAClassThatIsNotThereIsNotLoaded)
{
    useWorkprint("WorkprintMissing.dwp");
    MleGroup *group = mlLoadGroup("group3");
    fflush(stdout);
    EXPECT_TRUE(group == NULL);
}

// The group of the scene cannot be made: the scene has no group.
TEST_F(LoadWorkprintTest, ASceneWhoseGroupCannotBeMadeHasNoGroups)
{
    useWorkprint("WorkprintMissing.dwp");
    MleScene *scene = mlLoadScene("scene3");
    fflush(stdout);
    ASSERT_TRUE(scene != NULL);
    EXPECT_EQ(0, scene->getSize());
    delete scene;
}

// The workprint reader keeps an item that it could not read all of:
// title/workprint/WorkprintDamaged.dwp has a property of a datatype that is
// not known, a role binding with no set, an actor with no name, an actor with
// no class and an attachment with no child. The loader skips what it cannot
// load, and loads the rest.
TEST_F(LoadWorkprintTest, TheItemsOfADamagedWorkprintThatAreWholeAreLoaded)
{
    useWorkprint("WorkprintDamaged.dwp");
    MleGroup *group = mlLoadGroup("group1");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    // The actors with no name and with no class are not made.
    ASSERT_EQ(2, group->getSize());
    EXPECT_STREQ("first", nameOf(group, 0));
    EXPECT_STREQ("last", nameOf(group, 1));
    // The property with no datatype is not set.
    EXPECT_EQ(0, ((TestActor *)(*group)[0])->getCameraTypeProperty());
    EXPECT_EQ(9, ((TestActor *)(*group)[1])->getCameraTypeProperty());
    // The binding with no set gives a role with no set.
    ASSERT_TRUE((*group)[0]->getRole() != NULL);
    EXPECT_TRUE((*group)[0]->getRole()->m_set == NULL);
    delete group;
    EXPECT_EQ(0, TestActor::s_live);
}

TEST_F(LoadWorkprintTest, ASetThatIsNotInTheWorkprintIsNotLoaded)
{
    MleSet *set = mlLoadSet("noSuchSet");
    fflush(stdout);
    EXPECT_TRUE(set == NULL);
}

// In the rehearsal player each request reads the workprint: one that does not
// have the set is released too.
TEST_F(LoadWorkprintTest, LoadingASetThatIsNotInTheWorkprintKeepsNothing)
{
    for (int i = 0; i < 3; i++)
        EXPECT_TRUE(mlLoadSet("noSuchSet") == NULL);
    fflush(stdout);
    size_t before = heapBytesInUse();
    for (int i = 0; i < 100; i++)
        mlLoadSet("noSuchSet");
    fflush(stdout);
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

TEST_F(LoadWorkprintTest, ASetIsLoadedByName)
{
    MleSet *set = mlLoadSet("theSet");
    fflush(stdout);
    ASSERT_TRUE(set != NULL);
    EXPECT_EQ(1, TestSet::s_initCount);
    EXPECT_EQ((void *)set, MleSet::getInstanceRegistry()->find("theSet"));
}

/*** Classes in libraries (mlLoadDSO) ***/

// The loader of mlLoadDSO.
extern MleDSOLoader g_loader;

namespace {

class LoadWorkprintDsoTest : public LoadWorkprintTest
{
  protected:
    virtual void SetUp()
    {
        LoadWorkprintTest::SetUp();
        useWorkprint("WorkprintDso.dwp");
        g_loader.setSearchList(g_dsoPath);
    }

    virtual void TearDown()
    {
        g_loader.setSearchList(NULL);
        LoadWorkprintTest::TearDown();
    }
};

}

TEST_F(LoadWorkprintDsoTest, AnActorClassThatIsNotRegisteredIsLoadedFromItsLibrary)
{
    ASSERT_TRUE(MleActorClass::find("DsoActor") == NULL);
    MleGroup *group = mlLoadGroup("plain");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    ASSERT_EQ(1, group->getSize());
    EXPECT_STREQ("fromLibrary", nameOf(group, 0));
    EXPECT_STREQ("DsoActor", (*group)[0]->getTypeName());
    EXPECT_TRUE(MleActorClass::find("DsoActor") != NULL);
    delete group;
}

// The class to load is the one of the template (DsoActor), not the name of
// the template.
TEST_F(LoadWorkprintDsoTest, TheClassOfAnActorTemplateIsLoadedFromItsLibrary)
{
    ASSERT_TRUE(MleActorClass::find("DsoActor") == NULL);
    MleGroup *group = mlLoadGroup("templated");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    ASSERT_EQ(1, group->getSize());
    EXPECT_STREQ("fromTemplate", nameOf(group, 0));
    EXPECT_STREQ("DsoActor", (*group)[0]->getTypeName());
    delete group;
}

TEST_F(LoadWorkprintDsoTest, AnActorClassNotOnTheSearchPathIsNotLoaded)
{
    g_loader.setSearchList(NULL);
    MleGroup *group = mlLoadGroup("plain");
    fflush(stdout);
    ASSERT_TRUE(group != NULL);
    EXPECT_EQ(0, group->getSize());
    delete group;
}
