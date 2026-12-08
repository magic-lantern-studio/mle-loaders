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

#include "gtest/gtest.h"

#include "mle/mlLoaders.h"
#include "mle/MleLoader.h"
#include "mle/MleLoad.h"
#include "mle/MleSet.h"
#include "mle/MleTables.h"

// The tables of a title. The loader reads those of the sets (one set); the
// others are here for the Runtime Engine, which refers to them.
MleRTSetEntry mlRTSet[1];
int mlRTSetLength = 1;
int MleRTSetChunk[1];
MleRTPropertyEntry mlRTActorProperties[1];
MleRTPropertyEntry mlRTSetProperties[1];
MleRTActorClassEntry mlRTActorClass[1];
MleRTRoleClassEntry mlRTRoleClass[1];
MleRTGroupClassEntry mlRTGroupClass[1];
MleRTSceneClassEntry mlRTSceneClass[1];
MleRTMediaRefEntry mlRTMediaRef[1];
int mlRTActorPropertyLength = 0;
int mlRTSetPropertyLength = 0;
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
