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


#include "TestSet.h"

#if defined(MLE_DIGITAL_WORKPRINT)
#include "mle/MleSetClass.h"
#endif

MLE_SET_SOURCE(TestSet,MleSet)

int TestSet::s_live = 0;
int TestSet::s_initCount = 0;
int TestSet::s_attachCount = 0;
MleRole *TestSet::s_parents[16];
MleRole *TestSet::s_children[16];

TestSet::TestSet()
{
    s_live++;
    memset(&setPosition, 0, sizeof(setPosition));
    memset(&setSize, 0, sizeof(setSize));
}

TestSet::~TestSet()
{
    s_live--;
}

#if defined(MLE_DIGITAL_WORKPRINT)
void TestSet::initClass(void)
{
    mleRegisterSetClass(TestSet,MleSet);
    mleRegisterSetMember(TestSet,setPosition,MlVector2);
    mleRegisterSetMember(TestSet,setSize,MlVector2);
}
#endif /* MLE_DIGITAL_WORKPRINT */

void TestSet::resetLog(void)
{
    s_initCount = 0;
    s_attachCount = 0;
    for (int i = 0; i < 16; i++)
        s_parents[i] = s_children[i] = NULL;
}

void TestSet::init(void)
{
    s_initCount++;
}

void TestSet::attach(MleRole *parent, MleRole *child)
{
    if (s_attachCount < 16)
    {
        s_parents[s_attachCount] = parent;
        s_children[s_attachCount] = child;
    }
    s_attachCount++;
}

void TestSet::getProperty(MleObject *object, const char *name, unsigned char **value)
{
    if (strcmp("setPosition", name) == 0)
        *((MlVector2 *)value) = ((TestSet *)object)->getSetPositionProperty();
    else if (strcmp("setSize", name) == 0)
        *((MlVector2 *)value) = ((TestSet *)object)->getSetSizeProperty();
}

void TestSet::setProperty(MleObject *object, const char *name, unsigned char *value)
{
    if (strcmp("setPosition", name) == 0)
        ((TestSet *)object)->setSetPositionProperty(*((MlVector2 *)value));
    else if (strcmp("setSize", name) == 0)
        ((TestSet *)object)->setSetSizeProperty(*((MlVector2 *)value));
}
