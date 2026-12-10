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

// Include system header files.
#include <iostream>

// Include Magic Lantern header files.

// Include Magic Lantern Runtime unit test header files.
#include "TestActor.h"

using namespace std;


MLE_ACTOR_SOURCE(TestActor,MleActor)


int TestActor::s_live = 0;
int TestActor::s_initCount = 0;
int TestActor::s_initIds[16];
MleSet *TestActor::s_initSets[16];

void TestActor::resetLog(void)
{
	s_initCount = 0;
	for (int i = 0; i < 16; i++)
	{
		s_initIds[i] = -1;
		s_initSets[i] = NULL;
	}
}

TestActor::TestActor()
  : id(0), text(NULL), media(MLE_NO_MEDIA)
{
	s_live++;
	// One element: MleArray::resize cannot shrink an array (it asks for a
	// negative number of elements), and a loader sets a smaller one.
	length.resize(1);
	length[0] = 1.0f;

	position[0] = 1.0f;
	position[1] = 1.0f;
	position[2] = 1.0f;

	orientation.makeIdentity();
}


void TestActor::init(void)
{
	if (s_initCount < 16)
	{
		s_initIds[s_initCount] = id;
		s_initSets[s_initCount] = MleSet::g_currentSet;
	}
	s_initCount++;
}


TestActor::~TestActor()
{
	s_live--;
	// The text was allocated by the property setter.
	if (text != NULL)
		mlFree(text);
}


void
TestActor:: getProperty(MleObject *object, const char *name, unsigned char **value)
{
    //cout << "Getting TestActor property " << name << "." << endl;
    if (strcmp("id",name) == 0)
    {
        int id = ((TestActor *)object)->getIdProperty();
        *((int *)value) = id;
    } else if (strcmp("text",name) == 0)
    {
        const char *text = ((TestActor *)object)->getTextProperty();
        *value = (unsigned char *)text;
    } else if (strcmp("age",name) == 0)
    {
        const MleArray<int> *age;
        age = ((TestActor *)object)->getAgeProperty();
        *((MleArray<int> *)value) = *age;
    } else if (strcmp("length",name) == 0)
    {
        const MleArray<float> *length;
        length = ((TestActor *)object)->getLengthProperty();
        *((MleArray<float> *)value) = *length;
    } else if (strcmp("position",name) == 0)
    {
        MlVector3 position = ((TestActor *)object)->getPositionProperty();
        *((MlVector3 *)value) = position;
    } else if (strcmp("orientation",name) == 0)
    {
        MlTransform orientation = ((TestActor *)object)->getOrientationProperty();
        *((MlTransform *)value) = orientation;
    } else if (strcmp("media",name) == 0)
    {
        MlMediaRef media = ((TestActor *)object)->getMediaProperty();
        *((MlMediaRef *)value) = media;
    } else
    {
        // TBD: log warning.
        cout << "***** ERROR: Unknown TestActor property: " << name << endl;
    }
}


void
TestActor::setProperty(MleObject *object, const char *name, unsigned char *value)
{
    //cout << "Setting TestActor property " << name << "." << endl;
    if (strcmp("id",name) == 0)
    {
        ((TestActor *)object)->setIdProperty(*((int *)value));
    } else if (strcmp("text",name) == 0)
    {
        size_t size = strlen((const char *)value) + 1;
        ((TestActor *)object)->setTextProperty((const char *)value,size);
    } else if (strcmp("age",name) == 0)
    {
        ((TestActor *)object)->setAgeProperty(*((MleArray<int> *)value));
    } else if (strcmp("length",name) == 0)
    {
        ((TestActor *)object)->setLengthProperty(*((MleArray<float> *)value));
    } else if (strcmp("position",name) == 0)
    {
        ((TestActor *)object)->setPositionProperty(*((MlVector3 *)value));
    } else if (strcmp("orientation",name) == 0)
    {
        ((TestActor *)object)->setOrientationProperty(*((MlTransform *)value));
    } else if (strcmp("media",name) == 0)
    {
        // A media reference is an MlMediaRef, as for the property classes of
        // the parts (Mle3dModelProperty).
        ((TestActor *)object)->setMediaProperty(*((MlMediaRef *)value));
    }else {
        // TBD: log warning.
        cout << "***** ERROR: Unknown TestActor property: " << name << endl;
    }
}
