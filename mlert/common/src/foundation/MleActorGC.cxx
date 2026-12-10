/** @defgroup MleFoundation Magic Lantern Runtime Engine Foundation Library API */

/**
 * @file MleActorGC.cxx
 * @ingroup MleFoundation
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2000-2022 Wizzer Works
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


#if defined(MLE_DEBUG)
    #define INLINE
#else
    #define INLINE inline
#endif


// Include standard header files.
#include <stddef.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#ifdef __MWERKS__
#include <SIOUX.h>
#endif

// Include Magic Lantern header files.
#include "mle/mlAssert.h"
#include "mle/mlMalloc.h"
#include "mle/mlFileio.h"

#include "mle/MleActor.h"
#include "mle/MleActorGC.h"
#include "mle/MleOpcode.h"
#include "mle/MleRole.h"
#include "mle/MleSet.h"
#include "mle/MleTables.h"
#include "mle/MleLoad.h"
#include "mle/MleDirector.h"
#include "mle/mlArray.h"
#include "math/transfrm.h"

#include "mle/ppinput.h"


/* Dynamically allocated array of actors. */
struct MleGCRegistry *g_actorRegistry;

// This is an array of set pointers that correspond to the actors loaded
//   in a group.  It is kept so that mlLoadGroup can set MleSet::currentSet
//   before calling the actor init() function.  It is allocated for each
//   group load in chunkInitialization() and deallocated in mlLoadGroup().
MleSet **_mleSetArray;

// This is an array of ints that flags whether an actor's role has
//   been attached.  Zero means that it has not.  This array is used
//   to attach roles not specifically given a parent to their set.
static int *g_attachmentArray;

#if defined(MLE_DEBUG)
/* end of registry */
struct MleGCRegistry* g_actorRegistryEnd;
#endif

struct MleGCRegistry* g_actorRegistryPtr;

#define DEBUG_PRINT
#ifdef DEBUG_PRINT
    #include <stdio.h>

    #define stdOutOpcode(a) printf("\n"#a" "); fflush(stdout)
    //#define stdOutIndex(a) printf("index=%ld ", a); fflush(stdout)
    #define stdOutIndex(a) printf("index=%d ", a); fflush(stdout)
    #define stdOutRawByte(a) printf("raw=x%02x ", a); fflush(stdout)
#else
    #define stdOutOpcode(a)
    #define stdOutIndex(a)
    #define stdOutRawByte(a)
#endif


// The number of slots in the registry of the chunk that is being parsed.
static int g_actorRegistrySize = 0;

void chunkInitialization(int sizeofRegistry)
{
    // The slots start empty: a chunk that is damaged may leave some unused.
    g_actorRegistry = new MleGCRegistry[sizeofRegistry]();
    g_actorRegistryPtr = &g_actorRegistry[0];
    g_actorRegistrySize = sizeofRegistry;

    _mleSetArray = new MleSet*[sizeofRegistry]();
    g_attachmentArray = new int[sizeofRegistry]();
#if defined(MLE_DEBUG)
    g_actorRegistryEnd = &g_actorRegistry[sizeofRegistry];
#endif
}


// Returns -1 if there are fewer than four bytes left in the stream.
int readInt(unsigned char *&streamPtrRef,
            unsigned char *streamStart,
            unsigned char *streamEnd)
{
    if (streamPtrRef < streamStart || streamEnd - streamPtrRef < 4)
        return -1;
    int value = 0;
    memcpy(&value, streamPtrRef, 4);
    streamPtrRef += 4;

    //fprintf(stdout, "MleActorGC: Read integer value %d\n", value);
    return value;
}

// Reads the seven bit digits of an index, up to the next opcode (a byte with
// its high bit set) or the end of the stream. An index with no digits is 0.
// Returns -1 if the index does not fit in an int.
int
readIndex(unsigned char *&streamPtrRef,
          unsigned char *streamStart,
          unsigned char *streamEnd)
{
    int value = 0;

    if (streamPtrRef < streamStart)
        return -1;
    while (streamPtrRef < streamEnd && (*streamPtrRef & 0x80) == 0)
    {
        // The shift must not lose bits, or make the value negative.
        if (value > (INT_MAX >> valueBits))
            return -1;
        value = (value << valueBits) | *streamPtrRef++;
    }
    stdOutIndex(value);

    //fprintf(stdout, "MleActorGC: Read index value %d\n", value);
    return value;
}


