// COPYRTIGH_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2016 - 2019 Wizzer Works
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

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleActor.h"
#include "mle/MleRole.h"
#include "mle/MleTables.h"
#include "mle/DwpDataUnion.h"
#include "mle/DwpVector3.h"

// Include Magic Lantern Runtime unit test header files.
#include "TestActor.h"

extern MleActor *_mlCreateTestActor(void);

using namespace std;


TEST(MleActorTest, DefaultConstructor) {
    // This test is named "DefaultConstructor", and belongs to the "MleActorTest"
    // test case.

	MleActor *actor = new MleActor();

    EXPECT_TRUE(actor != NULL);

    delete actor;
}


TEST(MleActorTest, Create) {
    // This test is named "DefaultConstructor", and belongs to the "Create"
    // test case.

	MleActor *actor = _mlCreateTestActor();

    EXPECT_TRUE(actor != NULL);

    delete actor;
}


TEST(MleActorTest, Destructor) {
    // This test is named "Destructor", and belongs to the "MleActorTest"
    // test case.

	MleActor *actor = new MleActor();

    EXPECT_TRUE(actor != NULL);

    delete actor;
}


TEST(MleActorTest, AttachRole) {
    // This test is named "AttachRole", and belongs to the "MleActorTest"
    // test case.

	MleActor *actor = new MleActor();
	MleRole *role = new MleRole(actor);

    EXPECT_TRUE(actor != NULL);
    EXPECT_TRUE(role != NULL);

    // actor->attachRole(role) is called in MleRole constructor above.
    MleRole *tRole = actor->getRole();

    EXPECT_EQ(role, tRole);

    delete actor;   // and its role
}


TEST(MleActorTest, TestActorProperties) {
    // This test is named "TestActorProperties", and belongs to the "MleActorTest"
    // test case.

	TestActor *tActor = new TestActor();
    ASSERT_TRUE(tActor != NULL);

    // Testing for property types.
    EXPECT_TRUE(tActor->idIsOfType("int"));
    EXPECT_TRUE(tActor->textIsOfType("char *"));
    EXPECT_TRUE(tActor->ageIsOfArrayType("int"));
    EXPECT_FALSE(tActor->idIsOfType("bool"));

    // Testing id property.
    tActor->setIdProperty(5);
    //cout << "id Property value: " << tActor->getIdProperty() << endl;
    EXPECT_EQ(5,tActor->id);
    EXPECT_EQ(5,tActor->getIdProperty());

    // Testing text dynamic property.
    tActor->setTextProperty("Hello World!", 13);
    //cout << "text Property value: " << tActor->getTextProperty() << endl;
    EXPECT_STREQ("Hello World!",tActor->text);
    EXPECT_STREQ("Hello World!",tActor->getTextProperty());

    // Testing age array property.
    MleArray<int> birthdays(4);
    birthdays[0] = 15;
    birthdays[1] = 19;
    birthdays[2] = 51;
    birthdays[3] = 57;
    //cout << "Input ages before: " << birthdays << endl;
    tActor->setAgeProperty(birthdays);
    //cout << "age Property value: " << tActor->age << endl;
    //cout << "age Property array: " << *tActor->getAgeProperty() << endl;
    EXPECT_EQ(15,tActor->age[0]);
    EXPECT_EQ(19,tActor->age[1]);
    EXPECT_EQ(51,tActor->age[2]);
    EXPECT_EQ(57,tActor->age[3]);
    MleArray<int> *ages = (MleArray<int> *)tActor->getAgeProperty();
    int bday = (*ages)[0];
    EXPECT_EQ(15,bday);
    bday = (*ages)[1];
    EXPECT_EQ(19,bday);
    bday = (*ages)[2];
    EXPECT_EQ(51,bday);
    bday = (*ages)[3];
    EXPECT_EQ(57,bday);

    EXPECT_EQ(4,ages->size());

    // Testing position property.
    EXPECT_EQ(100.0,mlScalarToFloat(tActor->position[0]));
    EXPECT_EQ(50.0,mlScalarToFloat(tActor->position[1]));
    EXPECT_EQ(250.0,mlScalarToFloat(tActor->position[2]));

    // Test global setter.
    MlVector3 newPosition(ML_SCALAR(0.0), ML_SCALAR(0.0), ML_SCALAR(1.0));
    TestActor::setProperty(tActor, "position", (unsigned char *)&newPosition);
    // Test direct access to member.
    EXPECT_EQ(0.0,mlScalarToFloat(tActor->position[0]));
    EXPECT_EQ(0.0,mlScalarToFloat(tActor->position[1]));
    EXPECT_EQ(1.0,mlScalarToFloat(tActor->position[2]));
    // Test instance getter.
    MlVector3 positionResult = tActor->getPositionProperty();
    EXPECT_EQ(0.0,mlScalarToFloat(positionResult[0]));
    EXPECT_EQ(0.0,mlScalarToFloat(positionResult[1]));
    EXPECT_EQ(1.0,mlScalarToFloat(positionResult[2]));
    // Test instance setter.
    newPosition[0] = ML_SCALAR(1.0);
    tActor->setPositionProperty(newPosition);
    EXPECT_EQ(1.0,mlScalarToFloat(tActor->position[0]));
    EXPECT_EQ(0.0,mlScalarToFloat(tActor->position[1]));
    EXPECT_EQ(1.0,mlScalarToFloat(tActor->position[2]));
    // Test global getter.
    TestActor::getProperty(tActor, "position", (unsigned char **)&positionResult);
    EXPECT_EQ(1.0,mlScalarToFloat(positionResult[0]));
    EXPECT_EQ(0.0,mlScalarToFloat(positionResult[1]));
    EXPECT_EQ(1.0,mlScalarToFloat(positionResult[2]));

    // Testing orientation property.
    EXPECT_EQ(ML_SCALAR_ZERO,tActor->orientation[0]);
    EXPECT_EQ(ML_SCALAR_ZERO,tActor->orientation[1]);
    EXPECT_EQ(ML_SCALAR_ZERO,tActor->orientation[2]);
    EXPECT_EQ(ML_SCALAR_ONE,tActor->orientation[3]);

    // Testing farClipping property.
    EXPECT_EQ(1.0,mlScalarToFloat(tActor->farClipping));

    // Testing nearClipping property.
    EXPECT_EQ(-1.0,mlScalarToFloat(tActor->nearClipping));

    // Testing aspectRatio property.
    EXPECT_EQ(0.75,mlScalarToFloat(tActor->aspectRatio));

    // Testing cameraHeight property.
    EXPECT_EQ(0,tActor->cameraType);

    // Testing viewHeight property.
    EXPECT_EQ(75.0,mlScalarToFloat(tActor->viewHeight));

    delete tActor;
}


