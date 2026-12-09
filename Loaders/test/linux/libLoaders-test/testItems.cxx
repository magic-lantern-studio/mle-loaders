/**
 * @file testItems.cxx
 *
 * Finding the items of the workprint of the title, with no authoring tool:
 * the inventor variant, and a rehearsal title that has no callbacks.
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
#include "mle/MleGroup.h"
#include "mle/MleGroupClass.h"
#include "mle/MleScene.h"
#include "mle/MleSceneClass.h"
#include "mle/DwpInput.h"
#include "mle/DwpItem.h"
#include "mle/DwpLoad.h"
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpMediaRef.h"
#ifdef MLE_REHEARSAL
#include "mle/player.h"
#endif

namespace {

MleGroup *createGroup() { return new MleGroup; }
MleScene *createScene() { return new MleScene; }

class ItemsTest : public ::testing::Test
{
  protected:
    static void SetUpTestSuite()
    {
        // Registered for the life of the program.
        static MleGroupClass *group = new MleGroupClass("MleGroup", createGroup, "");
        static MleSceneClass *scene = new MleSceneClass("MleScene", createScene, "");
        (void)group;
        (void)scene;
    }

    virtual void SetUp()
    {
        MleDwpInput in;
        ASSERT_EQ(0, in.openFile(LOADERS_TEST_DIR "/Items.dwp"));
        m_root = MleDwpItem::readAll(&in);
        ASSERT_TRUE(m_root != NULL);
        mlSetWorkprint(m_root);
        mlLoadersInit();
        m_loader = mlGetLoader();
    }

    virtual void TearDown()
    {
        MleScene::clearCurrentScene();
        mlSetLoader(NULL);
        mlSetWorkprint(NULL);
        delete m_root;
    }

    MleDwpItem *m_root;
    const MleLoader *m_loader;
};

}

TEST_F(ItemsTest, AnItemIsFoundByItsName)
{
    MleDwpGroup *group = m_loader->getWorkprintGroup("shared");
    ASSERT_TRUE(group != NULL);
    EXPECT_STREQ("shared", group->getName());
    EXPECT_STREQ("MleDwpGroup", group->getTypeName());

    MleDwpScene *scene = m_loader->getWorkprintScene("scene1");
    ASSERT_TRUE(scene != NULL);
    EXPECT_STREQ("scene1", scene->getName());

    MleDwpMediaRef *media = m_loader->getWorkprintMediaRef("picture");
    ASSERT_TRUE(media != NULL);
    EXPECT_STREQ("picture", media->getName());
}

TEST_F(ItemsTest, AnItemThatIsNotThereIsNotFound)
{
    EXPECT_TRUE(m_loader->getWorkprintGroup("noSuchItem") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintScene("noSuchItem") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintMediaRef("noSuchItem") == NULL);
    EXPECT_EQ(m_root, mlGetWorkprint());
}

TEST_F(ItemsTest, AnItemOfAnotherKindIsNotFound)
{
    EXPECT_TRUE(m_loader->getWorkprintGroup("scene1") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintScene("shared") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintMediaRef("shared") == NULL);
}

TEST_F(ItemsTest, WithoutANameNothingIsFound)
{
    EXPECT_TRUE(m_loader->getWorkprintGroup(NULL) == NULL);
    EXPECT_TRUE(m_loader->getWorkprintScene(NULL) == NULL);
    EXPECT_TRUE(m_loader->getWorkprintMediaRef(NULL) == NULL);
}

TEST_F(ItemsTest, WithoutAWorkprintNothingIsFound)
{
    mlSetWorkprint(NULL);
    EXPECT_TRUE(m_loader->getWorkprintGroup("shared") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintScene("scene1") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintMediaRef("picture") == NULL);
}

TEST_F(ItemsTest, ReleasingAnItemLeavesTheWorkprintOfTheTitle)
{
    MleDwpGroup *group = m_loader->getWorkprintGroup("shared");
    MleDwpScene *scene = m_loader->getWorkprintScene("scene1");
    MleDwpMediaRef *media = m_loader->getWorkprintMediaRef("picture");
    ASSERT_TRUE(group && scene && media);
    m_loader->releaseWorkprintGroup(group);
    m_loader->releaseWorkprintScene(scene);
    m_loader->releaseWorkprintMediaRef(media);
    EXPECT_EQ(m_root, mlGetWorkprint());
    EXPECT_EQ(group, m_loader->getWorkprintGroup("shared"));
    EXPECT_EQ(scene, m_loader->getWorkprintScene("scene1"));
    EXPECT_EQ(media, m_loader->getWorkprintMediaRef("picture"));
}

// The scene refers to a group that is defined outside it, which the Runtime
// Engine asks the loader for.
TEST_F(ItemsTest, AGroupThatASceneRefersToIsLoaded)
{
    MleScene *scene = mlLoadScene("scene1");
    ASSERT_TRUE(scene != NULL);
    ASSERT_EQ(1, scene->getSize());
    EXPECT_STREQ("shared", (*scene)[0]->getName());
    EXPECT_EQ(m_root, mlGetWorkprint());
    delete scene;
}

#ifdef MLE_REHEARSAL
// A tool that gives only sets: the other items are those of the title.
TEST_F(ItemsTest, AKindWithoutACallbackIsFoundInTheWorkprintOfTheTitle)
{
    mlInitPlayer();
    mlAddGetWorkprintSet([](const char *) -> MleDwpItem * { return NULL; });
    MleDwpGroup *group = m_loader->getWorkprintGroup("shared");
    EXPECT_TRUE(group != NULL);
    if (group)
        m_loader->releaseWorkprintGroup(group);
    EXPECT_EQ(m_root, mlGetWorkprint());
    mlClosePlayer();
}
#endif /* MLE_REHEARSAL */
