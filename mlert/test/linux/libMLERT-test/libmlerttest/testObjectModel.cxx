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
#include <new>
#include <string.h>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleActor.h"
#include "mle/MleRole.h"
#include "mle/MleSet.h"
#include "mle/MleStage.h"
#include "mle/MleGroup.h"
#include "mle/MleScene.h"
#include "mle/MlePtrContainer.h"

#include "fixtures.h"

namespace {

// Actors and roles that are counted, to see what a delete deletes.
class CountedActor : public MleActor
{
  public:
    static int s_live;
    CountedActor() { s_live++; }
    virtual ~CountedActor() { s_live--; }
};
int CountedActor::s_live = 0;

class CountedRole : public MleRole
{
  public:
    static int s_live;
    CountedRole(MleActor *actor) : MleRole(actor) { s_live++; }
    virtual ~CountedRole() { s_live--; }
};
int CountedRole::s_live = 0;

class ObjectModelTest : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
        CountedActor::s_live = 0;
        CountedRole::s_live = 0;
        MleSet::g_currentSet = NULL;
        MleScene::clearCurrentScene();
        MleScene::clearGlobalScene();
    }
    virtual void TearDown()
    {
        MleSet::g_currentSet = NULL;
        MleScene::clearCurrentScene();
        MleScene::clearGlobalScene();
    }
};

}

/*** Actor and Role ***/

TEST_F(ObjectModelTest, AnActorHasNoRoleAtFirst)
{
    MleActor *actor = new MleActor;
    EXPECT_TRUE(actor->getRole() == NULL);
    delete actor;
}

TEST_F(ObjectModelTest, ARoleAttachesItselfToItsActor)
{
    MleActor *actor = new MleActor;
    MleRole *role = new MleRole(actor);
    EXPECT_EQ(role, actor->getRole());
    EXPECT_EQ(actor, role->getActor());
    delete actor;
}

TEST_F(ObjectModelTest, DeletingTheRoleDetachesItFromTheActor)
{
    MleActor *actor = new MleActor;
    MleRole *role = new MleRole(actor);
    delete role;
    EXPECT_TRUE(actor->getRole() == NULL);
    delete actor;
}

TEST_F(ObjectModelTest, DeletingTheActorDeletesItsRole)
{
    CountedActor *actor = new CountedActor;
    new CountedRole(actor);
    EXPECT_EQ(1, CountedActor::s_live);
    EXPECT_EQ(1, CountedRole::s_live);
    delete actor;
    EXPECT_EQ(0, CountedActor::s_live);
    EXPECT_EQ(0, CountedRole::s_live);
}

// After its role was deleted an actor takes another.
TEST_F(ObjectModelTest, AnActorCanTakeAnotherRoleAfterTheFirstWasDeleted)
{
    MleActor *actor = new MleActor;
    delete new MleRole(actor);
    MleRole *second = new MleRole(actor);
    EXPECT_EQ(second, actor->getRole());
    delete actor;
}

TEST_F(ObjectModelTest, ARoleTakesTheCurrentSet)
{
    MleSet *set = new MleSet;
    MleSet::g_currentSet = set;
    MleActor *actor = new MleActor;
    MleRole *role = new MleRole(actor);
    EXPECT_EQ(set, role->m_set);
    delete actor;
    MleSet::g_currentSet = NULL;
    actor = new MleActor;
    role = new MleRole(actor);
    EXPECT_TRUE(role->m_set == NULL);
    delete actor;
    delete set;
}

TEST_F(ObjectModelTest, TheBaseRoleAndActorAndSetDoNothingWhenTheyAreCalled)
{
    MleActor *actor = new MleActor;
    MleRole *role = new MleRole(actor);
    MleSet *set = new MleSet;
    actor->init();
    role->init();
    set->init();
    role->addChild(NULL);
    role->setAttribute("name", NULL);
    EXPECT_TRUE(role->getAttribute("name") == NULL);
    set->attach(role, NULL);
    delete actor;
    delete set;
}

/*** Group ***/

TEST_F(ObjectModelTest, AGroupDeletesTheActorsInIt)
{
    MleGroup *group = new MleGroup;
    for (int i = 0; i < 3; i++)
        group->add(new CountedActor);
    EXPECT_EQ(3, CountedActor::s_live);
    delete group;
    EXPECT_EQ(0, CountedActor::s_live);
}

