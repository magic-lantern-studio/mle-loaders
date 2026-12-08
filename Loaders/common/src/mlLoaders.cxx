/**
 * @file mlLoaders.cxx
 * @ingroup MleLoaders
 *
 * Installs the loaders in the Runtime Engine.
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

#include <stddef.h>

#include "mle/mlLoaders.h"
#ifdef MLE_DIGITAL_WORKPRINT
#include "mle/DwpMediaRef.h"
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpSet.h"
#endif /* MLE_DIGITAL_WORKPRINT */

#include "loaders.h"

static const MleLoader g_loaders = {
#ifdef MLE_DIGITAL_WORKPRINT
    mlLoaders::getGroup, mlLoaders::releaseGroup,
    mlLoaders::getScene, mlLoaders::releaseScene,
    mlLoaders::getMediaRef, mlLoaders::releaseMediaRef,
    mlLoaders::loadSetByName,
#else
    NULL, NULL, NULL, NULL, NULL, NULL, NULL,
#endif /* MLE_DIGITAL_WORKPRINT */
#ifdef MLE_DIGITAL_PLAYPRINT
    mlLoaders::loadSetByIndex
#else
    NULL
#endif /* MLE_DIGITAL_PLAYPRINT */
};

void mlLoadersInit()
{
    mlSetLoader(&g_loaders);
}
