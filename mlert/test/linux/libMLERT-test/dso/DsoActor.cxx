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
// An Actor class in a library: DsoActor.so (rehearsal and inventor). The
// loader of the workprint loads it when an Actor of the class, or of a
// template of the class, is not registered.

// Include Magic Lantern header files.
#include "mle/MleActor.h"
#include "mle/MleActorClass.h"

extern "C" void mlertTestDsoInitialized(const char *name);

class DsoActor : public MleActor
{
    MLE_ACTOR_HEADER(DsoActor);

  public:

    DsoActor() {}
    virtual ~DsoActor() {}
};

MLE_ACTOR_SOURCE(DsoActor,MleActor)

void DsoActor::initClass(void)
{
    mlertTestDsoInitialized("DsoActor");
    mleRegisterActorClass(DsoActor,MleActor);
}
