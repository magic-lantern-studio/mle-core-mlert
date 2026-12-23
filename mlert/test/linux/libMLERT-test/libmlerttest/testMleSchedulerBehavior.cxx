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
#include <string>
#include <vector>
#include <unistd.h>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleDirector.h"
#include "mle/MleScheduler.h"
#ifdef MLE_REHEARSAL
#include "mle/MleMonitor.h"
#endif

#include "fixtures.h"

namespace {

std::vector<std::string> g_order;

void logFn(void *data)
{
    g_order.push_back((const char *)data);
}

// A function that is scheduled in the tests: in a debug build insertFunc takes
// a name.
MleSchedulerItem *addFn(MleScheduler *s, MleSchedulerPhase *phase, void (*fn)(void *),
                        void *data, void *tag = NULL,
                        unsigned int interval = 1, unsigned int first = 1)
{
#if defined(MLE_DEBUG)
    return s->insertFunc(phase, fn, data, tag, interval, first, (char *)"test");
#else
    return s->insertFunc(phase, fn, data, tag, interval, first);
#endif
}

// What the functions that change the scheduler work on.
MleScheduler *g_sched;
MleSchedulerItem *g_self;
MleSchedulerItem *g_other;
MleSchedulerPhase *g_phase;
void *g_tag;

void removeSelfFn(void *data)
{
    logFn(data);
    g_sched->remove(g_self);
}

void removeOtherFn(void *data)
{
    logFn(data);
    // An item is removed once: after that it is in the pool of free items.
    if (g_other != NULL)
        g_sched->remove(g_other);
    g_other = NULL;
}

void removeTagFn(void *data)
{
    logFn(data);
    g_sched->remove(g_tag);
}

void insertFn(void *data)
{
    logFn(data);
    static char added[] = "added";
    addFn(g_sched, g_phase, logFn, added);
}

class SchedulerTest : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
        g_order.clear();
        m_sched = new MleScheduler(2, 4);
        g_sched = m_sched;
    }
    virtual void TearDown() { delete m_sched; }
    MleScheduler *m_sched;
};

char a[] = "a";
char b[] = "b";
char c[] = "c";
char d[] = "d";
char tagX[] = "x";
char tagY[] = "y";

std::string joined()
{
    std::string s;
    for (size_t i = 0; i < g_order.size(); i++)
        s += g_order[i];
    return s;
}

}

TEST_F(SchedulerTest, FunctionsRunInTheOrderTheyWereInserted)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    addFn(m_sched, p, logFn, a);
    addFn(m_sched, p, logFn, b);
    addFn(m_sched, p, logFn, c);
    m_sched->go(p);
    EXPECT_EQ("abc", joined());
}

TEST_F(SchedulerTest, GoRunsOnlyThatPhase)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    MleSchedulerPhase *q = m_sched->insertPhase();
    addFn(m_sched, p, logFn, a);
    addFn(m_sched, q, logFn, b);
    m_sched->go(q);
    EXPECT_EQ("b", joined());
}

TEST_F(SchedulerTest, GoAllRunsThePhasesInTheirOrder)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    MleSchedulerPhase *q = m_sched->insertPhase();
    addFn(m_sched, q, logFn, b);
    addFn(m_sched, p, logFn, a);
    m_sched->goAll();
    EXPECT_EQ("ab", joined());
}

TEST_F(SchedulerTest, APhaseInsertedBeforeAnotherRunsBeforeIt)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    MleSchedulerPhase *q = m_sched->insertPhase(NULL, p);
    MleSchedulerPhase *r = m_sched->insertPhase(NULL, p);
    addFn(m_sched, p, logFn, a);
    addFn(m_sched, q, logFn, b);
    addFn(m_sched, r, logFn, c);
    m_sched->goAll();
    EXPECT_EQ("bca", joined());
}

TEST_F(SchedulerTest, APhaseInsertedBeforeAPhaseThatIsNotThereIsAppended)
{
    MleScheduler other(1, 1);
    MleSchedulerPhase *foreign = other.insertPhase();
    MleSchedulerPhase *p = m_sched->insertPhase();
    MleSchedulerPhase *q = m_sched->insertPhase(NULL, foreign);
    addFn(m_sched, q, logFn, b);
    addFn(m_sched, p, logFn, a);
    m_sched->goAll();
    EXPECT_EQ("ab", joined());
}

