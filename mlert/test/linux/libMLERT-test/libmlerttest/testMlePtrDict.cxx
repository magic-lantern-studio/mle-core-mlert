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
#include "mle/MlePtrDict.h"

#include <malloc.h>

#include "fixtures.h"

static int g_keys[600];
static int g_values[600];

static void *key(int i) { return &g_keys[i]; }
static void *value(int i) { return &g_values[i]; }

TEST(MlePtrDictTest, AKeyThatWasNotSetIsNotFound)
{
    MlePtrDict dict(16, 16);
    EXPECT_TRUE(dict.find(key(0)) == NULL);
}

TEST(MlePtrDictTest, SetAndFind)
{
    MlePtrDict dict(16, 16);
    dict.set(key(0), value(0));
    dict.set(key(1), value(1));
    EXPECT_EQ(value(0), dict.find(key(0)));
    EXPECT_EQ(value(1), dict.find(key(1)));
    EXPECT_TRUE(dict.find(key(2)) == NULL);
}

TEST(MlePtrDictTest, SetOfAKeyThatIsThereChangesTheValue)
{
    MlePtrDict dict(16, 16);
    dict.set(key(0), value(0));
    dict.set(key(0), value(5));
    EXPECT_EQ(value(5), dict.find(key(0)));
    // It is one entry: one remove takes it out.
    dict.remove(key(0));
    EXPECT_TRUE(dict.find(key(0)) == NULL);
}

TEST(MlePtrDictTest, KeysAreComparedAsPointers)
{
    MlePtrDict dict(16, 16);
    char a[] = "same";
    char b[] = "same";
    dict.set(a, value(0));
    EXPECT_EQ(value(0), dict.find(a));
    EXPECT_TRUE(dict.find(b) == NULL);
}

TEST(MlePtrDictTest, RemoveTakesOutOnlyThatKey)
{
    MlePtrDict dict(16, 16);
    dict.set(key(0), value(0));
    dict.set(key(1), value(1));
    dict.remove(key(0));
    EXPECT_TRUE(dict.find(key(0)) == NULL);
    EXPECT_EQ(value(1), dict.find(key(1)));
}

TEST(MlePtrDictTest, RemoveOfAKeyThatIsNotThereChangesNothing)
{
    MlePtrDict dict(16, 16);
    dict.set(key(0), value(0));
    dict.remove(key(3));
    EXPECT_EQ(value(0), dict.find(key(0)));
    MlePtrDict empty(16, 16);
    empty.remove(key(0));
}

TEST(MlePtrDictTest, ANullValueCannotBeToldFromAKeyThatIsNotThere)
{
    MlePtrDict dict(16, 16);
    dict.set(key(0), NULL);
    EXPECT_TRUE(dict.find(key(0)) == NULL);
}

// Keys that hash to the same bucket are chained: with one bucket, all do.
TEST(MlePtrDictTest, KeysInOneBucketAreAllFound)
{
    MlePtrDict dict(1, 64);
    for (int i = 0; i < 50; i++)
        dict.set(key(i), value(i));
    for (int i = 0; i < 50; i++)
        EXPECT_EQ(value(i), dict.find(key(i))) << i;
    // Remove from the head, the middle and the end of the chain.
    dict.remove(key(49));
    dict.remove(key(25));
    dict.remove(key(0));
    EXPECT_TRUE(dict.find(key(49)) == NULL);
    EXPECT_TRUE(dict.find(key(25)) == NULL);
    EXPECT_TRUE(dict.find(key(0)) == NULL);
    for (int i = 1; i < 49; i++)
        if (i != 25)
            EXPECT_EQ(value(i), dict.find(key(i))) << i;
}

TEST(MlePtrDictTest, ManyKeysInManyBuckets)
{
    MlePtrDict dict(7, 600);
    for (int i = 0; i < 600; i++)
        dict.set(key(i), value(599 - i));
    for (int i = 0; i < 600; i++)
        EXPECT_EQ(value(599 - i), dict.find(key(i))) << i;
}

// A pool that is used up is extended (and says so).
TEST(MlePtrDictTest, ThePoolIsExtendedWhenItIsUsedUp)
{
    MlePtrDict dict(8, 4);
    testing::internal::CaptureStdout();
    for (int i = 0; i < 40; i++)
        dict.set(key(i), value(i));
    std::string out = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, out.find("expanding MlePtrDictPool"));
    for (int i = 0; i < 40; i++)
        EXPECT_EQ(value(i), dict.find(key(i))) << i;
}

TEST(MlePtrDictTest, ARemovedEntryIsUsedAgain)
{
    MlePtrDict dict(8, 4);
    testing::internal::CaptureStdout();
    for (int round = 0; round < 20; round++)
    {
        for (int i = 0; i < 4; i++)
            dict.set(key(i), value(i));
        for (int i = 0; i < 4; i++)
            dict.remove(key(i));
    }
    std::string out = testing::internal::GetCapturedStdout();
    // Four entries are enough, as each round returns them.
    EXPECT_EQ(std::string::npos, out.find("expanding"));
}

