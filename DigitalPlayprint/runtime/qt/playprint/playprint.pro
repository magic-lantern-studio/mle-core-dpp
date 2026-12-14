QT -= gui

TEMPLATE = lib
DEFINES += PLAYPRINT_LIBRARY

# The Debug library is named libplayprintd, so that both can be installed.
TARGET = playprint
CONFIG(debug, debug|release) {
    TARGET = playprintd
    DEFINES += MLE_DEBUG DEBUG
}
VERSION = 1.0.0

CONFIG += c++11

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

DEFINES += MLE_NOT_UTIL_DLL MLE_NOT_MATH_DLL MLE_NOT_DWP_DLL

# MLE_ROOT, /opt/MagicLantern if not set, has the other libraries and takes
# the install.
MLE_ROOT = $$(MLE_ROOT)
isEmpty(MLE_ROOT): MLE_ROOT = /opt/MagicLantern

INCLUDEPATH += $$PWD/../../common/include $$PWD/../../linux/include $$MLE_ROOT/include

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    $$PWD/../../common/src/agchk.cxx \
    $$PWD/../../common/src/chkfile.cxx \
    $$PWD/../../common/src/chktable.cxx \
    $$PWD/../../common/src/mrefchk.cxx \
    $$PWD/../../common/src/playprnt.c \
    $$PWD/../../common/src/pp.cxx \
    $$PWD/../../common/src/ppinput.cxx \
    $$PWD/../../common/src/ppoutput.cxx \
    $$PWD/../../common/src/scenechk.cxx

HEADERS += \
    $$PWD/../../common/include/mle/agchk.h \
    $$PWD/../../common/include/mle/chkfile.h \
    $$PWD/../../common/include/mle/chktable.h \
    $$PWD/../../common/include/mle/chunk.h \
    $$PWD/../../common/include/mle/mrefchk.h \
    $$PWD/../../common/include/mle/playprnt.h \
    $$PWD/../../common/include/mle/pp.h \
    $$PWD/../../common/include/mle/ppinput.h \
    $$PWD/../../common/include/mle/ppoutput.h \
    $$PWD/../../common/include/mle/scenechk.h

# As in the CMake build, the library records no dependency on the other Magic
# Lantern libraries: a program links with all that it needs.
# Make the static library too, from the objects of the shared one.
unix {
    STATIC_LIB = lib$${TARGET}.a
    QMAKE_POST_LINK = $(DEL_FILE) $$STATIC_LIB && $(AR) $$STATIC_LIB $(OBJECTS)
    QMAKE_CLEAN += $$STATIC_LIB
}

# Default rules for deployment, into MLE_ROOT.
unix {
    target.path = $$MLE_ROOT/lib
    staticlib.path = $$MLE_ROOT/lib
    staticlib.files = $$OUT_PWD/$$STATIC_LIB
    staticlib.CONFIG += no_check_exist
    headers.path = $$MLE_ROOT/include/mle
    headers.files = $$HEADERS
    INSTALLS += target staticlib headers
}