TEST_F(SchedulerTest, TheIntervalIsTheNumberOfPassesBetweenCalls)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    addFn(m_sched, p, logFn, a, NULL, 2, 1);    // passes 1, 3, 5
    addFn(m_sched, p, logFn, b, NULL, 1, 3);    // passes 3, 4, 5
    for (int pass = 1; pass <= 5; pass++)
    {
        g_order.push_back("|");
        m_sched->go(p);
    }
    EXPECT_EQ("|a||ab|b|ab", joined());
}

TEST_F(SchedulerTest, RemoveStopsOneFunction)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    MleSchedulerItem *first = addFn(m_sched, p, logFn, a);
    addFn(m_sched, p, logFn, b);
    m_sched->remove(first);
    m_sched->go(p);
    EXPECT_EQ("b", joined());
}

TEST_F(SchedulerTest, RemoveByTagRemovesEveryFunctionWithTheTagInEveryPhase)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    MleSchedulerPhase *q = m_sched->insertPhase();
    addFn(m_sched, p, logFn, a, tagX);
    addFn(m_sched, p, logFn, b, tagY);
    addFn(m_sched, q, logFn, c, tagX);
    addFn(m_sched, q, logFn, d, tagY);
    m_sched->remove((void *)tagX);
    m_sched->goAll();
    EXPECT_EQ("bd", joined());
}

TEST_F(SchedulerTest, RemoveByATagThatIsNotThereChangesNothing)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    addFn(m_sched, p, logFn, a, tagX);
    m_sched->remove((void *)tagY);
    m_sched->go(p);
    EXPECT_EQ("a", joined());
}

TEST_F(SchedulerTest, AFunctionCanRemoveItself)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    g_self = addFn(m_sched, p, removeSelfFn, a);
    addFn(m_sched, p, logFn, b);
    m_sched->go(p);
    EXPECT_EQ("ab", joined());
    m_sched->go(p);
    EXPECT_EQ("abb", joined());
}

TEST_F(SchedulerTest, TheLastFunctionCanRemoveItself)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    addFn(m_sched, p, logFn, b);
    g_self = addFn(m_sched, p, removeSelfFn, a);
    m_sched->go(p);
    m_sched->go(p);
    EXPECT_EQ("bab", joined());
}

TEST_F(SchedulerTest, AFunctionCanRemoveALaterFunction)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    g_other = NULL;
    addFn(m_sched, p, removeOtherFn, a);
    g_other = addFn(m_sched, p, logFn, b);
    addFn(m_sched, p, logFn, c);
    m_sched->go(p);
    EXPECT_EQ("ac", joined());
}

TEST_F(SchedulerTest, AFunctionCanRemoveAnEarlierFunction)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    g_other = addFn(m_sched, p, logFn, a);
    addFn(m_sched, p, removeOtherFn, b);
    addFn(m_sched, p, logFn, c);
    m_sched->go(p);
    m_sched->go(p);
    EXPECT_EQ("abcbc", joined());
}

TEST_F(SchedulerTest, AFunctionCanRemoveByATagThatIncludesItself)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    g_tag = tagX;
    addFn(m_sched, p, removeTagFn, a, tagX);
    addFn(m_sched, p, logFn, b, tagX);
    addFn(m_sched, p, logFn, c, tagY);
    m_sched->go(p);
    m_sched->go(p);
    EXPECT_EQ("acc", joined());
}

// The function that is inserted while the phase runs is at the end of the
// phase, which has not been reached: it runs in that pass.
TEST_F(SchedulerTest, AFunctionInsertedWhilePhaseRunsRunsInThatPass)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    g_phase = p;
    MleSchedulerItem *inserter = addFn(m_sched, p, insertFn, a);
    m_sched->go(p);
    EXPECT_EQ("aadded", joined());
    m_sched->remove(inserter);
    m_sched->go(p);
    EXPECT_EQ("aaddedadded", joined());
}

// A scheduler that starts with room for 2 items and has 100 inserted, removed
// and inserted again.
TEST_F(SchedulerTest, TheItemMemoryGrowsAndTheItemsAreUsedAgain)
{
    MleScheduler small(1, 2);
    MleSchedulerPhase *p = small.insertPhase();
    std::vector<MleSchedulerItem *> items;
    for (int round = 0; round < 3; round++)
    {
        g_order.clear();
        for (int i = 0; i < 100; i++)
            items.push_back(addFn(&small, p, logFn, a));
        small.go(p);
        EXPECT_EQ(100u, g_order.size()) << "round " << round;
        for (size_t i = 0; i < items.size(); i++)
            small.remove(items[i]);
        items.clear();
        g_order.clear();
        small.go(p);
        EXPECT_EQ(0u, g_order.size());
    }
}

