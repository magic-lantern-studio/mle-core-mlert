// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2017-2019 Wizzer Works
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


#ifndef __TESTSET_H_
#define __TESTSET_H_

#include <stddef.h>
#include <string.h>

#include "mle/MleSet.h"
#include "mle/MleActor.h"
#include "mle/MleRole.h"
#include "math/vector.h"

// A Set that records what the loaders do to it.
class TestSet : public MleSet
{
    MLE_SET_HEADER(TestSet);

  public:
    static void getProperty(MleObject *object, const char *name, unsigned char **value);
    static void setProperty(MleObject *object, const char *name, unsigned char *value);

    MLE_SET_PROPERTY(MlVector2, setPosition, getSetPositionProperty, setSetPositionProperty)
    MLE_SET_PROPERTY(MlVector2, setSize, getSetSizeProperty, setSetSizeProperty)

    TestSet();
    virtual ~TestSet();

    virtual void init(void);
    virtual void attach(MleRole *parent, MleRole *child);

    // What happened, for the tests. Reset by resetLog().
    static int s_live;
    static int s_initCount;
    static int s_attachCount;
    static MleRole *s_parents[16];
    static MleRole *s_children[16];
    static void resetLog(void);
};

#endif /* __TESTSET_H_ */
