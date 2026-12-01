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

// The stand-in title for the rehearsal and inventor (Digital Workprint)
// libraries.
//
// libmlert does not link without the symbols that a title provides: mlLoadSet,
// the functions that find a Group, Scene and MediaRef in the workprint by name
// (loaddwp.cxx is not part of the library) and the functions that release the
// workprint items of a loaded Group, Scene and MediaRef. This file supplies
// stubs for them.

// Include Magic Lantern header files.
#include "mle/MleLoad.h"
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpMediaRef.h"

MleDwpGroup *_mlGetWorkprintGroup(const char * /*id*/)
{
    return NULL;
}

MleDwpScene *_mlGetWorkprintScene(const char * /*id*/)
{
    return NULL;
}

MleDwpMediaRef *_mlGetWorkprintMediaRef(const char * /*id*/)
{
    return NULL;
}

MleSet *mlLoadSet(const char * /*id*/)
{
    return NULL;
}

void _mlReleaseWorkprintGroup(MleDwpItem * /*item*/)
{
}

void _mlReleaseWorkprintScene(MleDwpItem * /*item*/)
{
}

void _mlReleaseWorkprintMediaRef(MleDwpMediaRef * /*item*/)
{
}
