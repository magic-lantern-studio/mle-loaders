# Overview

The **loaders** of [Magic Lantern](https://github.com/magic-lantern-studio) bring the parts of a title into the [Runtime Engine](https://magic-lantern-studio.github.io/mle-core-mlert/). The engine has no loader of its own: a title installs these before it loads anything. These pages describe the public header of [mle-loaders](https://github.com/magic-lantern-studio/mle-loaders), installed in `$MLE_ROOT/include/mle`.

The API is one function, mlLoadersInit(), declared in mlLoaders.h. It installs the loaders in the engine:

~~~~{.cpp}
#include "mle/mlLoaders.h"

mlLoadersInit();   // before the title loads anything
~~~~

## Flavors

The library, `libmlloaders`, is a shared library built for each flavor of the engine, and installed in `$MLE_ROOT/lib/<flavor>` (a Debug build is `libmlloadersd`). The header is the same for all of them; what mlLoadersInit() installs is not.

| Flavor | Loads from | The loaders get |
|--------|------------|-----------------|
| runtime | a [Digital Playprint](https://magic-lantern-studio.github.io/mle-core-dpp/) | sets, by index |
| rehearsal | a [Digital Workprint](https://magic-lantern-studio.github.io/mle-core-dwp/), or the authoring tool | groups, scenes, media references and sets, by name |
| inventor | a [Digital Workprint](https://magic-lantern-studio.github.io/mle-core-dwp/) | groups, scenes, media references and sets, by name |

In a rehearsal player, an item of a kind that has a callback to the authoring tool is asked of the tool. One with no callback is found in the workprint of the title (mlSetWorkprint()).

## Unix manual pages

The same reference is available as section 3 manual pages: [download loaders-man-pages.tar.gz](loaders-man-pages.tar.gz). To read them:

~~~~{.sh}
mkdir -p loaders-man && tar -xzf loaders-man-pages.tar.gz -C loaders-man
man -M "$PWD/loaders-man" mlLoadersInit
~~~~
