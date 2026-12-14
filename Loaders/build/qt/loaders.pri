# Settings shared by the Qt builds of the loader libraries, one of each flavor
# of the Magic Lantern engine. A project sets MLE_FLAVOR (runtime, rehearsal or
# inventor) before including this file. Build and install mle-core-util,
# mle-core-math, mle-core-dwp and mle-core-mlert first.

TEMPLATE = lib
TARGET = mlloaders

QT += widgets

CONFIG += c++11
VERSION = 1.0.0

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# These loaders are for the Qt variant of the Runtime Engine.
DEFINES += \
    MLE_QT \
    MLE_INTERNAL \
    MLE_NOT_UTIL_DLL \
    MLE_NOT_DWP_DLL \
    MLE_NOT_RUNTIME_DLL

# The Debug library is named with a "d".
CONFIG(debug, debug|release) {
    TARGET = $${TARGET}d
    DEFINES += MLE_DEBUG
}

# MLE_ROOT, /opt/MagicLantern if not set, has the headers of the other
# libraries and takes the install.
MLE_ROOT = $$(MLE_ROOT)
isEmpty(MLE_ROOT): MLE_ROOT = /opt/MagicLantern

COMMON = $$PWD/../../common

INCLUDEPATH += $$COMMON/include $$MLE_ROOT/include /usr/local/include

SOURCES += \
    $$COMMON/src/loadSet.cxx \
    $$COMMON/src/mlLoaders.cxx

# The playprint loaders do not read workprints.
!equals(MLE_FLAVOR, runtime): SOURCES += $$COMMON/src/loadDwp.cxx

HEADERS += $$COMMON/include/mle/mlLoaders.h

macx {
    # Set the LFLAGS so that dynamic libraries behave like Linux DSOs.
    QMAKE_LFLAGS += -undefined suppress -flat_namespace
}

# Default rules for deployment, into MLE_ROOT.
unix {
    target.path = $$MLE_ROOT/lib/$$MLE_FLAVOR
    headers.path = $$MLE_ROOT/include/mle
    headers.files = $$HEADERS
    INSTALLS += target headers
}