TEST(MlePtrDictTest, TheDictionaryUsesThePoolItWasGiven)
{
    MlePtrDictPool *pool = new MlePtrDictPool(8);
    MlePtrDict *first = new MlePtrDict(4, pool);
    EXPECT_EQ(pool, first->getPool());
    MlePtrDict *second = new MlePtrDict(4, first->getPool());
    EXPECT_EQ(pool, second->getPool());
    first->set(key(0), value(0));
    second->set(key(0), value(1));
    EXPECT_EQ(value(0), first->find(key(0)));
    EXPECT_EQ(value(1), second->find(key(0)));
    delete second;
    delete first;
    delete pool;
}

// The destructor of a dictionary puts its entries back in the pool, so a
// shared pool of 4 entries serves one dictionary after another.
TEST(MlePtrDictTest, ADeletedDictionaryReturnsItsEntriesToThePool)
{
    MlePtrDictPool *pool = new MlePtrDictPool(4);
    testing::internal::CaptureStdout();
    for (int round = 0; round < 10; round++)
    {
        MlePtrDict *dict = new MlePtrDict(4, pool);
        for (int i = 0; i < 4; i++)
            dict->set(key(i), value(i));
        delete dict;
    }
    std::string out = testing::internal::GetCapturedStdout();
    EXPECT_EQ(std::string::npos, out.find("expanding"));
    delete pool;
}

// Bytes that are allocated now, to see that memory is given back. (Under a
// sanitizer, which replaces malloc, mallinfo2 gives nothing and the two
// numbers are equal; a sanitizer reports a leak itself.)
static size_t bytesInUse()
{
    return mallinfo2().uordblks;
}

static void makeAndDeleteDictionaries(int count)
{
    for (int i = 0; i < count; i++)
    {
        MlePtrDict *dict = new MlePtrDict(8, 4);
        // More entries than the pool has, so that it has two blocks.
        for (int k = 0; k < 6; k++)
            dict->set(key(k), value(k));
        delete dict;
    }
}

// The pool and the buckets that a dictionary makes are given back when it is
// deleted.
TEST(MlePtrDictTest, ADictionaryGivesBackWhatItMade)
{
    testing::internal::CaptureStdout();
    makeAndDeleteDictionaries(1);    // the first use may allocate for itself
    size_t before = bytesInUse();
    makeAndDeleteDictionaries(500);
    size_t after = bytesInUse();
    testing::internal::GetCapturedStdout();
    EXPECT_EQ(before, after);
}

// A pool that the dictionary made can be shared by dictionaries that are
// deleted before it.
TEST(MlePtrDictTest, APoolThatTheDictionaryMadeCanBeShared)
{
    MlePtrDict *owner = new MlePtrDict(4, 8);
    MlePtrDict *second = new MlePtrDict(4, owner->getPool());
    owner->set(key(0), value(0));
    second->set(key(0), value(1));
    EXPECT_EQ(value(0), owner->find(key(0)));
    EXPECT_EQ(value(1), second->find(key(0)));
    delete second;
    delete owner;
}

// The hash function and the match function are virtual, for keys that are
// not pointer values (the dictionary of strings is made this way).
class FirstCharDict : public MlePtrDict
{
  public:
    FirstCharDict() : MlePtrDict(8, 16) {}
  protected:
    virtual unsigned int hash(const void *k) const { return ((const char *)k)[0] % 8; }
    virtual int match(const void *a, const void *b) const
        { return ((const char *)a)[0] == ((const char *)b)[0]; }
};

TEST(MlePtrDictTest, TheKeyFunctionsCanBeReplaced)
{
    FirstCharDict dict;
    char apple[] = "apple";
    char avocado[] = "avocado";
    char pear[] = "pear";
    dict.set(apple, value(0));
    dict.set(pear, value(1));
    // Equal by the match function: the same key.
    EXPECT_EQ(value(0), dict.find(avocado));
    dict.set(avocado, value(2));
    EXPECT_EQ(value(2), dict.find(apple));
    EXPECT_EQ(value(1), dict.find(pear));
}

static void makeAPoolOfSizeZero(void)
{
    MlePtrDict dict(4, 0);
    for (int i = 0; i < 10; i++)
        dict.set(key(i), value(i));
    for (int i = 0; i < 10; i++)
        if (dict.find(key(i)) != value(i))
            _exit(1);
}

// A pool of no entries has to be extended, and not written before its start.
TEST(MlePtrDictTest, APoolOfSizeZeroIsExtended)
{
    ChildResult r = runInChild(makeAPoolOfSizeZero);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

static void makeADictionaryOfNoBuckets(void)
{
    MlePtrDict dict(0, 4);
    dict.set(key(0), value(0));
    if (dict.find(key(0)) != value(0))
        _exit(1);
}

// A hash table of no buckets divides by zero.
TEST(MlePtrDictTest, ADictionaryOfNoBucketsWorks)
{
    ChildResult r = runInChild(makeADictionaryOfNoBuckets);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}
