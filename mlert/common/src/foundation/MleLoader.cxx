/**
 * @file MleLoader.cxx
 * @ingroup MleFoundation
 *
 * The loading functions that the Runtime Engine calls. Each one passes the
 * request to the installed loader (see mle/MleLoader.h).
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

// Include system header files.
#include <stdio.h>

// Include Magic Lantern Runtime Engine header files.
#include "mle/MleLoader.h"
#include "mle/MleLoad.h"

#ifdef MLE_DIGITAL_WORKPRINT
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpMediaRef.h"
#endif /* MLE_DIGITAL_WORKPRINT */

static const MleLoader *g_loader = NULL;

void mlSetLoader(const MleLoader *loader)
{
    g_loader = loader;
}

const MleLoader *mlGetLoader()
{
    return g_loader;
}

// Report a request that no loader can take.
static void noLoader(const char *what)
{
    printf("no loader is installed to load a %s.\n", what);
}

#ifdef MLE_DIGITAL_WORKPRINT

MleDwpGroup *_mlGetWorkprintGroup(const char *name)
{
    if (g_loader && g_loader->getWorkprintGroup)
        return g_loader->getWorkprintGroup(name);
    noLoader("group");
    return NULL;
}

void _mlReleaseWorkprintGroup(MleDwpItem *group)
{
    if (g_loader && g_loader->releaseWorkprintGroup)
        g_loader->releaseWorkprintGroup(group);
}

MleDwpScene *_mlGetWorkprintScene(const char *name)
{
    if (g_loader && g_loader->getWorkprintScene)
        return g_loader->getWorkprintScene(name);
    noLoader("scene");
    return NULL;
}

void _mlReleaseWorkprintScene(MleDwpItem *scene)
{
    if (g_loader && g_loader->releaseWorkprintScene)
        g_loader->releaseWorkprintScene(scene);
}

MleDwpMediaRef *_mlGetWorkprintMediaRef(const char *name)
{
    if (g_loader && g_loader->getWorkprintMediaRef)
        return g_loader->getWorkprintMediaRef(name);
    noLoader("media reference");
    return NULL;
}

void _mlReleaseWorkprintMediaRef(MleDwpMediaRef *mediaRef)
{
    if (g_loader && g_loader->releaseWorkprintMediaRef)
        g_loader->releaseWorkprintMediaRef(mediaRef);
}

MleSet *mlLoadSet(const char *name)
{
    if (g_loader && g_loader->loadSetByName)
        return g_loader->loadSetByName(name);
    noLoader("set");
    return NULL;
}

#endif /* MLE_DIGITAL_WORKPRINT */

#ifdef MLE_DIGITAL_PLAYPRINT

MleSet *mlLoadSet(const int index)
{
    if (g_loader && g_loader->loadSetByIndex)
        return g_loader->loadSetByIndex(index);
    noLoader("set");
    return NULL;
}

#endif /* MLE_DIGITAL_PLAYPRINT */
