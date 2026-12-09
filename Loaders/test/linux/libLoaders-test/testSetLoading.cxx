/**
 * @file testSetLoading.cxx
 *
 * Making a set from its item of a workprint.
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2003-2026 Wizzer Works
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

#include "gtest/gtest.h"

#include "mle/mlLoaders.h"
#include "mle/MleLoader.h"
#include "mle/MleLoad.h"
#include "mle/MleDsoLoader.h"
#include "mle/DwpInput.h"
#include "mle/DwpItem.h"
#include "mle/DwpLoad.h"

#include "PropertySet.h"

// The loader of mlLoadDSO.
extern MleDSOLoader g_loader;

MLE_SET_SOURCE(PropertySet,MleSet)

int PropertySet::s_inits = 0;
float PropertySet::s_widthAtInit = 0;
void *PropertySet::s_registeredAtInit = NULL;

void PropertySet::initClass(void)
{
    mleRegisterSetClass(PropertySet,MleSet);
    mleRegisterSetMember(PropertySet,position,MlVector2);
    mleRegisterSetMember(PropertySet,size,MlVector2);
}

void PropertySet::init(void)
{
    s_inits++;
    s_widthAtInit = size[0];
    s_registeredAtInit = MleSet::getInstanceRegistry()->find("whole");
}

void PropertySet::getProperty(MleObject *object, const char *name, unsigned char **value)
{
    if (strcmp("position", name) == 0)
        *((MlVector2 *)value) = ((PropertySet *)object)->getPositionProperty();
    else if (strcmp("size", name) == 0)
        *((MlVector2 *)value) = ((PropertySet *)object)->getSizeProperty();
}

void PropertySet::setProperty(MleObject *object, const char *name, unsigned char *value)
{
    if (strcmp("position", name) == 0)
        ((PropertySet *)object)->setPositionProperty(*((MlVector2 *)value));
    else if (strcmp("size", name) == 0)
        ((PropertySet *)object)->setSizeProperty(*((MlVector2 *)value));
}

namespace {

// The factory of a class that cannot make its set.
MleSet *makeNothing() { return NULL; }

// The libraries that mlLoadDSO loads.
char *g_dsoPath[] = { (char *)LOADERS_DSO_DIR "/", NULL };

class SetLoadingTest : public ::testing::Test
{
  protected:
    static void SetUpTestSuite()
    {
        PropertySet::initClass();
        new MleSetClass("UnmadeSet", makeNothing, "");
    }

    virtual void SetUp()
    {
        PropertySet::s_inits = 0;
        PropertySet::s_widthAtInit = 0;
        PropertySet::s_registeredAtInit = NULL;
        MleDwpInput in;
        ASSERT_EQ(0, in.openFile(LOADERS_TEST_DIR "/Properties.dwp"));
        m_root = MleDwpItem::readAll(&in);
        ASSERT_TRUE(m_root != NULL);
        mlSetWorkprint(m_root);
        mlLoadersInit();
        g_loader.setSearchList(g_dsoPath);
    }

    virtual void TearDown()
    {
        g_loader.setSearchList(NULL);
        mlSetLoader(NULL);
        mlSetWorkprint(NULL);
        delete m_root;
    }

    // The set of a name that was loaded, or NULL.
    void *registered(const char *name)
    {
        return MleSet::getInstanceRegistry()->find(name);
    }

    MleDwpItem *m_root;
};

}

TEST_F(SetLoadingTest, ASetHasItsPropertiesWhenItIsInitialized)
{
    PropertySet *set = (PropertySet *)mlLoadSet("whole");
    ASSERT_TRUE(set != NULL);
    EXPECT_FLOAT_EQ(1.0f, set->position[0]);
    EXPECT_FLOAT_EQ(2.0f, set->position[1]);
    EXPECT_FLOAT_EQ(640.0f, set->size[0]);
    EXPECT_FLOAT_EQ(480.0f, set->size[1]);
    EXPECT_EQ(1, PropertySet::s_inits);
    EXPECT_FLOAT_EQ(640.0f, PropertySet::s_widthAtInit);
    EXPECT_EQ((void *)set, PropertySet::s_registeredAtInit);
    delete set;
}

TEST_F(SetLoadingTest, ASetThatIsLoadedIsReturnedAndNotMadeAgain)
{
    MleSet *set = mlLoadSet("whole");
    ASSERT_TRUE(set != NULL);
    EXPECT_EQ(set, mlLoadSet("whole"));
    EXPECT_EQ(1, PropertySet::s_inits);
    // After it is deleted, the next load makes a set.
    delete set;
    set = mlLoadSet("whole");
    ASSERT_TRUE(set != NULL);
    EXPECT_EQ(2, PropertySet::s_inits);
    delete set;
}

TEST_F(SetLoadingTest, ADeletedSetIsNoLongerRegistered)
{
    MleSet *set = mlLoadSet("whole");
    ASSERT_TRUE(set != NULL);
    EXPECT_EQ((void *)set, registered("whole"));
    delete set;
    EXPECT_TRUE(registered("whole") == NULL);
}

TEST_F(SetLoadingTest, APropertyThatCannotBeSetIsLeftOut)
{
    // A property that the class does not have, one of another type, and one
    // of a type that is not known: the rest is set.
    PropertySet *set = (PropertySet *)mlLoadSet("odd");
    ASSERT_TRUE(set != NULL);
    EXPECT_FLOAT_EQ(0.0f, set->position[0]);
    EXPECT_FLOAT_EQ(8.0f, set->size[0]);
    delete set;
}

// The reader names an item that has no name "NULL".
TEST_F(SetLoadingTest, APropertyWithoutANameIsLeftOut)
{
    PropertySet *set = (PropertySet *)mlLoadSet("nameless");
    ASSERT_TRUE(set != NULL);
    EXPECT_FLOAT_EQ(8.0f, set->size[0]);
    delete set;
}

TEST_F(SetLoadingTest, ASetOfAnUnknownClassIsNotLoaded)
{
    EXPECT_TRUE(mlLoadSet("unknown") == NULL);
    EXPECT_TRUE(registered("unknown") == NULL);
}

TEST_F(SetLoadingTest, ASetWithoutAClassIsNotLoaded)
{
    EXPECT_TRUE(mlLoadSet("classless") == NULL);
}

TEST_F(SetLoadingTest, AClassThatMakesNoSetLoadsNothing)
{
    EXPECT_TRUE(mlLoadSet("unmade") == NULL);
    EXPECT_TRUE(registered("unmade") == NULL);
}

// DsoSet is only in its library. Once loaded, the class stays registered.
TEST_F(SetLoadingTest, AClassIsLoadedFromItsLibrary)
{
    MleSet *set = mlLoadSet("fromLibrary");
    ASSERT_TRUE(set != NULL);
    EXPECT_STREQ("DsoSet", set->getTypeName());
    delete set;
}