TEST_F(ObjectModelTest, AnActorThatWasClearedFromAGroupIsNotDeletedWithIt)
{
    MleGroup *group = new MleGroup;
    CountedActor *kept = new CountedActor;
    group->add(new CountedActor);
    group->add(kept);
    group->clear(1);
    delete group;
    EXPECT_EQ(1, CountedActor::s_live);
    delete kept;
}

TEST_F(ObjectModelTest, AGroupThatStartsWithNoRoomTakesActors)
{
    MleGroup *group = new MleGroup(0);
    for (int i = 0; i < 20; i++)
        group->add(new CountedActor);
    EXPECT_EQ(20, group->getSize());
    delete group;
    EXPECT_EQ(0, CountedActor::s_live);
}

TEST_F(ObjectModelTest, AnEmptyGroupCanBeDeleted)
{
    delete new MleGroup;
    SUCCEED();
}

TEST_F(ObjectModelTest, ARoleOfAnActorInAGroupIsDeletedWithTheGroup)
{
    MleGroup *group = new MleGroup;
    CountedActor *actor = new CountedActor;
    new CountedRole(actor);
    group->add(actor);
    delete group;
    EXPECT_EQ(0, CountedActor::s_live);
    EXPECT_EQ(0, CountedRole::s_live);
}

/*** Scene ***/

TEST_F(ObjectModelTest, ASceneDeletesItsGroupsAndTheirActors)
{
    MleScene *scene = new MleScene;
    for (int g = 0; g < 2; g++)
    {
        MleGroup *group = new MleGroup;
        for (int i = 0; i < 3; i++)
            group->add(new CountedActor);
        scene->add(group);
    }
    EXPECT_EQ(6, CountedActor::s_live);
    delete scene;
    EXPECT_EQ(0, CountedActor::s_live);
}

TEST_F(ObjectModelTest, TheCurrentSceneIsSetAndCleared)
{
    EXPECT_TRUE(MleScene::getCurrentScene() == NULL);
    MleScene *scene = new MleScene;
    scene->setCurrentScene();
    EXPECT_EQ(scene, MleScene::getCurrentScene());
    MleScene::clearCurrentScene();
    EXPECT_TRUE(MleScene::getCurrentScene() == NULL);
    delete scene;
}

TEST_F(ObjectModelTest, DeletingTheCurrentSceneClearsIt)
{
    MleScene *scene = new MleScene;
    scene->setCurrentScene();
    delete scene;
    EXPECT_TRUE(MleScene::getCurrentScene() == NULL);
}

TEST_F(ObjectModelTest, DeletingAnotherSceneLeavesTheCurrentOne)
{
    MleScene *current = new MleScene;
    MleScene *other = new MleScene;
    current->setCurrentScene();
    delete other;
    EXPECT_EQ(current, MleScene::getCurrentScene());
    delete current;
}

TEST_F(ObjectModelTest, DeleteCurrentSceneDeletesIt)
{
    MleScene *scene = new MleScene;
    scene->add(new MleGroup);
    scene->setCurrentScene();
    MleScene::deleteCurrentScene();
    EXPECT_TRUE(MleScene::getCurrentScene() == NULL);
    // With no current scene there is nothing to delete.
    MleScene::deleteCurrentScene();
    SUCCEED();
}

TEST_F(ObjectModelTest, ChangeCurrentSceneDeletesTheOldSceneAndSetsTheNew)
{
    MleScene *first = new MleScene;
    CountedActor *actor = new CountedActor;
    MleGroup *group = new MleGroup;
    group->add(actor);
    first->add(group);
    first->setCurrentScene();
    MleScene *second = new MleScene;
    EXPECT_EQ(second, first->changeCurrentScene(second));
    EXPECT_EQ(second, MleScene::getCurrentScene());
    EXPECT_EQ(0, CountedActor::s_live);
    delete second;
}

TEST_F(ObjectModelTest, ChangeCurrentSceneWithNoOldSceneSetsTheNew)
{
    MleScene *scene = new MleScene;
    EXPECT_EQ(scene, scene->changeCurrentScene(scene));
    EXPECT_EQ(scene, MleScene::getCurrentScene());
    delete scene;
}

