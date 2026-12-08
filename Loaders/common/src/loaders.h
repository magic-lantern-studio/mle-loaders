/**
 * @file loaders.h
 * @ingroup MleLoaders
 *
 * The functions that make up the loader table. Not installed.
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

#ifndef __LOADERS_H_
#define __LOADERS_H_

#include "mle/MleLoader.h"

class MleDwpSet;

namespace mlLoaders {

#ifdef MLE_DIGITAL_WORKPRINT
MleDwpGroup *getGroup(const char *name);
MleDwpScene *getScene(const char *name);
MleDwpMediaRef *getMediaRef(const char *name);
MleDwpSet *getSet(const char *name);
void releaseGroup(MleDwpItem *group);
void releaseScene(MleDwpItem *scene);
void releaseMediaRef(MleDwpMediaRef *mediaRef);
void releaseSet(MleDwpItem *set);
MleSet *loadSetByName(const char *name);
#endif /* MLE_DIGITAL_WORKPRINT */

#ifdef MLE_DIGITAL_PLAYPRINT
MleSet *loadSetByIndex(int index);
#endif /* MLE_DIGITAL_PLAYPRINT */

}

#endif /* __LOADERS_H_ */
