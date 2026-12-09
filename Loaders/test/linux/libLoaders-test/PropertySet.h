/**
 * @file PropertySet.h
 *
 * A set with two properties that records what the loader does to it.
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

#ifndef __PROPERTYSET_H_
#define __PROPERTYSET_H_

#include <string.h>

#include "mle/MleSet.h"
#include "mle/MleSetClass.h"
#include "math/vector.h"

class PropertySet : public MleSet
{
    MLE_SET_HEADER(PropertySet);

  public:
    static void getProperty(MleObject *object, const char *name, unsigned char **value);
    static void setProperty(MleObject *object, const char *name, unsigned char *value);

    MLE_SET_PROPERTY(MlVector2, position, getPositionProperty, setPositionProperty)
    MLE_SET_PROPERTY(MlVector2, size, getSizeProperty, setSizeProperty)

    PropertySet() { memset(&position, 0, sizeof(position)); memset(&size, 0, sizeof(size)); }
    virtual void init(void);
    virtual void attach(MleRole *, MleRole *) {}

    // How often init ran, and what the set was when it did.
    static int s_inits;
    static float s_widthAtInit;
    static void *s_registeredAtInit;
};

#endif /* __PROPERTYSET_H_ */
