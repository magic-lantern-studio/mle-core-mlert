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
#include <algorithm>
#include <stdio.h>
#include <string>
#include <vector>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleActor.h"
#include "mle/MleRole.h"
#include "mle/MleSet.h"
#include "mle/MleStage.h"
#include "mle/MleScene.h"
#include "mle/MleGroup.h"
#include "mle/MleMediaRef.h"
#include "mle/MleActorClass.h"
#include "mle/MleRoleClass.h"
#include "mle/MleSetClass.h"
#include "mle/MleStageClass.h"
#include "mle/MleSceneClass.h"
#include "mle/MleGroupClass.h"
#include "mle/MleMediaRefClass.h"
#include "mle/DwpDatatype.h"

#include "fixtures.h"

// The classes that these tests register stay in the registries for the whole
// run (a class does not leave its registry), so each test uses names of its
// own.

namespace {

MleActor *createActor() { return new MleActor; }
MleSet *createSet() { return new MleSet; }
MleStage *createStage() { return new MleStage; }
MleScene *createScene() { return new MleScene; }
MleGroup *createGroup() { return new MleGroup; }
MleRole *createRole(MleActor *actor) { return new MleRole(actor); }
MleMediaRef *createMediaRef() { return new MleMediaRef; }

void noGet(MleObject *, const char *, unsigned char **) {}
void noSet(MleObject *, const char *, unsigned char *) {}

// The entries are not owned by the classes, so they are not leaked: they are
// in static storage.
MlePropertyEntry *makeEntry(const char *name)
{
    static MlePropertyEntry entries[16];
    static int next = 0;
    MlePropertyEntry *entry = &entries[next++];
    entry->name = name;
    entry->getProperty = noGet;
    entry->setProperty = noSet;
    return entry;
}

}

/*** Actor classes ***/

TEST(ClassRegistryTest, ARegisteredActorClassIsFoundByName)
{
    MleActorClass *cls = new MleActorClass("CR_Actor_Found", createActor, "");
    EXPECT_EQ(cls, MleActorClass::find("CR_Actor_Found"));
    EXPECT_STREQ("CR_Actor_Found", cls->getName());
}

TEST(ClassRegistryTest, AnActorClassThatIsNotRegisteredIsNotFound)
{
    EXPECT_TRUE(MleActorClass::find("CR_Actor_NoSuchClass") == NULL);
}

// A workprint item that could not be read all of has no type: no class is
// found for it.
TEST(ClassRegistryTest, NoClassIsFoundWithoutAName)
{
    EXPECT_TRUE(MleActorClass::find(NULL) == NULL);
    EXPECT_TRUE(MleRoleClass::find(NULL) == NULL);
    EXPECT_TRUE(MleSetClass::find(NULL) == NULL);
    EXPECT_TRUE(MleStageClass::find(NULL) == NULL);
    EXPECT_TRUE(MleSceneClass::find(NULL) == NULL);
    EXPECT_TRUE(MleGroupClass::find(NULL) == NULL);
    EXPECT_TRUE(MleMediaRefClass::find(NULL) == NULL);
}

TEST(ClassRegistryTest, AnActorClassMakesInstances)
{
    MleActorClass *cls = new MleActorClass("CR_Actor_Make", createActor, "");
    MleActor *actor = cls->createInstance();
    ASSERT_TRUE(actor != NULL);
    EXPECT_STREQ("MleActor", actor->getTypeName());
    delete actor;
}

TEST(ClassRegistryTest, AMemberIsAddedFoundAndRemoved)
{
    MleActorClass *cls = new MleActorClass("CR_Actor_Members", createActor, "");
    MlePropertyEntry *entry = makeEntry("count");
    EXPECT_TRUE(cls->findMember("count") == NULL);
    cls->addMember("count", "int", entry);
    const MleActorMember *member = cls->findMember("count");
    ASSERT_TRUE(member != NULL);
    EXPECT_EQ(entry, member->getEntry());
    ASSERT_TRUE(member->getType() != NULL);
    EXPECT_STREQ("int", member->getType()->getName());
    EXPECT_EQ(entry, cls->removeMember("count"));
    EXPECT_TRUE(cls->findMember("count") == NULL);
}

