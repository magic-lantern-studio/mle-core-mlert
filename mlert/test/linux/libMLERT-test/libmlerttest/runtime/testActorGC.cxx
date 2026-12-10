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
#include "mle/MleActorGC.h"
#include "mle/MleOpcode.h"
#include "mle/MleSet.h"

#include "fixtures.h"
#include "TestActor.h"

// The chunk parser reads a stream of opcodes. These tests build streams by
// hand, and use the stand-in title's one actor class (TestActor) and its
// properties (mlRTActorProperties: id, text, age, position, orientation).

// Declared in MleActorGC.cxx.
extern MleSet **_mleSetArray;

namespace {

// Gives back what chunkInitialization made, the way that the loader does.
void releaseChunk()
{
    delete [] g_actorRegistry;
    g_actorRegistry = NULL;
    delete [] _mleSetArray;
    _mleSetArray = NULL;
}

}

TEST(ActorGCTest, ReadIntReadsFourBytesLeastSignificantFirst)
{
    unsigned char stream[] = { 0x78, 0x56, 0x34, 0x12, 0xFF };
    unsigned char *ptr = stream;
    EXPECT_EQ(0x12345678, readInt(ptr, stream, stream + sizeof(stream)));
    EXPECT_EQ(stream + 4, ptr);
}

TEST(ActorGCTest, ReadIndexReadsSevenBitsAtATimeAndStopsAtTheOpcode)
{
    // 1, 5 are the value (1 << 7) | 5; 0x81 is an opcode (high bit set).
    unsigned char stream[] = { 0x01, 0x05, 0x81 };
    unsigned char *ptr = stream;
    EXPECT_EQ(133, readIndex(ptr, stream, stream + sizeof(stream)));
    // The opcode is left to be read next.
    EXPECT_EQ(stream + 2, ptr);
}

TEST(ActorGCTest, ReadIndexOfASingleByte)
{
    unsigned char stream[] = { 0x00, 0x90 };
    unsigned char *ptr = stream;
    EXPECT_EQ(0, readIndex(ptr, stream, stream + sizeof(stream)));
    EXPECT_EQ(stream + 1, ptr);
}

TEST(ActorGCTest, ChunkInitializationMakesTheRegistryAndPointsAtTheFirstSlot)
{
    chunkInitialization(4);
    EXPECT_TRUE(g_actorRegistry != NULL);
    EXPECT_EQ(g_actorRegistry, g_actorRegistryPtr);
    releaseChunk();
}

// A group of two actors: the first has its id property set.
TEST(ActorGCTest, AGroupChunkCreatesTheActorsAndSetsTheirProperties)
{
    unsigned char stream[] = {
        createActorOpcode, 0x00,                    // actor 0: TestActor
        setPropertyOffsetOpcode, 0x01,              // property 1: id (age, id, length, ...)
        setPropertyLengthOpcode, 0x04,              // 4 bytes
        copyPropertyOpcode, 42, 0, 0, 0,            // id = 42
        createActorOpcode, 0x00,                    // actor 1: TestActor
        endActorGroupOpcode
    };
    unsigned char *ptr = stream;
    chunkInitialization(2);
    parseStream(ptr, stream, stream + sizeof(stream), MLE_CHUNK_GROUP);
    fflush(stdout);

    EXPECT_EQ(2, g_actorRegistryPtr - g_actorRegistry);
    TestActor *first = (TestActor *)g_actorRegistry[0].m_actor;
    TestActor *second = (TestActor *)g_actorRegistry[1].m_actor;
    ASSERT_TRUE(first != NULL);
    ASSERT_TRUE(second != NULL);
    EXPECT_NE(first, second);
    EXPECT_EQ(0, g_actorRegistry[0].m_index);
    EXPECT_EQ(42, first->id);
    EXPECT_EQ(0, second->id);

    delete first;
    delete second;
    releaseChunk();
}

// A media reference is set as an MlMediaRef (a long in the runtime flavor):
// the setter of a property reads all of its bytes, so they must be the index.
TEST(ActorGCTest, AMediaReferenceIsSetAsAnMlMediaRef)
{
    unsigned char stream[] = {
        createActorOpcode, 0x00,                    // actor 0: TestActor
        setPropertyOffsetOpcode, 0x05,              // property 5: media
        copyMediaRefOpcode, 0x01,                   // media reference 1
        endActorGroupOpcode
    };
    unsigned char *ptr = stream;
    chunkInitialization(1);
    parseStream(ptr, stream, stream + sizeof(stream), MLE_CHUNK_GROUP);
    fflush(stdout);

    TestActor *actor = (TestActor *)g_actorRegistry[0].m_actor;
    ASSERT_TRUE(actor != NULL);
    EXPECT_EQ((MlMediaRef)1, actor->media);

    delete actor;
    releaseChunk();
}

// The registry that was made for the chunk is the chunk's: a second chunk
// has its own.
TEST(ActorGCTest, ASecondChunkStartsAtTheFirstSlotOfItsOwnRegistry)
{
    unsigned char stream[] = { createActorOpcode, 0x00, endActorGroupOpcode };
    for (int i = 0; i < 2; i++)
    {
        unsigned char *ptr = stream;
        chunkInitialization(1);
        parseStream(ptr, stream, stream + sizeof(stream), MLE_CHUNK_GROUP);
        fflush(stdout);
        EXPECT_EQ(1, g_actorRegistryPtr - g_actorRegistry);
        delete g_actorRegistry[0].m_actor;
        releaseChunk();
    }
}
