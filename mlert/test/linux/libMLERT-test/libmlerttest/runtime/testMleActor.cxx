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

// Include Magic Lantern Runtime unit test header files.
#include "TestActor.h"

extern MleActor *_mlCreateTestActor(void);

using namespace std;


// The title's property table is in the order that the generator wrote it, so
// the tests find an entry by its name.
static MleRTPropertyEntry *findProperty(const char *name)
{
    for (MleRTPropertyEntry *e = mlRTActorProperties; e->name != NULL; e++)
        if (strcmp(e->name, name) == 0)
            return e;
    return NULL;
}


TEST(MleActorTest, DefaultConstructor) {
    // This test is named "DefaultConstructor", and belongs to the "MleActorTest"
    // test case.

	MleActor *actor = new MleActor();

    EXPECT_TRUE(actor != NULL);

    delete actor;
}


TEST(MleActorTest, Create) {
    // This test is named "Create", and belongs to the "MleActorTest"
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
    EXPECT_TRUE(tActor->lengthIsOfArrayType("float"));
    EXPECT_TRUE(tActor->positionIsOfType("MlVector3"));
    EXPECT_TRUE(tActor->orientationIsOfType("MlTransform"));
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

    // Testing length array property.
    MleArray<float> inchworms(3);
    inchworms[0] = 6.25;
    inchworms[1] = 8;
    inchworms[2] = 10.333; // "Record of the band".
    tActor->setLengthProperty(inchworms);
    EXPECT_FLOAT_EQ(6.25f,tActor->length[0]);
    EXPECT_FLOAT_EQ(8.0f,tActor->length[1]);
    EXPECT_FLOAT_EQ(10.333f,tActor->length[2]);
    MleArray<float> *lengths = (MleArray<float> *)tActor->getLengthProperty();
    float length = (*lengths)[0];
    EXPECT_FLOAT_EQ(6.25f,length);
    length = (*lengths)[1];
    EXPECT_FLOAT_EQ(8.0f,length);
    length = (*lengths)[2];
    EXPECT_FLOAT_EQ(10.333f,length);

    // Testing position property.
    MlVector3 position;
    position.setValue(0.5f, 0.5f, 1.0f);
    tActor->setPositionProperty(position);
    EXPECT_FLOAT_EQ(0.5f, tActor->position[0]);
    EXPECT_FLOAT_EQ(0.5f, tActor->position[1]);
    EXPECT_FLOAT_EQ(1.0f, tActor->position[2]);
    MlVector3 pos = tActor->getPositionProperty();
    EXPECT_FLOAT_EQ(0.5f, pos[0]);
    EXPECT_FLOAT_EQ(0.5f, pos[1]);
    EXPECT_FLOAT_EQ(1.0f, pos[2]);

    // Testing global actor property callbacks.
    MleRTPropertyEntry *idEntry = findProperty("id");
    int idValue;
    idEntry->getProperty(tActor, idEntry->name, (unsigned char **)&idValue);
    //cout << "id Property value: " << idValue << endl;
    EXPECT_EQ(5,idValue);

    idValue = 67;
    idEntry->setProperty(tActor, idEntry->name, (unsigned char *)&idValue);
    EXPECT_EQ(idValue,tActor->id);

    MleRTPropertyEntry *textEntry = findProperty("text");
    char *textValue;
    TestActor::getProperty(tActor, textEntry->name, (unsigned char **)&textValue);
    //cout << "text Property alue: " << textValue << endl;
    EXPECT_STREQ("Hello World!",textValue);

    TestActor::setProperty(tActor, textEntry->name, (unsigned char *)"Hello Colorado!");
    // The setter replaced the text: the old pointer is not valid any more.
    TestActor::getProperty(tActor, textEntry->name, (unsigned char **)&textValue);
    EXPECT_STREQ("Hello Colorado!",textValue);

    MleRTPropertyEntry *ageEntry = findProperty("age");
    MleArray<int> ageValue;
    ageEntry->getProperty(tActor, ageEntry->name, (unsigned char **)&ageValue);
    //cout << "age Property value: " << ageValue << endl;
    EXPECT_EQ(15,ageValue[0]);
    EXPECT_EQ(19,ageValue[1]);
    EXPECT_EQ(51,ageValue[2]);
    EXPECT_EQ(57,ageValue[3]);

    birthdays[0] = 1;
    birthdays[1] = 2;
    birthdays[2] = 3;
    birthdays[3] = 4;
    ageEntry->setProperty(tActor, ageEntry->name, (unsigned char *)&birthdays);
    ages = (MleArray<int> *)tActor->getAgeProperty();
    bday = (*ages)[0];
    EXPECT_EQ(1,bday);
    bday = (*ages)[1];
    EXPECT_EQ(2,bday);
    bday = (*ages)[2];
    EXPECT_EQ(3,bday);
    bday = (*ages)[3];
    EXPECT_EQ(4,bday);

    MleRTPropertyEntry *positionEntry = findProperty("position");
    MlVector3 positionValue;
    positionEntry->getProperty(tActor, positionEntry->name, (unsigned char **)&positionValue);
    EXPECT_FLOAT_EQ(0.5f, positionValue[0]);
    EXPECT_FLOAT_EQ(0.5f, positionValue[1]);
    EXPECT_FLOAT_EQ(1.0f, positionValue[2]);

    positionValue[0] = 1.0f;
    positionValue[1] = 1.0f;
    positionValue[2] = 0.5f;
    positionEntry->setProperty(tActor, positionEntry->name, (unsigned char *)&positionValue);
    pos = tActor->getPositionProperty();
    EXPECT_FLOAT_EQ(1.0f, pos[0]);
    EXPECT_FLOAT_EQ(1.0f, pos[1]);
    EXPECT_FLOAT_EQ(0.5f, pos[2]);

    delete tActor;
}