// Returns NULL if the registry is full or the actor is not made.
static MleActor* createActor(int index)
{
    if (g_actorRegistryPtr - g_actorRegistry >= g_actorRegistrySize)
        return NULL;
    // A table ends with an entry that has no constructor.
    if (mlRTActorClass[index].constructor == NULL)
        return NULL;
    MleActor* newActor = (*mlRTActorClass[index].constructor)();
    if (newActor == NULL)
        return NULL;
    /* use the index of the actor for future reference */
    g_actorRegistryPtr->m_actor = newActor;
    g_actorRegistryPtr->m_index = index;
    g_actorRegistryPtr++;
    return newActor;
}


#if defined(MLE_DEBUG)
static INLINE int getCurrentActorSize(void)
{
    return mlRTActorClass[g_actorRegistryPtr[-1].m_index].size;
}
#endif /* MLE_DEBUG */


static INLINE MleRole* createRole(MleActor* currentActor, int index)
{
    MleRole* newRole;
    
    if (mlRTRoleClass[index].constructor == NULL)
        return NULL;
    newRole = (*mlRTRoleClass[index].constructor)(currentActor);
    g_actorRegistryPtr[-1].m_role = newRole;
    return newRole;
}


// Copies "length" bytes of the stream to a new buffer of at least "minimum"
// bytes, with zeros after them (a setter reads a string to its end). Returns
// NULL if the stream does not have them.
static unsigned char *copyBytes(unsigned char *&streamPtrRef,
                                unsigned char *streamEnd, int length,
                                int minimum = 0)
{
    if (length < 0 || length > streamEnd - streamPtrRef)
        return NULL;
    int size = (length + 1 > minimum) ? length + 1 : minimum;
    unsigned char *value = (unsigned char *)mlMalloc(size);
    if (value == NULL)
        return NULL;
    for (int i = 0; i < length; i++)
    {
        stdOutRawByte(streamPtrRef[i]);
    }
    memcpy(value, streamPtrRef, length);
    memset(value + length, 0, size - length);
    streamPtrRef += length;
    return value;
}


