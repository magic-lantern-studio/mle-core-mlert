/**
 * @file MleLoader.h
 * @ingroup MleFoundation
 *
 * The interface between the Runtime Engine and the library that loads sets and
 * workprint items. The engine has no loader of its own: the title installs
 * one (mlLoadersInit of mle-loaders, for example) before it loads anything.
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

#ifndef __MLE_LOADER_H_
#define __MLE_LOADER_H_

#include "mle/MleRuntime.h"

class MleDwpItem;
class MleDwpGroup;
class MleDwpScene;
class MleDwpMediaRef;
class MleSet;

/**
 * The functions of a loader. A loader leaves NULL in the members that its
 * delivery form does not have. The table must exist as long as it is installed.
 */
typedef struct _MleLoader
{
    /* Digital Workprint: find an item by name, and release it after use. */
    MleDwpGroup *(*getWorkprintGroup)(const char *name);
    void (*releaseWorkprintGroup)(MleDwpItem *group);
    MleDwpScene *(*getWorkprintScene)(const char *name);
    void (*releaseWorkprintScene)(MleDwpItem *scene);
    MleDwpMediaRef *(*getWorkprintMediaRef)(const char *name);
    void (*releaseWorkprintMediaRef)(MleDwpMediaRef *mediaRef);
    /* Digital Workprint: make a set by name. */
    MleSet *(*loadSetByName)(const char *name);
    /* Digital Playprint: make a set by its index in the set table. */
    MleSet *(*loadSetByIndex)(int index);
} MleLoader;

/** Install a loader, or remove it with NULL. */
extern MLE_RUNTIME_API void mlSetLoader(const MleLoader *loader);

/** The installed loader, or NULL. */
extern MLE_RUNTIME_API const MleLoader *mlGetLoader();

#endif /* __MLE_LOADER_H_ */