TEST(MleActorTest, TestActorPropertiesUpdate) {
    // This test is named "TestActorPropertiesUpdate", and belongs to the "MleActorTest"
    // test case. It tests updating Actor properties using the poke method.
    const MleDwpVector3 dwpVec3;

    EXPECT_TRUE(dwpVec3.isa(MleDwpVector3::typeId));

    MlVector3 vector;
    vector[0] = ML_SCALAR(0.0f);
    vector[1] = ML_SCALAR(0.0f);
    vector[2] = ML_SCALAR(0.0f);
    MleDwpDataUnion data;
    dwpVec3.set(&data, &vector);
    MlVector3 vtmp;
    dwpVec3.get(&data, &vtmp);
    EXPECT_EQ(0.0,mlScalarToFloat(vtmp[0]));
    EXPECT_EQ(0.0,mlScalarToFloat(vtmp[1]));
    EXPECT_EQ(0.0,mlScalarToFloat(vtmp[2]));

    TestActor *tActor = new TestActor();
    ASSERT_TRUE(tActor != NULL);

    tActor->poke("position", &data);
    MlVector3 position = tActor->getPositionProperty();
    EXPECT_EQ(mlScalarToFloat(vector[0]), mlScalarToFloat(position[0]));
    EXPECT_EQ(mlScalarToFloat(vector[1]), mlScalarToFloat(position[1]));
    EXPECT_EQ(mlScalarToFloat(vector[2]), mlScalarToFloat(position[2]));

    delete tActor;
}


// The transform of an actor is read from, and written to, its properties
// through their getters and setters. A getter copies the value into what it is
// given; it does not give the address of the value.
TEST(MleActorTest, TheTransformIsReadFromAndWrittenToTheProperties) {
	TestActor::initClass();
	TestActor *actor = TestActor::cast(_mlCreateTestActor());

	MlTransform t;
	actor->getTransform(t);
	EXPECT_EQ(mlScalarToFloat(t[3][0]), 100.0f);
	EXPECT_EQ(mlScalarToFloat(t[3][1]), 50.0f);
	EXPECT_EQ(mlScalarToFloat(t[3][2]), 250.0f);
	EXPECT_EQ(mlScalarToFloat(t[0][0]), 1.0f);

	// A quarter turn about z, and a move.
	MlTransform wanted;
	wanted.makeIdentity();
	wanted[0][0] = ML_SCALAR(0); wanted[0][1] = ML_SCALAR(1);
	wanted[1][0] = ML_SCALAR(-1); wanted[1][1] = ML_SCALAR(0);
	wanted[3][0] = ML_SCALAR(1); wanted[3][1] = ML_SCALAR(2); wanted[3][2] = ML_SCALAR(3);
	actor->setPropDataset(MLE_PROP_DATASET_TRANSFORM, &wanted);
	EXPECT_EQ(mlScalarToFloat(actor->position[0]), 1.0f);
	EXPECT_EQ(mlScalarToFloat(actor->position[1]), 2.0f);
	EXPECT_EQ(mlScalarToFloat(actor->position[2]), 3.0f);

	actor->getTransform(t);
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 3; j++)
			EXPECT_NEAR(mlScalarToFloat(t[i][j]), mlScalarToFloat(wanted[i][j]), 1e-5) << i << "," << j;

	delete actor;
}