// Returns FALSE if the chunk is damaged: an opcode that is not of the chunk,
// an index or a length that is out of range, or a value that is not in the
// stream. The actors that were made are in the registry, for the caller to
// delete; a set that was made is deleted.
int parseStream(unsigned char *&streamPtrRef,
                unsigned char *streamStart,
                unsigned char *streamEnd,
                MleChunkType chunkType)
{
    //int propertyOffset = -1;
    MleRTPropertyEntry *propertyEntry = NULL;
    int propertyLength = 0;
    MleActor* currentActor = NULL;
    MleSet* currentSet = NULL;
    int currentSetIndex = -1;
    int index;
    int ok = TRUE;
    const int groupChunk = (chunkType == MLE_CHUNK_GROUP);
    const int setChunk = (chunkType == MLE_CHUNK_SET);
    
    int actorIndex = -1;    // index of actor within the group

    // opcode arguments.
    int setIndex = -1;
    int parentActorIndex = -1;
    int childActorIndex = -1;

    if (streamPtrRef < streamStart || streamPtrRef > streamEnd)
        return FALSE;

    while (ok && streamPtrRef < streamEnd)
    {
        // The object whose properties are set.
        MleObject *object = groupChunk ? (MleObject *)currentActor : (MleObject *)currentSet;

        switch (*streamPtrRef++)
        {
// The ActorSet functionality has been superceded.  Sets are now
//   specified in role bindings.
//      case beginActorSetOpcode:
//        if (currentActor) {
//            currentActor = NULL;
//            currentRole = NULL;
//        }
//        stdOutOpcode(beginActorSetOpcode);
//        index = readIndex(streamPtrRef, streamStart, streamEnd);
//        currentSet = mlLoadSet(index);
//        MleSet::currentSet = currentSet;
//        break;

          case createActorOpcode:
            stdOutOpcode(createActorOpcode);
            index = readIndex(streamPtrRef, streamStart, streamEnd);
            if (! groupChunk || ! _ML_IN_TABLE(index, mlRTActorClassLength))
            {
                ok = FALSE;
                break;
            }
            currentActor = createActor(index);
            if (currentActor == NULL)
            {
                ok = FALSE;
                break;
            }

            // Increment the actor count.
            actorIndex++;

            // Initialize state that the actor may use.
            _mleSetArray[actorIndex] = NULL;
            g_attachmentArray[actorIndex] = 0;
            setIndex = -1;
            parentActorIndex = -1;
            break;

          case setSetOpcode:
            stdOutOpcode(setSetOpcode);
            index = readIndex(streamPtrRef, streamStart, streamEnd);
            if (! groupChunk || ! _ML_IN_TABLE(index, mlRTSetLength))
            {
                ok = FALSE;
                break;
            }

            setIndex = index;
            break;

          case bindRoleOpcode:
            stdOutOpcode(bindRoleOpcode);

            // Read the argument, the role class index. The actor has one role.
            index = readIndex(streamPtrRef, streamStart, streamEnd);
            if (! groupChunk || currentActor == NULL || setIndex < 0 ||
                currentActor->getRole() != NULL ||
                ! _ML_IN_TABLE(index, mlRTRoleClassLength))
            {
                ok = FALSE;
                break;
            }

            // Set the current set, creating it if necessary
            //   mlLoadSet() just returns the pointer if it has already
            //   been created.  We also remember the set as being used
            //   for this actor.
            MleSet::g_currentSet =
                _mleSetArray[actorIndex] =
            mlLoadSet(setIndex);

            // Now create the role.
            if (_mleSetArray[actorIndex] == NULL || createRole(currentActor, index) == NULL)
                ok = FALSE;
            break;

          case parentRoleOpcode:
            stdOutOpcode(parentRoleOpcode);
            index = readIndex(streamPtrRef, streamStart, streamEnd);
            if (! groupChunk || index < 0 || index > actorIndex)
            {
                ok = FALSE;
                break;
            }

            parentActorIndex = index;
            break;

          case childRoleOpcode:
            stdOutOpcode(childRoleOpcode);

            // Read child actor index.
            childActorIndex = readIndex(streamPtrRef, streamStart, streamEnd);

            // Both actors are in the group and have roles on the same set,
            // and the child's role has not already been attached.
            if (! groupChunk || parentActorIndex < 0 ||
                childActorIndex < 0 || childActorIndex > actorIndex ||
                childActorIndex == parentActorIndex ||
                g_attachmentArray[childActorIndex] != 0 ||
                _mleSetArray[parentActorIndex] == NULL ||
                _mleSetArray[parentActorIndex] != _mleSetArray[childActorIndex] ||
                g_actorRegistry[parentActorIndex].m_actor->getRole() == NULL ||
                g_actorRegistry[childActorIndex].m_actor->getRole() == NULL)
            {
                ok = FALSE;
                break;
            }

            // And do the attachment.
            _mleSetArray[parentActorIndex]->attach(
            g_actorRegistry[parentActorIndex].m_actor->getRole(),
            g_actorRegistry[childActorIndex].m_actor->getRole());

            // Mark the actor/role as having been attached.
            g_attachmentArray[childActorIndex] = 1;
            parentActorIndex = -1;
            childActorIndex = -1;
            break;

          case setPropertyOffsetOpcode:
            stdOutOpcode(setPropertyOffsetOpcode);
            index = readIndex(streamPtrRef, streamStart, streamEnd);
            if (groupChunk && _ML_IN_TABLE(index, mlRTActorPropertyLength))
                propertyEntry = &mlRTActorProperties[index];
            else if (setChunk && _ML_IN_TABLE(index, mlRTSetPropertyLength))
                propertyEntry = &mlRTSetProperties[index];
            else
                ok = FALSE;
            break;

          case setPropertyLengthOpcode:
            stdOutOpcode(setPropertyLengthOpcode);
            propertyLength = readIndex(streamPtrRef, streamStart, streamEnd);
            if (propertyLength < 0)
                ok = FALSE;
            break;

          case copyPropertyOpcode:
            stdOutOpcode(copyPropertyOpcode);
            {
#if defined(MLE_DEBUG)
                // TBD - fix this now that offsetof is no longer being used.
                if (groupChunk && currentActor != NULL &&
                    propertyLength > getCurrentActorSize())
                {
                    ok = FALSE;
                    break;
                }
#endif
                // The setter reads a value of the property's type, whatever
                // the length in the chunk: the copy has at least the bytes of
                // the largest type of a property (MlTransform).
                unsigned char *propertyValue = copyBytes(streamPtrRef, streamEnd,
                    propertyLength, (int)sizeof(MlTransform));
                if (object == NULL || propertyEntry == NULL || propertyValue == NULL)
                {
                    if (propertyValue)
                        mlFree(propertyValue);
                    ok = FALSE;
                    break;
                }
                propertyEntry->setProperty(object, propertyEntry->name, propertyValue);

                // Free temporary storage space.
                mlFree(propertyValue);
            }
            break;

          case copyDynamicPropertyOpcode:
            {
                // The chunk has the bytes of a string without its end: the copy
                // has one more byte for it, as a setter reads a string.
                int bytesToCopy = readInt(streamPtrRef, streamStart, streamEnd);
                unsigned char *propertyValue =
                    copyBytes(streamPtrRef, streamEnd, bytesToCopy);
                if (object == NULL || propertyEntry == NULL || propertyValue == NULL)
                {
                    if (propertyValue)
                        mlFree(propertyValue);
                    ok = FALSE;
                    break;
                }
                propertyEntry->setProperty(object, propertyEntry->name, propertyValue);

                // The setter of a dynamic property (MLE_ACTOR_DYNAMIC_PROPERTY)
                // makes a copy: the buffer is temporary.
                mlFree(propertyValue);
            }
            break;

          case copyArrayPropertyOpcode:
            {
                // The elements must be in the stream (an element has some
                // bytes).
                int numElements = readInt(streamPtrRef, streamStart, streamEnd);
                if (object == NULL || propertyEntry == NULL || numElements < 0 ||
                    (numElements > 0 && (propertyLength <= 0 ||
                     numElements > (streamEnd - streamPtrRef) / propertyLength)))
                {
                    ok = FALSE;
                    break;
                }
                int bytesToCopy = numElements * propertyLength;
                char * buf = (char *) copyBytes(streamPtrRef, streamEnd, bytesToCopy);
                if (buf == NULL)
                {
                    ok = FALSE;
                    break;
                }
                MleArray<char> charArray(numElements,buf);
                // The setter is given the array that was read (the elements are
                // numElements of the property's type: the array is only typed
                // char here). A copy of it as an array of char would copy
                // numElements bytes, and not numElements elements.
                propertyEntry->setProperty(object, propertyEntry->name, (unsigned char *)&charArray);

                // The setter copied the elements: free the buffer.
                MleArray<char> nulArray;
                charArray = nulArray;
            }
            break;

          case endActorGroupOpcode:
            stdOutOpcode(endActorGroupOpcode);
            streamPtrRef = streamEnd;
            break;

          case copyMediaRefOpcode:
            {
                stdOutOpcode(copyMediaRefOpcode);
                //*(int*) &((char*) currentActor)[propertyOffset] = readIndex(streamPtrRef, streamStart, streamEnd);
                int mrefIndex = readIndex(streamPtrRef, streamStart, streamEnd);
                if (! groupChunk || currentActor == NULL || propertyEntry == NULL || mrefIndex < 0)
                {
                    ok = FALSE;
                    break;
                }
#if defined(MLE_DIGITAL_PLAYPRINT)
                {
                    // The setter reads an MlMediaRef (a long in a playprint),
                    // as the property classes do (Mle3dModelProperty): an int
                    // would give it only some of the bytes that it reads.
                    MlMediaRef mediaRef = mrefIndex;
                    propertyEntry->setProperty(currentActor, propertyEntry->name, (unsigned char *)&mediaRef);
                }
#else
                propertyEntry->setProperty(currentActor, propertyEntry->name, (unsigned char *)&mrefIndex);
#endif /* MLE_DIGITAL_PLAYPRINT */
            }
            break;

          case createSetOpcode:
            stdOutOpcode(createSetOpcode);
            index = readIndex(streamPtrRef, streamStart, streamEnd);
            // A set chunk makes one set, which has not been made yet.
            if (! setChunk || currentSet != NULL ||
                ! _ML_IN_TABLE(index, mlRTSetLength) || mlRTSet[index].ptr != NULL ||
                mlRTSet[index].constructor == NULL)
            {
                ok = FALSE;
                break;
            }
            currentSet = (*mlRTSet[index].constructor)();
            if (currentSet == NULL)
            {
                ok = FALSE;
                break;
            }
            currentSetIndex = index;
            mlRTSet[index].ptr = currentSet;
            MleSet::g_currentSet = currentSet;
            break;

          case endSetOpcode:
            stdOutOpcode(endSetOpcode);
            break;

          default:
            ok = FALSE;
        }
    }

    if (! ok && currentSet != NULL)
    {
        // The set of a damaged chunk is not kept.
        mlRTSet[currentSetIndex].ptr = NULL;
        if (MleSet::g_currentSet == currentSet)
            MleSet::g_currentSet = NULL;
        delete currentSet;
    }

    // Now finish up by doing leftover role attachments.
    if ( chunkType == MLE_CHUNK_GROUP )
    {
        // Increment actor counter (it started at -1).
        actorIndex++;

        // Loop through all the actors.
        for ( int i = 0; ok && i < actorIndex; i++ )
        {
            // See if the role has been attached.
            if ( g_attachmentArray[i] == 0 &&
                g_actorRegistry[i].m_actor->getRole() )
            {
                // If not, put it on the set.
                _mleSetArray[i]->attach(
                    NULL,g_actorRegistry[i].m_actor->getRole());
            }
        }

        // Have to be careful here - can't move this outside the if
        //   clause because parseStream may be called recursively to
        //   load sets.
        delete [] g_attachmentArray;
        g_attachmentArray = NULL;
    }

    return ok;
}
