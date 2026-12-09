/**
 * @file loadDwp.cxx
 * @ingroup MleLoaders
 *
 * Finds the items of a Digital Workprint, and releases them after use.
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

// Include system header files.
#include <stdio.h>

// Include Digital Workprint header files.
#include "mle/DwpItem.h"
#include "mle/DwpDSOFile.h"
#include "mle/DwpSet.h"
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpMediaRef.h"
#include "mle/DwpFinder.h"
#include "mle/DwpLoad.h"

// Include Magic Lantern Runtime Engine header files.
#include "mle/MleRuntime.h"
#ifdef MLE_REHEARSAL
#include "mle/player.h"
#endif /* MLE_REHEARSAL */

#include "loaders.h"

// Where an item comes from. In a rehearsal player with a callback for the kind
// of item, the authoring tool gives a workprint for each request, which belongs
// to the loader. Otherwise the item is found in the workprint of the title,
// which a request of the tool leaves alone.
#ifdef MLE_REHEARSAL
#define FROM_TOOL(kind) \
    (mlGetPlayer() != nullptr && mlGetPlayer()->sendGetWorkprint##kind != nullptr)
#else
#define FROM_TOOL(kind) false
#endif /* MLE_REHEARSAL */

// Delete the workprint that holds an item.
static void deleteWorkprint(MleDwpItem *item)
{
    while ( item->getParent() )
        item = item->getParent();
    delete item;
}

// Find an item in a workprint. A workprint of the tool without the item is
// deleted here, as there is nothing to release it with.
static MleDwpItem *findItem(MleDwpFinder &finder, MleDwpItem *workprint,
    bool fromTool)
{
    if ( workprint == NULL )
        return NULL;

    MleDwpItem *found = finder.find(workprint);
    if ( found == NULL && fromTool )
        deleteWorkprint(workprint);
    return found;
}

namespace mlLoaders {

MleDwpGroup *getGroup(const char *id)
{
    if ( id == NULL )
        return NULL;

    bool fromTool = FROM_TOOL(Group);
    MleDwpItem *workprint = mlGetWorkprint();
#ifdef MLE_REHEARSAL
    if ( fromTool )
        workprint = mlGetWorkprintGroup(id);
#endif /* MLE_REHEARSAL */

#if defined(_WINDOWS)
    MleDwpFinder finder("MleDwpGroup",id,0);
#else
    MleDwpFinder finder(MleDwpGroup::typeId,id,0);
#endif
    return (MleDwpGroup *)findItem(finder, workprint, fromTool);
}

void releaseGroup(MleDwpItem *group)
{
    if ( FROM_TOOL(Group) )
        deleteWorkprint(group);
}

MleDwpScene *getScene(const char *id)
{
    if ( id == NULL )
        return NULL;

    bool fromTool = FROM_TOOL(Scene);
    MleDwpItem *workprint = mlGetWorkprint();
#ifdef MLE_REHEARSAL
    if ( fromTool )
        workprint = mlGetWorkprintScene(id);
#endif /* MLE_REHEARSAL */

#if defined(_WINDOWS)
    MleDwpFinder finder("MleDwpScene",id,0);
#else
    MleDwpFinder finder(MleDwpScene::typeId,id,0);
#endif
    return (MleDwpScene *)findItem(finder, workprint, fromTool);
}

void releaseScene(MleDwpItem *scene)
{
    if ( FROM_TOOL(Scene) )
        deleteWorkprint(scene);
}

MleDwpMediaRef *getMediaRef(const char *id)
{
    if ( id == NULL )
        return NULL;

    bool fromTool = FROM_TOOL(MediaRef);
    MleDwpItem *workprint = mlGetWorkprint();
#ifdef MLE_REHEARSAL
    if ( fromTool )
        workprint = mlGetWorkprintMediaRef(id);
#endif /* MLE_REHEARSAL */

#if defined(_WINDOWS)
    MleDwpFinder finder("MleDwpMediaRef",id,0);
#else
    MleDwpFinder finder(MleDwpMediaRef::typeId,id,0);
#endif
    return (MleDwpMediaRef *)findItem(finder, workprint, fromTool);
}

void releaseMediaRef(MleDwpMediaRef *mediaRef)
{
    if ( FROM_TOOL(MediaRef) )
        deleteWorkprint(mediaRef);
}

MleDwpSet *getSet(const char *id)
{
    if ( id == NULL )
        return NULL;

    bool fromTool = FROM_TOOL(Set);
    MleDwpItem *workprint = mlGetWorkprint();
#ifdef MLE_REHEARSAL
    if ( fromTool )
        workprint = mlGetWorkprintSet(id);
#endif /* MLE_REHEARSAL */

#if defined(_WINDOWS)
    MleDwpFinder finder("MleDwpSet",id,0);
#else
    MleDwpFinder finder(MleDwpSet::typeId,id,0);
#endif
    return (MleDwpSet *)findItem(finder, workprint, fromTool);
}

void releaseSet(MleDwpItem *set)
{
    if ( FROM_TOOL(Set) )
        deleteWorkprint(set);
}

}