TEST(ClassRegistryTest, RemoveMemberOfAMemberThatIsNotThereGivesNull)
{
    MleActorClass *cls = new MleActorClass("CR_Actor_NoMember", createActor, "");
    EXPECT_TRUE(cls->removeMember("nothing") == NULL);
    EXPECT_TRUE(cls->removeMember(NULL) == NULL);
    EXPECT_TRUE(cls->findMember("nothing") == NULL);
}

TEST(ClassRegistryTest, AClassTakesCopiesOfTheMembersOfItsSuperclass)
{
    MleActorClass *base = new MleActorClass("CR_Actor_Base", createActor, "");
    MlePropertyEntry *e1 = makeEntry("a");
    MlePropertyEntry *e2 = makeEntry("b");
    base->addMember("a", "int", e1);
    MleActorClass *derived = new MleActorClass("CR_Actor_Derived", createActor, "CR_Actor_Base");
    // A member of the derived class, and one that the base gets later.
    derived->addMember("b", "int", e2);
    base->addMember("late", "int", e1);
    const MleActorMember *inherited = derived->findMember("a");
    ASSERT_TRUE(inherited != NULL);
    EXPECT_EQ(e1, inherited->getEntry());
    EXPECT_TRUE(inherited != base->findMember("a"));
    EXPECT_TRUE(derived->findMember("b") != NULL);
    EXPECT_TRUE(base->findMember("b") == NULL);
    EXPECT_TRUE(derived->findMember("late") == NULL);
}

TEST(ClassRegistryTest, AnActorClassNameThatIsInTheRegistryIsNotRegisteredAgain)
{
    MleActorClass *first = new MleActorClass("CR_Actor_Twice", createActor, "");
    MleActorClass *second = new MleActorClass("CR_Actor_Twice", createActor, "");
    EXPECT_EQ(first, MleActorClass::find("CR_Actor_Twice"));
    EXPECT_TRUE(second != first);
    // The second is not in the registry, so it is the caller's to delete.
    delete second;
    EXPECT_EQ(first, MleActorClass::find("CR_Actor_Twice"));
}

namespace {
void deleteARegisteredClass()
{
    MleActorClass *cls = new MleActorClass("CR_Actor_Unreg", createActor, "", "e", "c");
    if (MleActorClass::find("CR_Actor_Unreg") != cls)
        _exit(1);
    delete cls;
    if (MleActorClass::find("CR_Actor_Unreg") != NULL)
        _exit(2);
    // The name is free again.
    MleActorClass *again = new MleActorClass("CR_Actor_Unreg", createActor, "");
    if (MleActorClass::find("CR_Actor_Unreg") != again)
        _exit(3);
    // Another class stays in the registry; both are deleted at exit once.
    new MleActorClass("CR_Actor_Stays", createActor, "");
}
}

