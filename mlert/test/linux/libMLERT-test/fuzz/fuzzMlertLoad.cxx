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
//  For information concerning this header file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
// COPYRIGHT_END

// The fuzz target of the loaders. In the runtime flavor the input is a
// playprint: it is loaded with mlLoadPlayprint and its boot scene with
// mlLoadBootScene, as a title does. In the rehearsal and inventor flavors the
// input is a workprint: it is read and its boot scene is loaded with the
// workprint loaders. The title is the one of the unit tests (title/runtime and
// the test classes of libmlerttest).

// Include system header files.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <string>
#include <vector>

// Include Magic Lantern header files.
#include "mle/MleDirector.h"
#include "mle/MleEventDispatcher.h"
#include "mle/MleLoad.h"
#include "mle/MleScene.h"
#include "mle/MleScheduler.h"
#include "mle/MleSet.h"
#include "libmlerttest.h"
#if defined(MLE_DIGITAL_PLAYPRINT)
#include "mle/MleTables.h"
#include "mle/ppinput.h"
#include "mle/playprnt.h"
#else
#include "mle/MleDsoLoader.h"
#include "mle/MleGroupClass.h"
#include "mle/MleSceneClass.h"
#include "mle/DwpInput.h"
#include "mle/DwpItem.h"
#include "mle/DwpLoad.h"
#include "mle/DwpStrKeyDict.h"
#include "TestActor.h"
#include "TestRole.h"
#include "TestSet.h"
#if defined(MLE_REHEARSAL)
#include "mle/player.h"
#endif
#endif

#if defined(MLE_DIGITAL_WORKPRINT)
// The loader of the libraries of classes (MleDso.cxx).
extern MleDSOLoader g_loader;
#endif

namespace {

// The input is written to this file: the loaders read files.
std::string g_inputPath;

#if defined(MLE_DIGITAL_WORKPRINT)
MleGroup *createGroup() { return new MleGroup; }
MleScene *createScene() { return new MleScene; }

MleDwpItem *readWorkprint()
{
    MleDwpInput in;
    if (in.openFile(g_inputPath.c_str()) != 0)
        return NULL;
    return MleDwpItem::readAll(&in);
}

#if defined(MLE_REHEARSAL)
// The rehearsal player gives the loaders a workprint for each request.
MleDwpItem *giveWorkprint(const char *)
{
    return readWorkprint();
}
#endif

// The sets that were loaded are not owned by anything.
void deleteSets()
{
    std::vector<MleSet *> sets;
    for (MleDwpDictIter iter(*MleSet::getInstanceRegistry()); iter.getValue(); iter.next())
        sets.push_back((MleSet *)iter.getValue());
    for (MleSet *set : sets)
        delete set;
}
#endif

void load()
{
#if defined(MLE_DIGITAL_PLAYPRINT)
    MleDppInput *dpp = mlLoadPlayprint(g_inputPath.c_str(), MLE_DPP_FINDPPLE);
    if (dpp == NULL)
        return;
    g_theTitle->m_dpp = dpp;
    delete mlLoadBootScene();
    // The title has one set (mlRTSetLength is only defined in Debug).
    delete mlRTSet[0].ptr;
    mlRTSet[0].ptr = NULL;
    g_theTitle->m_dpp = NULL;
    mlUnloadPlayprint(dpp);
#else
    MleDwpItem *root = readWorkprint();
    if (root == NULL)
        return;
#if defined(MLE_REHEARSAL)
    mlInitPlayer();
    mlAddGetWorkprintGroup(giveWorkprint);
    mlAddGetWorkprintScene(giveWorkprint);
    mlAddGetWorkprintMediaRef(giveWorkprint);
    mlAddGetWorkprintSet(giveWorkprint);
#else
    mlSetWorkprint(root);
#endif
    delete mlLoadBootScene(root);
    deleteSets();
#if defined(MLE_REHEARSAL)
    mlClosePlayer();
#else
    mlSetWorkprint(NULL);
#endif
    delete root;
#endif
    MleSet::g_currentSet = NULL;
    MleScene::clearCurrentScene();
}

}

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    g_inputPath = "/tmp/fuzzMlertLoad_" + std::to_string(getpid()) + ".input";

    // As the unit tests do (it registers the datatypes of the workprint).
    initMlertTest();

    // A title's director, as the unit tests make it.
    MleDirector *director = new MleDirector();
    memset(director, 0, sizeof(MleDirector));
    director->m_theScheduler = new MleScheduler();
    director->m_theScheduler->init();
    director->m_theEventMgr = new MleEventDispatcher();
    g_theTitle = director;

#if defined(MLE_DIGITAL_WORKPRINT)
    // The classes of the title. A class that the input names is not looked
    // for in a library (a library that the input names would be loaded).
    TestActor::initClass();
    TestRole::initClass();
    TestSet::initClass();
    // They are kept for the life of the process.
    static MleGroupClass *groupClass = new MleGroupClass("MleGroup", createGroup, "");
    static MleSceneClass *sceneClass = new MleSceneClass("MleScene", createScene, "");
    (void)groupClass;
    (void)sceneClass;
    static char *noLibraries[] = { (char *)"/nonexistent/", NULL };
    g_loader.setSearchList(noLibraries);
#endif

    // The chunk parser traces the opcodes on stdout.
    if (freopen("/dev/null", "w", stdout) == NULL)
        return 1;
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    FILE *out = fopen(g_inputPath.c_str(), "wb");
    if (out == NULL)
        return 0;
    if (size > 0)
        fwrite(data, size, 1, out);
    fclose(out);
    load();
    unlink(g_inputPath.c_str());
    return 0;
}
