/**
 * @file titleLoader.cxx
 *
 * The loader of the stand-in title (see titleLoader.h).
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2026 Wizzer Works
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
//  For information concerning this source code, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

#include <stdio.h>

#include "mle/mlFileio.h"
#include "mle/MleLoader.h"
#include "mle/MleLoad.h"
#include "mle/MleSet.h"
#include "mle/MleDirector.h"

#if defined(MLE_DIGITAL_PLAYPRINT)
#include "mle/MleActorGC.h"
#include "mle/MleTables.h"
#include "mle/ppinput.h"
#else
#include "mle/MleSetClass.h"
#include "mle/DwpLoad.h"
#include "mle/DwpFinder.h"
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpMediaRef.h"
#include "mle/DwpSet.h"
#include "mle/DwpProperty.h"
#endif

#include "titleLoader.h"

namespace {

#if defined(MLE_DIGITAL_PLAYPRINT)

// The set of its chunk of the playprint, made once.
MleSet *loadSetByIndex(int index)
{
    if (! _ML_IN_TABLE(index, mlRTSetLength))
        return NULL;
    if (mlRTSet[index].ptr)
        return mlRTSet[index].ptr;

    FILE *fp = g_theTitle->m_dpp->getFp();
    long offset = mlFTell(fp);
    unsigned int length;
    unsigned char *chunk = mlReadPlayprintChunk(MleRTSetChunk[index], &length);
    int ok = (chunk != NULL);
    if (ok)
    {
        unsigned char *next = chunk;
        ok = parseStream(next, chunk, chunk + length, MLE_CHUNK_SET);
        delete [] chunk;
    }
    mlFSeek(fp, offset, SEEK_SET);
    if (! ok || ! mlRTSet[index].ptr)
        return NULL;
    mlRTSet[index].ptr->init();
    return mlRTSet[index].ptr;
}

const MleLoader g_titleLoader = {
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, loadSetByIndex };

#else

// The item of the workprint of the title, which keeps it.
MleDwpItem *findItem(MleDwpType type, const char *name)
{
    if (mlGetWorkprint() == NULL)
        return NULL;
    MleDwpFinder finder(type, name, 0);
    return finder.find(mlGetWorkprint());
}

MleDwpGroup *getGroup(const char *name)
{
    return (MleDwpGroup *)findItem(MleDwpGroup::typeId, name);
}

MleDwpScene *getScene(const char *name)
{
    return (MleDwpScene *)findItem(MleDwpScene::typeId, name);
}

MleDwpMediaRef *getMediaRef(const char *name)
{
    return (MleDwpMediaRef *)findItem(MleDwpMediaRef::typeId, name);
}

MleSet *loadSetByName(const char *name)
{
    MleDwpSet *item = (MleDwpSet *)findItem(MleDwpSet::typeId, name);
    if (item == NULL || item->getName() == NULL || item->getType() == NULL)
        return NULL;
    const MleSetClass *setClass = MleSetClass::find(item->getType());
    MleSet *set = setClass ? setClass->createInstance() : NULL;
    if (set == NULL)
        return NULL;
    for (MleDwpItem *child = item->getFirstChild(); child; child = child->getNext())
        if (child->isa(MleDwpProperty::typeId))
            set->poke(((MleDwpProperty *)child)->getName(),
                &((MleDwpProperty *)child)->m_data);
    set->init();
    set->registerInstance(item->getName());
    return set;
}

const MleLoader g_titleLoader = {
    getGroup, NULL, getScene, NULL, getMediaRef, NULL, loadSetByName, NULL };

#endif

}

void installTitleLoader()
{
    mlSetLoader(&g_titleLoader);
}