TEST_F(SchedulerTest, ThePhasesAreWalkedInTheirOrderAndTheWalkEnds)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    MleSchedulerPhase *q = m_sched->insertPhase();
    MleSchedulerPhase *r = m_sched->insertPhase();
    MleSchedulerIterator iter(m_sched);
    EXPECT_EQ(p, iter.firstPhase());
    EXPECT_EQ(q, iter.nextPhase());
    EXPECT_EQ(r, iter.nextPhase());
    EXPECT_TRUE(iter.nextPhase() == NULL);
    EXPECT_EQ(p, iter.firstPhase());
}

TEST_F(SchedulerTest, ASchedulerWithNoPhaseHasNoFirstPhase)
{
    MleSchedulerIterator iter(m_sched);
    EXPECT_TRUE(iter.firstPhase() == NULL);
}

TEST_F(SchedulerTest, ARemovedPhaseIsNotWalkedOrRun)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    MleSchedulerPhase *q = m_sched->insertPhase();
    MleSchedulerPhase *r = m_sched->insertPhase();
    addFn(m_sched, q, logFn, b);
    addFn(m_sched, r, logFn, c);
    m_sched->removePhase(q);
    MleSchedulerIterator iter(m_sched);
    EXPECT_EQ(p, iter.firstPhase());
    EXPECT_EQ(r, iter.nextPhase());
    EXPECT_TRUE(iter.nextPhase() == NULL);
    m_sched->goAll();
    EXPECT_EQ("c", joined());
    // A phase that is removed belongs to the caller, who cannot delete it
    // (the type is not in the header); the scheduler takes it back.
    m_sched->insertPhase(q);
}

TEST_F(SchedulerTest, RemovingAPhaseThatIsNotThereChangesNothing)
{
    MleScheduler other(1, 1);
    MleSchedulerPhase *foreign = other.insertPhase();
    MleSchedulerPhase *p = m_sched->insertPhase();
    m_sched->removePhase(foreign);
    m_sched->removePhase(NULL);
    MleSchedulerIterator iter(m_sched);
    EXPECT_EQ(p, iter.firstPhase());
    EXPECT_TRUE(iter.nextPhase() == NULL);
}

namespace {
// Removes the first, a middle and the last item of a phase twice, with
// functions inserted after that, and checks what runs.
void removeTwice()
{
    MleScheduler s(1, 4);
    g_sched = &s;
    MleSchedulerPhase *p = s.insertPhase();
    MleSchedulerItem *i1 = addFn(&s, p, logFn, a, tagX);
    MleSchedulerItem *i2 = addFn(&s, p, logFn, b);
    MleSchedulerItem *i3 = addFn(&s, p, logFn, c);
    MleSchedulerItem *i4 = addFn(&s, p, logFn, d, tagX);
    s.remove(i1);
    s.remove(i1);
    s.remove(i2);
    s.remove(i2);
    s.remove(i4);
    s.remove(i4);
    s.remove((void *)tagX);     // nothing left with the tag
    s.remove(i1);
    s.remove((MleSchedulerItem *)NULL);
    g_order.clear();
    s.go(p);
    if (joined() != "c")
        _exit(1);
    // The pool of free items is not damaged: three new items are three items.
    static char e[] = "e";
    static char f[] = "f";
    static char g[] = "g";
    addFn(&s, p, logFn, e);
    addFn(&s, p, logFn, f);
    addFn(&s, p, logFn, g);
    g_order.clear();
    s.go(p);
    if (joined() != "cefg")
        _exit(2);
    s.remove(i3);
    s.remove(i3);
    g_order.clear();
    s.go(p);
    if (joined() != "efg")
        _exit(3);
}
}

TEST_F(SchedulerTest, AnItemThatWasRemovedIsNotRemovedAgain)
{
    ChildResult r = runInChild(removeTwice);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

TEST_F(SchedulerTest, AnItemThatWasRemovedByItsOwnFunctionIsNotRemovedAgain)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    g_self = addFn(m_sched, p, removeSelfFn, a);
    addFn(m_sched, p, removeSelfFn, b);    // removes g_self, which is a's, again
    addFn(m_sched, p, logFn, c);
    m_sched->go(p);
    m_sched->go(p);
    EXPECT_EQ("abcbc", joined());
}

