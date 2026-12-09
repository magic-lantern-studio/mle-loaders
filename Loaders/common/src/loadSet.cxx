/**
 * @file loadSet.cxx
 * @ingroup MleLoaders
 *
 * Makes a set, from its workprint item or from its playprint chunk.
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

// Include System header files.
#include <stdio.h>

// Include Magic Lantern header files.
#include <mle/mlAssert.h>
#include <mle/mlFileio.h>

// Include Magic Lantern Player header files.
#include "mle/MleLoad.h"
#include "mle/MleSet.h"
#include "mle/MleDirector.h"

#include "loaders.h"

#ifdef MLE_DIGITAL_WORKPRINT

#include "mle/MleDso.h"
#include "mle/MleSetClass.h"

// Include Magic Lantern Digital Workprint header files.
#include "mle/DwpSet.h"
#include "mle/DwpProperty.h"

/*
 * This static function is a convenience function to create a
 * Set from a MleDwpSet, the Set workprint item.  It does
 * the work of referring to the Set registry, creating the
 * Set, finding property values and poking them in.
 */
static MleSet *
_mlCreateSet(MleDwpSet *wpi)
{
    /* A set of the workprint has a name and a class. */
    if ( wpi->getName() == NULL || wpi->getType() == NULL )
        return NULL;

    /* Look up Set class. */
    const MleSetClass *sc = MleSetClass::find(wpi->getType());

    if ( sc == NULL )
    {
        /* Try loading the DSO. */
        if ( mlLoadDSO(wpi->getType()) )
        {
            printf("***** ERROR loading DSO for %s.\n",wpi->getType());
            return NULL;
        }

        /* Try to look up the class again. */
        sc = MleSetClass::find(wpi->getType());
    }

    if ( sc == NULL )
        return NULL;

    /* Create the Set. */
    MleSet *set = sc->createInstance();

    if ( set == NULL )
        return NULL;

    /* Register with instance registry. */
    set->registerInstance(wpi->getName());
    
    /* Apply properties. */
    MleDwpItem *prop = wpi->getFirstChild();
    while ( prop )
    {
#if defined(_WINDOWS)
        if ( prop->isa("MleDwpProperty") )
#else
        if ( prop->isa(MleDwpProperty::typeId) )
#endif
            set->poke(((MleDwpProperty *)prop)->getName(),
                &((MleDwpProperty *)prop)->m_data);
        
        prop = prop->getNext();
    }

    return set;
}

// Workprint version of the Set loader (note it takes a string set name).
namespace mlLoaders {

MleSet *
loadSetByName(const char *id)
{
    // There is no set without a name.
    if ( id == NULL )
        return NULL;

    // A set that is loaded is not made again.
    MleSet *loaded = (MleSet *)MleSet::getInstanceRegistry()->find(id);
    if ( loaded != NULL )
        return loaded;

    // Get the workprint item.
    MleDwpSet *wpset = getSet(id);
    if ( wpset == NULL )
    {
        printf("can't find set %s in workprint.\n",id);
        return NULL;
    }

    // Create the Set.
    MleSet *set = _mlCreateSet(wpset);
    if(! set)
    {
        printf("error creating %s, a set of type %s.\n",
            wpset->getName(), wpset->getType());
        // release the workprint
        releaseSet(wpset);
        return NULL;
    }

    // Run the initialization function.
    set->init();

    // Put the set in the registry.
    set->registerInstance(wpset->getName());

    // Release the workprint.
    releaseSet(wpset);

    // and return the set.
    return set;
}

}

#endif /* MLE_DIGITAL_WORKPRINT */
#ifdef MLE_DIGITAL_PLAYPRINT

// Include Magic Lantern Runtime Engine header files.
#include "mle/MleActorGC.h"
#include "mle/MleTables.h"

// Include Digital Playprint header files.
#include "mle/ppinput.h"


// Returns FALSE if the Set chunk is missing or damaged.
static int
_mlCreateSet(int id)
{
    unsigned char *setChunk, *tmpSetChunk;
    unsigned int setChunkLength;
    FILE *ppFilePtr;
    long curFileOffset;

    /*
     * There is no Set without a playprint to read it from.
     */
    if (g_theTitle == NULL || g_theTitle->m_dpp == NULL)
        return FALSE;
    ppFilePtr = g_theTitle->m_dpp->getFp();
    if (ppFilePtr == NULL)
        return FALSE;

    /*
     * Save the current position of the playprint.
     */
    curFileOffset = mlFTell(ppFilePtr);

    /*
     * Read the Set chunk.
     */
    setChunk = mlReadPlayprintChunk(MleRTSetChunk[id], &setChunkLength);
    int ok = (setChunk != NULL);

    /*
     * Interpret the Set chunk, create the Set, initialize its property
     * values if any.
     */
    if (ok)
    {
        tmpSetChunk = setChunk;
        unsigned char *&setChunkRef = tmpSetChunk;
        ok = parseStream(setChunkRef, setChunk, setChunk + setChunkLength,
            MLE_CHUNK_SET);
        delete [] setChunk;
    }

    /*
     * Restore the current position of the playprint.
     */
    mlFSeek(ppFilePtr, curFileOffset, SEEK_SET);
    return ok;
}


// This is the run-time version of the Set loader/creator.
// Returns NULL if there is no playprint, or the Set chunk is missing or
// damaged, or does not make the Set.
namespace mlLoaders {

MleSet *
loadSetByIndex(int id)
{
    if (! _ML_IN_TABLE(id, mlRTSetLength))
        return NULL;

    if (! mlRTSet[id].ptr)
    {
        // Find the Set chunk in the playprint, create the Set,
        // and initialize the Set property values.
        if (! _mlCreateSet(id) || ! mlRTSet[id].ptr)
            return NULL;

        // Run the initialization function.
        (mlRTSet[id].ptr)->init();
    }

    return mlRTSet[id].ptr;
}

}

#endif /* MLE_DIGITAL_PLAYPRINT */