namespace {
void changeToTheCurrentScene()
{
    MleScene *scene = new MleScene;
    scene->setCurrentScene();
    MleScene *result = scene->changeCurrentScene(scene);
    // The scene is still there: it is the current scene and what is returned.
    if (result != scene || MleScene::getCurrentScene() != scene)
        _exit(1);
    scene->add(new MleGroup);
    delete scene;
}
}

// The new scene is the old one: it must not be deleted.
TEST_F(ObjectModelTest, ChangeCurrentSceneToTheCurrentSceneKeepsIt)
{
    ChildResult r = runInChild(changeToTheCurrentScene);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

TEST_F(ObjectModelTest, TheGlobalSceneIsSetAndCleared)
{
    EXPECT_TRUE(MleScene::getGlobalScene() == NULL);
    MleScene *scene = new MleScene;
    scene->setGlobalScene();
    EXPECT_EQ(scene, MleScene::getGlobalScene());
    MleScene::clearGlobalScene();
    EXPECT_TRUE(MleScene::getGlobalScene() == NULL);
    delete scene;
}

/*** Set ***/

TEST_F(ObjectModelTest, ASetCanBeMadeAndDeleted)
{
    MleSet *set = new MleSet;
    EXPECT_TRUE(set != NULL);
    delete set;
}

TEST_F(ObjectModelTest, TheBaseSetDetachesNothing)
{
    MleSet *set = new MleSet;
    MleActor *actor = new MleActor;
    MleRole *role = new MleRole(actor);
    set->detach(role);
    set->detach(NULL);
    delete actor;
    delete set;
}

/*** Interfaces (only headers) ***/

namespace {

// An interface of a set, and a set that implements it: another part reaches
// the set only through the interface, with no library of its own.
class TestSetInterface : public MleSet
{
    MLE_SET_INTERFACE_HEADER(TestSetInterface, MleSet);
  public:
    virtual int answer(void) = 0;
};

class TestInterfaceSet : public TestSetInterface
{
    MLE_SET_HEADER(TestInterfaceSet);
  public:
    virtual int answer(void) { return 42; }
};

class TestRoleInterface : public MleRole
{
    MLE_ROLE_INTERFACE_HEADER(TestRoleInterface, MleRole);
  public:
    TestRoleInterface(MleActor *actor) : MleRole(actor) {}
    virtual int answer(void) = 0;
};

class TestInterfaceRole : public TestRoleInterface
{
    MLE_ROLE_HEADER(TestInterfaceRole);
  public:
    TestInterfaceRole(MleActor *actor) : TestRoleInterface(actor) {}
    virtual int answer(void) { return 7; }
};

}

MLE_SET_SOURCE(TestInterfaceSet, TestSetInterface);
MLE_ROLE_SOURCE(TestInterfaceRole, TestRoleInterface);

TEST_F(ObjectModelTest, ASetIsReachedThroughItsInterface)
{
    MleSet *set = new TestInterfaceSet;
    EXPECT_EQ(42, TestSetInterface::cast(set)->answer());
    // A set knows its classes in every flavor (a role only in workprint).
    EXPECT_TRUE(set->isa("TestInterfaceSet"));
    EXPECT_TRUE(set->isa("TestSetInterface"));
    EXPECT_TRUE(set->isa("MleSet"));
    EXPECT_FALSE(set->isa("TestRoleInterface"));
    delete set;
}

TEST_F(ObjectModelTest, ARoleIsReachedThroughItsInterface)
{
    MleActor *actor = new MleActor;
    MleRole *role = new TestInterfaceRole(actor);
    EXPECT_EQ(7, TestRoleInterface::cast(role)->answer());
#if defined(MLE_DIGITAL_WORKPRINT)
    EXPECT_TRUE(role->isa("TestRoleInterface"));
    EXPECT_TRUE(role->isa("MleRole"));
    EXPECT_FALSE(role->isa("TestSetInterface"));
#endif
    delete actor;
}

/*** Stage ***/

namespace {

// Gives a test the members that are protected.
class ProbeStage : public MleStage
{
  public:
    ProbeStage() {}
    virtual ~ProbeStage() {}
#if defined(MLE_REHEARSAL)
    bool callbacksAreNull() const
    {
        return pickCB == NULL && unpickCB == NULL && openCB == NULL &&
               launchCB == NULL && startManipCB == NULL && manipCB == NULL &&
               finishManipCB == NULL && rightMouseCB == NULL;
    }
    bool clientDataIsNull() const
    {
        return m_pickClientData == NULL && m_unpickClientData == NULL &&
               m_openClientData == NULL && m_launchClientData == NULL &&
               m_startManipClientData == NULL && m_manipClientData == NULL &&
               m_finishManipClientData == NULL && m_rightMouseClientData == NULL;
    }
#endif
#if defined(MLE_DIGITAL_WORKPRINT)
    bool classIsNull() const { return m_stageClass == NULL; }
#endif
};

}

TEST_F(ObjectModelTest, TheStageIsTheStageThatWasMade)
{
    MleStage::g_theStage = NULL;
    MleStage *stage = new MleStage;
    EXPECT_EQ(stage, MleStage::g_theStage);
    delete stage;
    // The stage that was deleted is not the stage any more.
    EXPECT_TRUE(MleStage::g_theStage == NULL);
}

TEST_F(ObjectModelTest, TheBaseStageAddsAndRemovesNoSet)
{
    MleStage::g_theStage = NULL;
    MleStage *stage = new MleStage;
    MleSet *set = new MleSet;
    EXPECT_TRUE(stage->addSet(NULL, set) == NULL);
    stage->removeSet(set);
    stage->removeSet(NULL);
    delete set;
    delete stage;
}

namespace {

class TestStageInterface : public MleStage
{
    MLE_STAGE_INTERFACE_HEADER(TestStageInterface, MleStage);
  public:
    virtual int answer(void) = 0;
};

class TestInterfaceStage : public TestStageInterface
{
    MLE_STAGE_HEADER(TestInterfaceStage);
  public:
    virtual int answer(void) { return 3; }
};

}

MLE_STAGE_SOURCE(TestInterfaceStage, TestStageInterface);

TEST_F(ObjectModelTest, AStageIsReachedThroughItsInterface)
{
    MleStage::g_theStage = NULL;
    MleStage *stage = new TestInterfaceStage;
    EXPECT_EQ(3, TestStageInterface::cast(MleStage::g_theStage)->answer());
#if defined(MLE_DIGITAL_WORKPRINT)
    EXPECT_TRUE(stage->isa("TestInterfaceStage"));
    EXPECT_TRUE(stage->isa("TestStageInterface"));
    EXPECT_TRUE(stage->isa("MleStage"));
#endif
    delete stage;
}

TEST_F(ObjectModelTest, AStageCanBeMadeAfterTheFirstWasDeleted)
{
    MleStage::g_theStage = NULL;
    delete new MleStage;
    MleStage *second = new MleStage;
    EXPECT_EQ(second, MleStage::g_theStage);
    delete second;
}

// A stage is made in memory that holds something else: its members must not
// keep what was there.
TEST_F(ObjectModelTest, AStageStartsWithItsMembersSet)
{
    MleStage::g_theStage = NULL;
    alignas(ProbeStage) char storage[sizeof(ProbeStage)];
    memset(storage, 0xAA, sizeof(storage));
    ProbeStage *stage = ::new (storage) ProbeStage;
#if defined(MLE_REHEARSAL)
    EXPECT_TRUE(stage->callbacksAreNull());
    EXPECT_TRUE(stage->clientDataIsNull());
#endif
#if defined(MLE_DIGITAL_WORKPRINT)
    EXPECT_TRUE(stage->classIsNull());
    EXPECT_TRUE(stage->getName() == NULL);
#endif
    stage->~ProbeStage();
    EXPECT_TRUE(MleStage::g_theStage == NULL);
}

#if defined(MLE_DIGITAL_WORKPRINT)
TEST_F(ObjectModelTest, AStageHasANameThatCanBeChanged)
{
    MleStage::g_theStage = NULL;
    MleStage *stage = new MleStage;
    EXPECT_TRUE(stage->getName() == NULL);
    stage->setName((char *)"first");
    EXPECT_STREQ("first", stage->getName());
    stage->setName((char *)"second");
    EXPECT_STREQ("second", stage->getName());
    // The name that is the stage's own.
    stage->setName(stage->getName());
    EXPECT_STREQ("second", stage->getName());
    delete stage;
}
#endif

/*** Names of instances (workprint) ***/

#if defined(MLE_DIGITAL_WORKPRINT)

TEST_F(ObjectModelTest, AnActorIsInTheRegistryByItsNameUntilItIsDeleted)
{
    MleActor *actor = new MleActor;
    actor->registerInstance("om_actor_1");
    EXPECT_STREQ("om_actor_1", actor->getName());
    EXPECT_EQ((void *)actor, MleActor::getInstanceRegistry()->find("om_actor_1"));
    delete actor;
    EXPECT_TRUE(MleActor::getInstanceRegistry()->find("om_actor_1") == NULL);
}

TEST_F(ObjectModelTest, SetNameMovesAnActorInTheRegistry)
{
    MleActor *actor = new MleActor;
    actor->registerInstance("om_actor_2");
    actor->setName((char *)"om_actor_3");
    EXPECT_TRUE(MleActor::getInstanceRegistry()->find("om_actor_2") == NULL);
    EXPECT_EQ((void *)actor, MleActor::getInstanceRegistry()->find("om_actor_3"));
    EXPECT_STREQ("om_actor_3", actor->getName());
    delete actor;
}

// The new name is the name that the actor has: it is freed before it is read.
TEST_F(ObjectModelTest, SetNameWithTheNameOfTheActorKeepsTheName)
{
    MleActor *actor = new MleActor;
    actor->registerInstance("om_actor_4");
    actor->setName(actor->getName());
    EXPECT_STREQ("om_actor_4", actor->getName());
    EXPECT_EQ((void *)actor, MleActor::getInstanceRegistry()->find("om_actor_4"));
    delete actor;
}

TEST_F(ObjectModelTest, SetNameOfAnActorThatHasNoName)
{
    MleActor *actor = new MleActor;
    actor->setName((char *)"om_actor_5");
    EXPECT_EQ((void *)actor, MleActor::getInstanceRegistry()->find("om_actor_5"));
    delete actor;
}

TEST_F(ObjectModelTest, ASetIsInTheRegistryByItsNameUntilItIsDeleted)
{
    MleSet *set = new MleSet;
    set->registerInstance("om_set_1");
    EXPECT_EQ((void *)set, MleSet::getInstanceRegistry()->find("om_set_1"));
    set->setName((char *)"om_set_2");
    EXPECT_TRUE(MleSet::getInstanceRegistry()->find("om_set_1") == NULL);
    EXPECT_EQ((void *)set, MleSet::getInstanceRegistry()->find("om_set_2"));
    set->setName(set->getName());
    EXPECT_STREQ("om_set_2", set->getName());
    delete set;
    EXPECT_TRUE(MleSet::getInstanceRegistry()->find("om_set_2") == NULL);
}

TEST_F(ObjectModelTest, AGroupAndASceneAreInTheirRegistriesUntilTheyAreDeleted)
{
    MleGroup *group = new MleGroup;
    MleScene *scene = new MleScene;
    group->registerInstance("om_group_1");
    scene->registerInstance("om_scene_1");
    EXPECT_EQ((void *)group, MleGroup::getInstanceRegistry()->find("om_group_1"));
    EXPECT_EQ((void *)scene, MleScene::getInstanceRegistry()->find("om_scene_1"));
    delete group;
    delete scene;
    EXPECT_TRUE(MleGroup::getInstanceRegistry()->find("om_group_1") == NULL);
    EXPECT_TRUE(MleScene::getInstanceRegistry()->find("om_scene_1") == NULL);
}

namespace {
class NamedContainer : public MlePtrContainer<int *>
{
  public:
    virtual void init(void) {}
};
}

// The container has a name that its constructors do not set.
TEST_F(ObjectModelTest, AContainerHasNoNameAtFirstAndKeepsTheOneItIsGiven)
{
    alignas(NamedContainer) char storage[sizeof(NamedContainer)];
    memset(storage, 0xAA, sizeof(storage));
    NamedContainer *container = ::new (storage) NamedContainer;
    EXPECT_TRUE(container->getName() == NULL);
    container->setName((char *)"first");
    EXPECT_STREQ("first", container->getName());
    container->setName((char *)"second");
    EXPECT_STREQ("second", container->getName());
    container->setName(NULL);
    EXPECT_TRUE(container->getName() == NULL);
    container->setName((char *)"third");
    container->~NamedContainer();
}

#endif /* MLE_DIGITAL_WORKPRINT */
