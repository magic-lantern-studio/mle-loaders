/**
 * @file testWorkprintLoaders.cxx
 *
 * The loaders of the rehearsal and inventor flavors.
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

#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "gtest/gtest.h"

#include "mle/mlLoaders.h"
#include "mle/MleLoader.h"
#include "mle/MleLoad.h"
#include "mle/MleSet.h"
#include "mle/MleSetClass.h"
#include "mle/Dwp.h"
#include "mle/DwpInput.h"
#include "mle/DwpItem.h"
#include "mle/DwpLoad.h"
#ifdef MLE_REHEARSAL
#include "mle/player.h"
#endif

namespace {

int g_inits = 0;

class PlainSet : public MleSet
{
    MLE_SET_HEADER(PlainSet);

  public:
    virtual void init(void) { g_inits++; }
    virtual void attach(MleRole *, MleRole *) {}
};

MLE_SET_SOURCE(PlainSet,MleSet)

void PlainSet::initClass(void)
{
    mleRegisterSetClass(PlainSet,MleSet);
}

MleDwpItem *readWorkprint()
{
    MleDwpInput in;
    if (in.openFile(LOADERS_TEST_DIR "/Sets.dwp") != 0)
        return NULL;
    return MleDwpItem::readAll(&in);
}

// The datatypes of the workprint are registered once in the program.
class DwpEnvironment : public ::testing::Environment
{
    virtual void SetUp() { mleDwpInit(); }
};
::testing::Environment *const g_dwp =
    ::testing::AddGlobalTestEnvironment(new DwpEnvironment);

class WorkprintLoadersTest : public ::testing::Test
{
  protected:
    static void SetUpTestSuite()
    {
        PlainSet::initClass();
    }

    virtual void SetUp()
    {
        g_inits = 0;
        m_root = readWorkprint();
        ASSERT_TRUE(m_root != NULL);
        mlSetWorkprint(m_root);
        mlLoadersInit();
    }

    virtual void TearDown()
    {
        delete (MleSet *)MleSet::getInstanceRegistry()->find("theSet");
        mlSetLoader(NULL);
        mlSetWorkprint(NULL);
        delete m_root;
    }

    MleDwpItem *m_root;
};

}

TEST_F(WorkprintLoadersTest, ASetIsLoadedByNameFromTheWorkprintOfTheTitle)
{
    MleSet *set = mlLoadSet("theSet");
    ASSERT_TRUE(set != NULL);
    EXPECT_EQ(1, g_inits);
    EXPECT_EQ((void *)set, MleSet::getInstanceRegistry()->find("theSet"));
    // The workprint is the title's: it is left alone.
    EXPECT_EQ(m_root, mlGetWorkprint());
}

TEST_F(WorkprintLoadersTest, ASetThatIsNotInTheWorkprintIsNotLoaded)
{
    EXPECT_TRUE(mlLoadSet("noSuchSet") == NULL);
    EXPECT_TRUE(mlLoadSet((const char *)NULL) == NULL);
    EXPECT_EQ(m_root, mlGetWorkprint());
}

TEST_F(WorkprintLoadersTest, WithNoWorkprintNothingIsLoaded)
{
    mlSetWorkprint(NULL);
    EXPECT_TRUE(mlLoadSet("theSet") == NULL);
    EXPECT_TRUE(mlLoadGroup("group1") == NULL);
    EXPECT_TRUE(mlLoadScene("scene1") == NULL);
}

#ifdef MLE_REHEARSAL

namespace {

int g_requests = 0;

// The tool gives a workprint for each request, which the loader deletes.
MleDwpItem *giveWorkprint(const char *)
{
    g_requests++;
    return readWorkprint();
}

MleDwpItem *giveNothing(const char *)
{
    g_requests++;
    return NULL;
}

class ToolLoadersTest : public WorkprintLoadersTest
{
  protected:
    virtual void SetUp()
    {
        WorkprintLoadersTest::SetUp();
        g_requests = 0;
        mlInitPlayer();
        mlAddGetWorkprintSet(giveWorkprint);
    }

    virtual void TearDown()
    {
        mlClosePlayer();
        WorkprintLoadersTest::TearDown();
    }

    // The growth of the heap over many requests for a set.
    long growthOf(const char *name)
    {
        for (int i = 0; i < 3; i++)
            delete mlLoadSet(name);
        fflush(stdout);
        long before = (long)mallinfo2().uordblks;
        for (int i = 0; i < 100; i++)
            delete mlLoadSet(name);
        fflush(stdout);
        return (long)mallinfo2().uordblks - before;
    }
};

}

TEST_F(ToolLoadersTest, ASetIsAskedOfTheToolAndItsWorkprintReleased)
{
    EXPECT_TRUE(mlLoadSet("theSet") != NULL);
    EXPECT_EQ(1, g_requests);
    EXPECT_TRUE(mlGetWorkprint() == NULL);
}

TEST_F(ToolLoadersTest, ASetThatIsLoadedIsNotAskedOfTheToolAgain)
{
    MleSet *set = mlLoadSet("theSet");
    EXPECT_EQ(set, mlLoadSet("theSet"));
    EXPECT_EQ(1, g_requests);
}

TEST_F(ToolLoadersTest, NothingIsKeptOfTheWorkprintsOfTheTool)
{
    EXPECT_LT(growthOf("theSet"), 16384);
    EXPECT_LT(growthOf("noSuchSet"), 16384);
}

TEST_F(ToolLoadersTest, AToolThatGivesNothingLoadsNothing)
{
    mlAddGetWorkprintSet(giveNothing);
    EXPECT_TRUE(mlLoadSet("theSet") == NULL);
    EXPECT_EQ(1, g_requests);
}

#endif /* MLE_REHEARSAL */
