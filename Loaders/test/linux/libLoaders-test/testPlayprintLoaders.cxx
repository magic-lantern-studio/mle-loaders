/**
 * @file testPlayprintLoaders.cxx
 *
 * The loader of the runtime flavor.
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

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "mle/mlLoaders.h"
#include "mle/MleLoader.h"
#include "mle/MleLoad.h"
#include "mle/MleSet.h"
#include "mle/MleTables.h"
#include "mle/MleDirector.h"
#include "mle/ppinput.h"
#include "mle/playprnt.h"

#include "PropertySet.h"

// A set that the tests count: init, and how many there are.
static int g_inits = 0;
static int g_live = 0;

class CountedSet : public PropertySet
{
  public:
    CountedSet() { g_live++; }
    virtual ~CountedSet() { g_live--; }
    virtual void init(void) { g_inits++; }
};

static MleSet *createSet(void) { return new CountedSet; }

MLE_SET_SOURCE(PropertySet,MleSet)

void PropertySet::init(void) {}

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

// The tables of a title. The loader reads those of the sets (one set); the
// others are here for the Runtime Engine, which refers to them.
MleRTSetEntry mlRTSet[1] = { { createSet, NULL } };
int mlRTSetLength = 1;
// The set is the third chunk of the table of contents.
int MleRTSetChunk[1] = { 2 };
MleRTPropertyEntry mlRTActorProperties[1];
MleRTPropertyEntry mlRTSetProperties[] = {
    { MLE_PROPERTY_ENTRY(PropertySet, position) },
    { MLE_PROPERTY_ENTRY(PropertySet, size) },
};
MleRTActorClassEntry mlRTActorClass[1];
MleRTRoleClassEntry mlRTRoleClass[1];
MleRTGroupClassEntry mlRTGroupClass[1];
MleRTSceneClassEntry mlRTSceneClass[1];
MleRTMediaRefEntry mlRTMediaRef[1];
int mlRTActorPropertyLength = 0;
int mlRTSetPropertyLength = 2;
int mlRTActorClassLength = 0;
int mlRTRoleClassLength = 0;
int mlRTGroupClassLength = 0;
int mlRTSceneClassLength = 0;
int mlRTMediaRefLength = 0;
int MleRTGroupChunk[1];
int MleRTSceneChunk[1];
int MleDppBootScene = 0;

TEST(PlayprintLoadersTest, TheLoaderOfSetsByIndexIsInstalled)
{
    mlLoadersInit();
    ASSERT_TRUE(mlGetLoader() != NULL);
    EXPECT_TRUE(mlGetLoader()->loadSetByIndex != NULL);
    EXPECT_TRUE(mlGetLoader()->loadSetByName == NULL);
    mlSetLoader(NULL);
}

TEST(PlayprintLoadersTest, ASetThatWasMadeIsReturned)
{
    mlLoadersInit();
    // The loader does not look into a set that it has made.
    static char made;
    mlRTSet[0].ptr = (MleSet *)&made;
    EXPECT_EQ(mlRTSet[0].ptr, mlLoadSet(0));
    mlRTSet[0].ptr = NULL;
    mlSetLoader(NULL);
}

namespace {

// Sets.dpp is a playprint of the DPP tools (mle-core-mlert, RuntimeTest.dwp):
// where its parts are that the tests damage.
const size_t kSetTocOffset = 0x3c;  // the offset of the set in the TOC
const size_t kGroupChunk = 0x48;    // an actor group
const size_t kSetSize = 0xd0;       // the length of the set chunk
const size_t kSetData = 0xd4;       // its first opcode

std::vector<unsigned char> golden()
{
    std::vector<unsigned char> bytes;
    FILE *file = fopen(LOADERS_TEST_DIR "/Sets.dpp", "rb");
    if (file)
    {
        for (int c; (c = fgetc(file)) != EOF; )
            bytes.push_back((unsigned char)c);
        fclose(file);
    }
    return bytes;
}

void put(std::vector<unsigned char> &bytes, size_t at, unsigned int value)
{
    memcpy(&bytes[at], &value, sizeof(value));
}

class SetChunkTest : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
        g_inits = g_live = 0;
        m_director = new MleDirector();
        memset(m_director, 0, sizeof(MleDirector));
        g_theTitle = m_director;
        mlLoadersInit();
        m_file = ::testing::TempDir() + "loaders-" + std::to_string(getpid()) + ".dpp";
    }

    virtual void TearDown()
    {
        delete mlRTSet[0].ptr;
        mlRTSet[0].ptr = NULL;
        close();
        mlSetLoader(NULL);
        delete m_director;
        g_theTitle = NULL;
        remove(m_file.c_str());
    }

    // Load a playprint with these bytes.
    void open(const std::vector<unsigned char> &bytes)
    {
        close();
        FILE *file = fopen(m_file.c_str(), "wb");
        ASSERT_TRUE(file != NULL);
        fwrite(bytes.data(), 1, bytes.size(), file);
        fclose(file);
        m_director->m_dpp = mlLoadPlayprint(m_file.c_str(), MLE_DPP_FINDPPLE);
        ASSERT_TRUE(m_director->m_dpp != NULL);
    }

    void close()
    {
        if (m_director->m_dpp)
            mlUnloadPlayprint(m_director->m_dpp);
        m_director->m_dpp = NULL;
    }

    // A damaged set chunk makes no set, and leaves none behind.
    void expectNoSet(const std::vector<unsigned char> &bytes)
    {
        open(bytes);
        EXPECT_TRUE(mlLoadSet(0) == NULL);
        EXPECT_TRUE(mlRTSet[0].ptr == NULL);
        EXPECT_EQ(0, g_live);
        EXPECT_EQ(0, g_inits);
    }

    MleDirector *m_director;
    std::string m_file;
};

}

TEST_F(SetChunkTest, ASetIsMadeOnceFromItsChunk)
{
    open(golden());
    CountedSet *set = (CountedSet *)mlLoadSet(0);
    ASSERT_TRUE(set != NULL);
    EXPECT_FLOAT_EQ(1.0f, set->position[0]);
    EXPECT_FLOAT_EQ(2.0f, set->position[1]);
    EXPECT_FLOAT_EQ(640.0f, set->size[0]);
    EXPECT_FLOAT_EQ(480.0f, set->size[1]);
    EXPECT_EQ(set, mlRTSet[0].ptr);
    EXPECT_EQ(set, mlLoadSet(0));
    EXPECT_EQ(1, g_inits);
    EXPECT_EQ(1, g_live);
}

TEST_F(SetChunkTest, ThePositionInThePlayprintIsKept)
{
    open(golden());
    FILE *file = m_director->m_dpp->getFp();
    fseek(file, 16, SEEK_SET);
    EXPECT_TRUE(mlLoadSet(0) != NULL);
    EXPECT_EQ(16, ftell(file));
}

TEST_F(SetChunkTest, AnIdOutOfRangeLoadsNothing)
{
    open(golden());
    EXPECT_TRUE(mlLoadSet(-1) == NULL);
#if defined(MLE_DEBUG)
    // The length of the table is only known in Debug.
    EXPECT_TRUE(mlLoadSet(1) == NULL);
#endif
    EXPECT_EQ(0, g_live);
}

TEST_F(SetChunkTest, AChunkThatIsNotInTheTableOfContentsLoadsNothing)
{
    MleRTSetChunk[0] = 4;
    expectNoSet(golden());
    MleRTSetChunk[0] = 2;
}

TEST_F(SetChunkTest, AChunkOutsideTheFileLoadsNothing)
{
    std::vector<unsigned char> bytes = golden();
    put(bytes, kSetTocOffset, 0x10000);
    expectNoSet(bytes);
}

TEST_F(SetChunkTest, AShortFileLoadsNothing)
{
    std::vector<unsigned char> bytes = golden();
    bytes.resize(kSetData + 8);
    expectNoSet(bytes);
}

TEST_F(SetChunkTest, ADamagedChunkLoadsNothing)
{
    std::vector<unsigned char> bytes = golden();
    put(bytes, kSetSize, 0x7fffffff);       // longer than the file
    expectNoSet(bytes);

    bytes = golden();
    put(bytes, kSetSize, 0);                // empty
    expectNoSet(bytes);

    bytes = golden();
    put(bytes, kSetSize, 7);                // ends in a value, after the set was made
    expectNoSet(bytes);

    bytes = golden();
    bytes[kSetData] = 0xff;                 // not an opcode
    expectNoSet(bytes);

    bytes = golden();
    put(bytes, kSetTocOffset, kGroupChunk); // not a set
    expectNoSet(bytes);
}

TEST_F(SetChunkTest, WithoutAPlayprintNothingIsLoaded)
{
    EXPECT_TRUE(mlLoadSet(0) == NULL);
}

TEST_F(SetChunkTest, WithoutATitleNothingIsLoaded)
{
    g_theTitle = NULL;
    EXPECT_TRUE(mlLoadSet(0) == NULL);
}
