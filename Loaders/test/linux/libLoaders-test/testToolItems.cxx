/**
 * @file testToolItems.cxx
 *
 * Items asked of the authoring tool by a rehearsal player. Each reply is a
 * workprint of its own, which belongs to the loader.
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

#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "mle/mlLoaders.h"
#include "mle/MleLoader.h"
#include "mle/DwpInput.h"
#include "mle/DwpItem.h"
#include "mle/DwpLoad.h"
#include "mle/DwpSet.h"
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpMediaRef.h"
#include "mle/player.h"

namespace {

MleDwpItem *read(const char *file)
{
    MleDwpInput in;
    if (in.openFile(file) != 0)
        return NULL;
    return MleDwpItem::readAll(&in);
}

// What the tool was asked for.
std::vector<std::string> g_asked;

// The workprint that the tool replies with: Items.dwp has a group, a scene and
// a media reference, Sets.dwp a set, and Empty.dwp nothing.
const char *g_reply;

MleDwpItem *tool(const char *name)
{
    g_asked.push_back(name);
    return g_reply ? read(g_reply) : NULL;
}

const char *const ITEMS = LOADERS_TEST_DIR "/Items.dwp";
const char *const SETS = LOADERS_TEST_DIR "/Sets.dwp";
const char *const EMPTY = LOADERS_TEST_DIR "/Empty.dwp";

class ToolItemsTest : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
        g_asked.clear();
        g_reply = ITEMS;
        m_title = read(ITEMS);
        ASSERT_TRUE(m_title != NULL);
        mlSetWorkprint(m_title);
        mlLoadersInit();
        m_loader = mlGetLoader();
        mlInitPlayer();
        mlAddGetWorkprintGroup(tool);
        mlAddGetWorkprintScene(tool);
        mlAddGetWorkprintMediaRef(tool);
        mlAddGetWorkprintSet(tool);
    }

    virtual void TearDown()
    {
        mlClosePlayer();
        mlSetLoader(NULL);
        mlSetWorkprint(NULL);
        delete m_title;
    }

    // Ask for each kind of item by its name, and release what is given.
    void askForAll()
    {
        // The record of the requests is not to count as growth.
        g_asked.clear();
        if (MleDwpGroup *group = m_loader->getWorkprintGroup("shared"))
            m_loader->releaseWorkprintGroup(group);
        if (MleDwpScene *scene = m_loader->getWorkprintScene("scene1"))
            m_loader->releaseWorkprintScene(scene);
        if (MleDwpMediaRef *media = m_loader->getWorkprintMediaRef("picture"))
            m_loader->releaseWorkprintMediaRef(media);
    }

    // The growth of the heap over many requests.
    long growth()
    {
        for (int i = 0; i < 3; i++)
            askForAll();
        fflush(stdout);
        long before = (long)mallinfo2().uordblks;
        for (int i = 0; i < 100; i++)
            askForAll();
        fflush(stdout);
        return (long)mallinfo2().uordblks - before;
    }

    MleDwpItem *m_title;
    const MleLoader *m_loader;
};

}

TEST_F(ToolItemsTest, EachKindIsAskedOfTheToolByName)
{
    MleDwpGroup *group = m_loader->getWorkprintGroup("shared");
    MleDwpScene *scene = m_loader->getWorkprintScene("scene1");
    MleDwpMediaRef *media = m_loader->getWorkprintMediaRef("picture");
    ASSERT_TRUE(group && scene && media);
    EXPECT_EQ((std::vector<std::string>{"shared", "scene1", "picture"}), g_asked);

    // The items are those of the replies, not of the title.
    EXPECT_STREQ("shared", group->getName());
    EXPECT_NE((MleDwpItem *)group, m_title->getFirstChild());
    EXPECT_STREQ("scene1", scene->getName());
    EXPECT_STREQ("picture", media->getName());

    // Several replies are held at once, and released in any order.
    m_loader->releaseWorkprintGroup(group);
    EXPECT_STREQ("scene1", scene->getName());
    m_loader->releaseWorkprintMediaRef(media);
    m_loader->releaseWorkprintScene(scene);
}

TEST_F(ToolItemsTest, TheWorkprintOfTheTitleIsKept)
{
    askForAll();
    EXPECT_EQ(m_title, mlGetWorkprint());
}

// A tool that gives only sets: the title keeps the rest.
TEST_F(ToolItemsTest, TheTitleKeepsItsItemsAfterARequestOfTheTool)
{
    mlClearGetWorkprintGroup();
    g_reply = SETS;
    EXPECT_TRUE(m_loader->loadSetByName("noSuchSet") == NULL);
    EXPECT_EQ(1u, g_asked.size());
    EXPECT_TRUE(m_loader->getWorkprintGroup("shared") != NULL);
}

TEST_F(ToolItemsTest, NothingIsKeptOfTheReplies)
{
    EXPECT_LT(growth(), 16384);
}

TEST_F(ToolItemsTest, AReplyWithoutTheItemGivesNothingAndIsNotKept)
{
    g_reply = SETS;
    EXPECT_TRUE(m_loader->getWorkprintGroup("shared") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintScene("scene1") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintMediaRef("picture") == NULL);
    EXPECT_LT(growth(), 16384);
    EXPECT_EQ(m_title, mlGetWorkprint());
}

TEST_F(ToolItemsTest, AnEmptyReplyGivesNothing)
{
    g_reply = EMPTY;
    EXPECT_TRUE(m_loader->getWorkprintGroup("shared") == NULL);
    EXPECT_TRUE(m_loader->loadSetByName("theSet") == NULL);
    EXPECT_LT(growth(), 16384);
}

// No reply: a closed connection, or a reply that could not be read. The item of
// the same name in the workprint of the title is not used instead.
TEST_F(ToolItemsTest, NoReplyGivesNothing)
{
    g_reply = NULL;
    EXPECT_TRUE(m_loader->getWorkprintGroup("shared") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintScene("scene1") == NULL);
    EXPECT_TRUE(m_loader->getWorkprintMediaRef("picture") == NULL);
    EXPECT_TRUE(m_loader->loadSetByName("theSet") == NULL);
    EXPECT_EQ(4u, g_asked.size());
    EXPECT_EQ(m_title, mlGetWorkprint());
}

// A title without a workprint of its own is served by the tool.
TEST_F(ToolItemsTest, TheToolServesATitleWithoutAWorkprint)
{
    mlSetWorkprint(NULL);
    MleDwpGroup *group = m_loader->getWorkprintGroup("shared");
    ASSERT_TRUE(group != NULL);
    m_loader->releaseWorkprintGroup(group);
    EXPECT_TRUE(mlGetWorkprint() == NULL);
}
