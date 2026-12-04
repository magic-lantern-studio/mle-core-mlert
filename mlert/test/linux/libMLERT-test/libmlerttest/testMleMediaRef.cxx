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
#include "mle/MleMediaRef.h"
#include "mle/MleMediaRefConverter.h"
#if defined(MLE_DIGITAL_WORKPRINT)
#include "mle/DwpMediaRef.h"
#endif

#include "fixtures.h"

namespace {

// A converter that is counted, to see that the media reference deletes it.
class CountedConverter : public MleMediaRefConverter
{
  public:
    static int s_live;
    CountedConverter() { s_live++; }
    virtual ~CountedConverter() { s_live--; }
};
int CountedConverter::s_live = 0;

class MediaRefTest : public ::testing::Test
{
  protected:
    virtual void SetUp() { CountedConverter::s_live = 0; }
};

}

TEST_F(MediaRefTest, ANewMediaRefHasAConverterAndNoReferences)
{
    MleMediaRef *ref = new MleMediaRef;
    EXPECT_TRUE(ref->getConverter() != NULL);
    EXPECT_TRUE(ref->getNextMediaRef(NULL) == NULL);
    delete ref;
}

TEST_F(MediaRefTest, TheBaseConverterTreatsTheReferenceAsTheFileName)
{
    MleMediaRef *ref = new MleMediaRef;
    char name[] = "some/file.dat";
    ref->getConverter()->setReference(name);
    EXPECT_STREQ("some/file.dat", ref->getConverter()->getFilename());
    delete ref;
}

TEST_F(MediaRefTest, TheMediaRefDeletesItsConverter)
{
    MleMediaRef *ref = new MleMediaRef;
    ref->setConverter(new CountedConverter);
    EXPECT_EQ(1, CountedConverter::s_live);
    delete ref;
    EXPECT_EQ(0, CountedConverter::s_live);
}

// The converter that the constructor made is the media reference's, and so is
// the one that replaces it.
TEST_F(MediaRefTest, SetConverterDeletesTheConverterThatItReplaces)
{
    MleMediaRef *ref = new MleMediaRef;
    ref->setConverter(new CountedConverter);
    ref->setConverter(new CountedConverter);
    EXPECT_EQ(1, CountedConverter::s_live);
    delete ref;
    EXPECT_EQ(0, CountedConverter::s_live);
}

TEST_F(MediaRefTest, SetConverterWithTheSameConverterKeepsIt)
{
    MleMediaRef *ref = new MleMediaRef;
    MleMediaRefConverter *converter = new CountedConverter;
    ref->setConverter(converter);
    ref->setConverter(converter);
    EXPECT_EQ(1, CountedConverter::s_live);
    EXPECT_EQ(converter, ref->getConverter());
    delete ref;
    EXPECT_EQ(0, CountedConverter::s_live);
}

namespace {
void deleteConverterTwice()
{
    MleMediaRef *ref = new MleMediaRef;
    ref->deleteConverter();
    ref->deleteConverter();
    delete ref;
}
}