namespace {
void noItems()
{
    MleScheduler s(2, 0);
    MleSchedulerPhase *p = s.insertPhase();
    for (int i = 0; i < 5; i++)
        addFn(&s, p, logFn, a);
    g_order.clear();
    s.go(p);
    if (g_order.size() != 5)
        _exit(1);
}

void noPhases()
{
    MleScheduler s(0, 2);
    MleSchedulerPhase *p[5];
    for (int i = 0; i < 5; i++)
    {
        p[i] = s.insertPhase();
        if (p[i] == NULL)
            _exit(1);
    }
    addFn(&s, p[4], logFn, a);
    g_order.clear();
    s.goAll();
    if (g_order.size() != 1)
        _exit(2);
}
}

// A scheduler with room for no item writes before its memory.
TEST_F(SchedulerTest, ASchedulerWithNoItemsStillSchedules)
{
    ChildResult r = runInChild(noItems);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

#if !defined(MLE_DEBUG)
// (In a debug build the constructor asserts that there is a phase.)
TEST_F(SchedulerTest, ASchedulerWithNoPhasesStillTakesPhases)
{
    ChildResult r = runInChild(noPhases);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}
#endif

// The phases, the item memory and the phase array are given back, with the
// functions that are still scheduled.
TEST(SchedulerMemoryTest, ASchedulerGivesBackWhatItMade)
{
    for (int i = 0; i < 2; i++)
    {
        MleScheduler warm(6, 8);
        warm.init();
        addFn(&warm, g_theActorPhase, logFn, a);
    }
    size_t before = heapBytesInUse();
    for (int i = 0; i < 2000; i++)
    {
        MleScheduler *s = new MleScheduler(6, 8);
        s->init();
        for (int n = 0; n < 20; n++)    // more than the 8 items
            addFn(s, g_theSetPhase, logFn, a);
        delete s;
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
    g_theActorPhase = g_thePostActorPhase = g_thePreRolePhase = NULL;
    g_theRolePhase = g_theSetPhase = g_theStagePhase = NULL;
}

// A scheduler that has to grow its array of phases.
TEST(SchedulerMemoryTest, AGrownSchedulerGivesBackWhatItMade)
{
    size_t before = heapBytesInUse();
    for (int i = 0; i < 1000; i++)
    {
        MleScheduler s(1, 1);
        for (int n = 0; n < 10; n++)
            s.insertPhase();
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

#if defined(MLE_DEBUG)
// In a debug build each item has a copy of its name.
TEST(SchedulerMemoryTest, TheNameOfAnItemIsGivenBack)
{
    MleScheduler s(1, 4);
    MleSchedulerPhase *p = s.insertPhase();
    g_sched = &s;
    for (int i = 0; i < 2; i++)
    {
        g_self = addFn(&s, p, removeSelfFn, a);
        s.go(p);                              // removed by its own function
        s.remove(addFn(&s, p, logFn, a));     // removed from outside
    }
    size_t before = heapBytesInUse();
    for (int i = 0; i < 5000; i++)
    {
        g_self = addFn(&s, p, removeSelfFn, a);
        s.go(p);
        s.remove(addFn(&s, p, logFn, a));
        g_order.clear();    // logFn keeps each call: not the heap measured
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

TEST(SchedulerMemoryTest, TheNameOfAnItemIsGivenBackWithTheScheduler)
{
    size_t before = heapBytesInUse();
    for (int i = 0; i < 2000; i++)
    {
        MleScheduler s(1, 4);
        MleSchedulerPhase *p = s.insertPhase();
        addFn(&s, p, logFn, a);
        addFn(&s, p, logFn, b);
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

TEST_F(SchedulerTest, DumpWritesThePhasesAndTheNames)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    addFn(m_sched, p, logFn, a);
    testing::internal::CaptureStdout();
    m_sched->dump();
    fflush(stdout);
    std::string out = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, out.find("SCHEDULER STRUCTURES"));
    EXPECT_NE(std::string::npos, out.find("PHASE"));
    EXPECT_NE(std::string::npos, out.find("test"));
}
#endif

/*** The six phases of a title ***/

class TitleSchedulerTest : public DirectorTest
{
  protected:
    virtual void SetUp()
    {
        DirectorTest::SetUp();
        g_order.clear();
    }
};

TEST_F(TitleSchedulerTest, TheSixPhasesRunInTheirOrder)
{
    MleScheduler *s = g_theTitle->m_theScheduler;
    // Inserted in another order than they run in.
    addFn(s, PHASE_STAGE, logFn, (void *)"6");
    addFn(s, PHASE_POST_ACTOR, logFn, (void *)"2");
    addFn(s, PHASE_ROLE, logFn, (void *)"4");
    addFn(s, PHASE_ACTOR, logFn, (void *)"1");
    addFn(s, PHASE_SET, logFn, (void *)"5");
    addFn(s, PHASE_PRE_ROLE, logFn, (void *)"3");
    s->goAll();
    EXPECT_EQ("123456", joined());
}

TEST_F(TitleSchedulerTest, ThePhaseNamesThatAreAliasesAreThePhases)
{
    EXPECT_EQ(g_thePostActorPhase, PHASE_COLLISION);
    EXPECT_EQ(g_thePreRolePhase, PHASE_PUSH);
}

// A title that is made and deleted again and again.
TEST(TitleSchedulerMemoryTest, ADeletedTitleGivesBackWhatItMade)
{
    for (int i = 0; i < 2; i++)
    {
        MleScheduler warm;
        warm.init();
    }
    size_t before = heapBytesInUse();
    for (int i = 0; i < 2000; i++)
    {
        MleScheduler *s = new MleScheduler();
        s->init();
        MleEventDispatcher *e = new MleEventDispatcher();
        e->installEventCB(1, NULL, NULL);
        delete e;
        delete s;
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
    g_theActorPhase = g_thePostActorPhase = g_thePreRolePhase = NULL;
    g_theRolePhase = g_theSetPhase = g_theStagePhase = NULL;
}

#ifdef MLE_REHEARSAL
/*** Rehearsal: the scheduler is told when the object of a function is deleted ***/

namespace {
class Watched : public MleMonitor
{
  public:
    virtual ~Watched() {}
};
}

TEST_F(SchedulerTest, ADeletedObjectHasItsFunctionsRemovedWithAWarning)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    Watched *object = new Watched;
    addFn(m_sched, p, logFn, a, object);
    addFn(m_sched, p, logFn, b, object);
    addFn(m_sched, p, logFn, c, tagX);
    testing::internal::CaptureStdout();
    delete object;
    fflush(stdout);
    std::string out = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, out.find("MleScheduler warning"));
    m_sched->go(p);
    EXPECT_EQ("c", joined());
}

TEST_F(SchedulerTest, AnObjectThatUnscheduledItsFunctionsIsDeletedWithoutAWarning)
{
    MleSchedulerPhase *p = m_sched->insertPhase();
    Watched *object = new Watched;
    addFn(m_sched, p, logFn, a, object);
    m_sched->remove((void *)object);
    testing::internal::CaptureStdout();
    delete object;
    fflush(stdout);
    std::string out = testing::internal::GetCapturedStdout();
    EXPECT_EQ(std::string::npos, out.find("MleScheduler warning"));
}

// A scheduler asks the monitor for a call for each function that it schedules;
// removing the function ends that.
TEST(SchedulerMemoryTest, RemovedFunctionsLeaveNothingWithTheMonitor)
{
    MleScheduler s(1, 4);
    MleSchedulerPhase *p = s.insertPhase();
    int tag;
    for (int i = 0; i < 2; i++)
        s.remove(addFn(&s, p, logFn, a, &tag));
    size_t before = heapBytesInUse();
    for (int i = 0; i < 20000; i++)
        s.remove(addFn(&s, p, logFn, a, &tag));
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

namespace {
void deleteSchedulerFirst()
{
    MleScheduler *s = new MleScheduler(1, 4);
    MleSchedulerPhase *p = s->insertPhase();
    Watched *object = new Watched;
    addFn(s, p, logFn, a, object);
    delete s;
    // The monitor must not call the scheduler that is gone.
    delete object;
}
}

TEST(SchedulerMemoryTest, ADeletedSchedulerIsNotCalledByTheMonitor)
{
    ChildResult r = runInChild(deleteSchedulerFirst);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}
#endif /* MLE_REHEARSAL */