// A class that is deleted leaves the registry, so the registry does not
// delete it again when the process ends.
TEST(ClassRegistryTest, ARegisteredClassThatIsDeletedLeavesTheRegistry)
{
    ChildResult r = runInChild(deleteARegisteredClass);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

// The process of this test ends with the registry deleting its classes (each
// test is a process): a class that was deleted must not be deleted again.
TEST(ClassRegistryTest, ADeletedClassIsNotDeletedAgainWhenTheProcessEnds)
{
    delete new MleActorClass("CR_Actor_ExitDeleted", createActor, "", "e", "c");
    new MleActorClass("CR_Actor_ExitStays", createActor, "");
    EXPECT_TRUE(MleActorClass::find("CR_Actor_ExitDeleted") == NULL);
}

TEST(ClassRegistryTest, TheEditorNamesAreKept)
{
    MleActorClass *plain = new MleActorClass("CR_Actor_Plain", createActor, "");
    EXPECT_TRUE(plain->getEditorName() == NULL);
    EXPECT_TRUE(plain->getContentEditorName() == NULL);
    MleActorClass *edited = new MleActorClass("CR_Actor_Edited", createActor, "", "editor", "content");
    EXPECT_STREQ("editor", edited->getEditorName());
    EXPECT_STREQ("content", edited->getContentEditorName());
    MleActorClass *empty = new MleActorClass("CR_Actor_Empty", createActor, "", NULL, NULL);
    EXPECT_STREQ("", empty->getEditorName());
    EXPECT_STREQ("", empty->getContentEditorName());
}

namespace {
void deleteClassesWithEditorNames()
{
    // Not in the registry (the names are taken), so they are deleted here.
    new MleActorClass("CR_Actor_Del", createActor, "", "e", "c");
    MleActorClass *with = new MleActorClass("CR_Actor_Del", createActor, "", "editor", "content");
    delete with;
    MleActorClass *without = new MleActorClass("CR_Actor_Del", createActor, "");
    delete without;
}
}

// The destructor frees the editor name twice, and not the content editor name.
TEST(ClassRegistryTest, AClassWithEditorNamesCanBeDeleted)
{
    ChildResult r = runInChild(deleteClassesWithEditorNames);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

namespace {
void deleteAClassWithMembers()
{
    MleActorClass *first = new MleActorClass("CR_Actor_DelM", createActor, "");
    MleActorClass *cls = new MleActorClass("CR_Actor_DelM", createActor, "");
    MlePropertyEntry *entry = makeEntry("p");
    for (int i = 0; i < 40; i++)
    {
        char name[16];
        sprintf(name, "member%d", i);
        cls->addMember(name, "int", entry);
    }
    delete cls;
    if (first->findMember("member0") != NULL)
        _exit(1);
}
}

TEST(ClassRegistryTest, AClassWithManyMembersCanBeDeleted)
{
    ChildResult r = runInChild(deleteAClassWithMembers);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

TEST(ClassRegistryTest, TheMembersOfAClassAreWalkedByTheIterator)
{
    MleActorClass *cls = new MleActorClass("CR_Actor_Iter", createActor, "");
    MlePropertyEntry *entry = makeEntry("p");
    cls->addMember("one", "int", entry);
    cls->addMember("two", "int", entry);
    cls->addMember("three", "int", entry);
    std::vector<std::string> names;
    MleActorMemberIter iter(cls);
    for (const MleActorMember *m = iter.getMember(); m; m = iter.getMember())
    {
        names.push_back(iter.getName());
        iter.next();
    }
    EXPECT_EQ(3u, names.size());
    EXPECT_NE(names.end(), std::find(names.begin(), names.end(), "one"));
    EXPECT_NE(names.end(), std::find(names.begin(), names.end(), "two"));
    EXPECT_NE(names.end(), std::find(names.begin(), names.end(), "three"));
}

TEST(ClassRegistryTest, TheNamesOfTheMembersOfADatasetAreKeptOnceEach)
{
    MleActorClass *cls = new MleActorClass("CR_Actor_Dataset", createActor, "");
    static const char position[] = "position";
    static const char orientation[] = "orientation";
    cls->addMemberDataset(position, "transform");
    cls->addMemberDataset(orientation, "transform");
    cls->addMemberDataset(position, "transform");    // already there
    MlePtrArray *names = cls->getPropNames("transform");
    ASSERT_TRUE(names != NULL);
    ASSERT_EQ(2, names->getSize());
    EXPECT_STREQ(position, (const char *)(*names)[0]);
    EXPECT_STREQ(orientation, (const char *)(*names)[1]);
    EXPECT_TRUE(cls->getPropNames("other") == NULL);
    // Without a name or a dataset there is nothing to add.
    cls->addMemberDataset(NULL, "transform");
    cls->addMemberDataset(position, NULL);
    EXPECT_EQ(2, cls->getPropNames("transform")->getSize());
}

// An actor looks up its class when it first needs it.
TEST(ClassRegistryTest, AnActorThatHasNotLookedUpItsClassHasNoNamesOfADataset)
{
    MleActor actor;
    EXPECT_TRUE(actor.getPropNames("transform") == NULL);
}

/*** The other classes ***/

TEST(ClassRegistryTest, ASetClassIsFoundByNameAndMakesInstances)
{
    MleSetClass *cls = new MleSetClass("CR_Set_1", createSet, "");
    EXPECT_EQ(cls, MleSetClass::find("CR_Set_1"));
    EXPECT_TRUE(MleSetClass::find("CR_Set_NoSuchClass") == NULL);
    MleSet *set = cls->createInstance();
    ASSERT_TRUE(set != NULL);
    delete set;
}

TEST(ClassRegistryTest, ASetClassTakesMembersAndCopiesThoseOfItsSuperclass)
{
    MleSetClass *base = new MleSetClass("CR_Set_Base", createSet, "");
    MlePropertyEntry *entry = makeEntry("p");
    base->addMember("a", "int", entry);
    MleSetClass *derived = new MleSetClass("CR_Set_Derived", createSet, "CR_Set_Base");
    ASSERT_TRUE(derived->findMember("a") != NULL);
    EXPECT_EQ(entry, derived->findMember("a")->getEntry());
    EXPECT_TRUE(derived->findMember("b") == NULL);
}

TEST(ClassRegistryTest, TheSetClassEditorNamesAreKept)
{
    MleSetClass *plain = new MleSetClass("CR_Set_Plain", createSet, "");
    EXPECT_TRUE(plain->getEditorName() == NULL);
    MleSetClass *edited = new MleSetClass("CR_Set_Edited", createSet, "", "editor", "content");
    EXPECT_STREQ("editor", edited->getEditorName());
    EXPECT_STREQ("content", edited->getContentEditorName());
}

TEST(ClassRegistryTest, AStageClassIsFoundByNameAndMakesInstances)
{
    MleStageClass *cls = new MleStageClass("CR_Stage_1", createStage, "");
    EXPECT_EQ(cls, MleStageClass::find("CR_Stage_1"));
    EXPECT_TRUE(MleStageClass::find("CR_Stage_NoSuchClass") == NULL);
    MlePropertyEntry *entry = makeEntry("p");
    cls->addMember("size", "int", entry);
    ASSERT_TRUE(cls->findMember("size") != NULL);
    EXPECT_EQ(entry, cls->findMember("size")->getEntry());
    MleStage::g_theStage = NULL;
    MleStage *stage = cls->createInstance();
    ASSERT_TRUE(stage != NULL);
    delete stage;
}

TEST(ClassRegistryTest, ASceneClassIsFoundByNameAndMakesInstances)
{
    MleSceneClass *cls = new MleSceneClass("CR_Scene_1", createScene, "");
    EXPECT_EQ(cls, MleSceneClass::find("CR_Scene_1"));
    EXPECT_TRUE(MleSceneClass::find("CR_Scene_NoSuchClass") == NULL);
    MleScene *scene = cls->createInstance();
    ASSERT_TRUE(scene != NULL);
    delete scene;
    MleSceneClass *edited = new MleSceneClass("CR_Scene_Edited", createScene, "", "editor", "content");
    EXPECT_STREQ("editor", edited->getEditorName());
    EXPECT_STREQ("content", edited->getContentEditorName());
}

TEST(ClassRegistryTest, AGroupClassIsFoundByNameAndMakesInstances)
{
    MleGroupClass *cls = new MleGroupClass("CR_Group_1", createGroup, "");
    EXPECT_EQ(cls, MleGroupClass::find("CR_Group_1"));
    EXPECT_TRUE(MleGroupClass::find("CR_Group_NoSuchClass") == NULL);
    MleGroup *group = cls->createInstance();
    ASSERT_TRUE(group != NULL);
    delete group;
    MleGroupClass *edited = new MleGroupClass("CR_Group_Edited", createGroup, "", "editor", "content");
    EXPECT_STREQ("editor", edited->getEditorName());
    EXPECT_STREQ("content", edited->getContentEditorName());
}

// Every subclass registers its base class (mleRegisterActorClass calls
// MleActor::initClass, and the others in the same way): the base class is
// made once, and the class of each title with more than one subclass is not
// made again for each one (it was, and leaked).
TEST(ClassRegistryTest, TheBaseClassesAreRegisteredOnce)
{
    MleActor::initClass();
    MleSet::initClass();
    MleGroup::initClass();
    MleScene::initClass();
    MleStage::initClass();
    MleActorClass *actor = MleActorClass::find("MleActor");
    MleSetClass *set = MleSetClass::find("MleSet");
    MleGroupClass *group = MleGroupClass::find("MleGroup");
    MleSceneClass *scene = MleSceneClass::find("MleScene");
    MleStageClass *stage = MleStageClass::find("MleStage");
    ASSERT_TRUE(actor && set && group && scene && stage);
    size_t before = heapBytesInUse();
    for (int i = 0; i < 200; i++)
    {
        MleActor::initClass();
        MleSet::initClass();
        MleGroup::initClass();
        MleScene::initClass();
        MleStage::initClass();
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
    EXPECT_EQ(actor, MleActorClass::find("MleActor"));
    EXPECT_EQ(set, MleSetClass::find("MleSet"));
    EXPECT_EQ(group, MleGroupClass::find("MleGroup"));
    EXPECT_EQ(scene, MleSceneClass::find("MleScene"));
    EXPECT_EQ(stage, MleStageClass::find("MleStage"));
}

// The editor names that were given are freed by the destructors of the
// scene, group and set classes (they are not in the registry: the name is
// taken).
namespace {
void deleteOtherClassesWithEditorNames()
{
    new MleSceneClass("CR_Del_Scene", createScene, "");
    delete new MleSceneClass("CR_Del_Scene", createScene, "", "e", "c");
    new MleGroupClass("CR_Del_Group", createGroup, "");
    delete new MleGroupClass("CR_Del_Group", createGroup, "", "e", "c");
    new MleSetClass("CR_Del_Set", createSet, "");
    delete new MleSetClass("CR_Del_Set", createSet, "", "e", "c");
}
}

TEST(ClassRegistryTest, ClassesWithEditorNamesCanBeDeleted)
{
    ChildResult r = runInChild(deleteOtherClassesWithEditorNames);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

TEST(ClassRegistryTest, ARoleClassIsFoundByNameAndMakesRoles)
{
    MleRoleClass::add("CR_Role_1", createRole);
    MleRole *(*create)(MleActor *) = MleRoleClass::find("CR_Role_1");
    ASSERT_TRUE(create != NULL);
    MleActor *actor = new MleActor;
    MleRole *role = create(actor);
    EXPECT_EQ(role, actor->getRole());
    delete actor;
    EXPECT_TRUE(MleRoleClass::find("CR_Role_NoSuchClass") == NULL);
}

TEST(ClassRegistryTest, AMediaRefClassIsFoundByNameAndMakesMediaRefs)
{
    MleMediaRefClass::add("CR_MediaRef_1", createMediaRef);
    MleMediaRef *(*create)(void) = MleMediaRefClass::find("CR_MediaRef_1");
    ASSERT_TRUE(create != NULL);
    MleMediaRef *ref = create();
    ASSERT_TRUE(ref != NULL);
    delete ref;
    EXPECT_TRUE(MleMediaRefClass::find("CR_MediaRef_NoSuchClass") == NULL);
}