TEST_F(MediaRefTest, DeleteConverterCanBeCalledAgain)
{
    ChildResult r = runInChild(deleteConverterTwice);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

TEST_F(MediaRefTest, UnloadWithNothingLoadedIsSafe)
{
    MleMediaRef *ref = new MleMediaRef;
    ref->unload();
    ref->unload();
    EXPECT_EQ(TRUE, ref->load(0, NULL));
    delete ref;
}

#if defined(MLE_DIGITAL_WORKPRINT)

namespace {

// The entries of a MediaRef target, as the workprint gives them.
struct Entries
{
    MleDwpMediaRefTargetMedia entry[3];
    Entries()
    {
        static char label[] = "label";
        static char f0[] = "first.dat";
        static char f1[] = "second.dat";
        static char f2[] = "third.dat";
        entry[0].m_flags = 11;
        entry[0].m_label = label;
        entry[0].m_filename = f0;
        entry[1].m_flags = 22;
        entry[1].m_label = label;
        entry[1].m_filename = f1;
        entry[2].m_flags = 33;
        entry[2].m_label = label;
        entry[2].m_filename = f2;
    }
};

}

TEST_F(MediaRefTest, LoadReadsOneReference)
{
    Entries entries;
    MleMediaRef *ref = new MleMediaRef;
    EXPECT_EQ(TRUE, ref->load(1, entries.entry));
    MleMediaLoadReference *first = ref->getNextMediaRef(NULL);
    ASSERT_TRUE(first != NULL);
    EXPECT_EQ(11u, ref->getMediaRefFlags(first));
    EXPECT_STREQ("first.dat", ref->getMediaRefBuffer(first));
    EXPECT_EQ(strlen("first.dat"), ref->getMediaRefBufsiz(first));
    EXPECT_TRUE(ref->getNextMediaRef(first) == NULL);
    delete ref;
}

// Each reference is made from its own entry, in order, and the list ends.
TEST_F(MediaRefTest, LoadReadsEachEntryInOrder)
{
    Entries entries;
    MleMediaRef *ref = new MleMediaRef;
    ref->load(3, entries.entry);
    const char *names[3] = { "first.dat", "second.dat", "third.dat" };
    const unsigned long flags[3] = { 11, 22, 33 };
    MleMediaLoadReference *item = NULL;
    for (int i = 0; i < 3; i++)
    {
        item = ref->getNextMediaRef(item);
        ASSERT_TRUE(item != NULL) << "reference " << i;
        EXPECT_EQ(flags[i], ref->getMediaRefFlags(item)) << "reference " << i;
        EXPECT_STREQ(names[i], ref->getMediaRefBuffer(item)) << "reference " << i;
        EXPECT_EQ(strlen(names[i]), ref->getMediaRefBufsiz(item)) << "reference " << i;
    }
    EXPECT_TRUE(ref->getNextMediaRef(item) == NULL);
    delete ref;
}

TEST_F(MediaRefTest, LoadAgainAddsToTheReferences)
{
    Entries entries;
    MleMediaRef *ref = new MleMediaRef;
    ref->load(1, &entries.entry[0]);
    ref->load(2, &entries.entry[1]);
    int n = 0;
    for (MleMediaLoadReference *i = ref->getNextMediaRef(NULL); i; i = ref->getNextMediaRef(i))
        n++;
    EXPECT_EQ(3, n);
    delete ref;
}

namespace {
void unloadThenDelete()
{
    Entries entries;
    MleMediaRef *ref = new MleMediaRef;
    ref->load(3, entries.entry);
    ref->unload();
    // Nothing is left to read, and nothing is freed twice.
    if (ref->getNextMediaRef(NULL) != NULL)
        _exit(1);
    ref->unload();
    ref->load(2, entries.entry);
    if (ref->getNextMediaRef(NULL) == NULL)
        _exit(2);
    delete ref;
}
}

TEST_F(MediaRefTest, ReferencesAreNotFreedTwice)
{
    ChildResult r = runInChild(unloadThenDelete);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

// What load makes is given back by unload.
TEST_F(MediaRefTest, UnloadGivesBackTheReferences)
{
    Entries entries;
    for (int i = 0; i < 2; i++)
    {
        MleMediaRef warm;
        warm.load(3, entries.entry);
    }
    size_t before = heapBytesInUse();
    for (int i = 0; i < 3000; i++)
    {
        MleMediaRef *ref = new MleMediaRef;
        ref->load(3, entries.entry);
        delete ref;
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

#endif /* MLE_DIGITAL_WORKPRINT */

/*** Interfaces (only headers) ***/

namespace {

// An interface of a media reference, and one that implements it: a role
// reaches the media reference only through the interface.
class TestMediaRefInterface : public MleMediaRef
{
    MLE_MEDIAREF_INTERFACE_HEADER(TestMediaRefInterface, MleMediaRef);
  public:
    virtual int answer(void) = 0;
};

class TestInterfaceMediaRef : public TestMediaRefInterface
{
    MLE_MEDIAREF_HEADER(TestInterfaceMediaRef);
  public:
    virtual int answer(void) { return 5; }
};

}

MLE_MEDIAREF_SOURCE(TestInterfaceMediaRef, TestMediaRefInterface);

TEST_F(MediaRefTest, AMediaRefIsReachedThroughItsInterface)
{
    MleMediaRef *mediaRef = new TestInterfaceMediaRef;
    EXPECT_EQ(5, TestMediaRefInterface::cast(mediaRef)->answer());
#if defined(MLE_DIGITAL_WORKPRINT)
    EXPECT_TRUE(mediaRef->isa("TestInterfaceMediaRef"));
    EXPECT_TRUE(mediaRef->isa("TestMediaRefInterface"));
    EXPECT_TRUE(mediaRef->isa("MleMediaRef"));
    EXPECT_FALSE(mediaRef->isa("TestSetInterface"));
#endif
    delete mediaRef;
}
