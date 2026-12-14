QT -= gui

TEMPLATE = lib
DEFINES += DPPGEN_LIBRARY

# The Debug library is named libDPPGend, so that both can be installed.
TARGET = DPPGen
CONFIG(debug, debug|release) {
    TARGET = DPPGend
    DEFINES += MLE_DEBUG DEBUG
}
VERSION = 1.0.0

CONFIG += c++11

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

DEFINES += MLE_NOT_UTIL_DLL MLE_NOT_MATH_DLL MLE_NOT_DWP_DLL MLE_NOT_DPP_DLL

# MLE_ROOT, /opt/MagicLantern if not set, has the other libraries and takes
# the install.
MLE_ROOT = $$(MLE_ROOT)
isEmpty(MLE_ROOT): MLE_ROOT = /opt/MagicLantern

INCLUDEPATH += $$PWD/../../common/include $$PWD/../../linux/include $$MLE_ROOT/include

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
        $$PWD/../../common/src/DPPGenerator/DppGenCode.cpp \
        $$PWD/../../common/src/DPPGenerator/DppGenMakefile.cpp \
        $$PWD/../../common/src/DPPGenerator/DppGenAnt.cpp

HEADERS += \
        $$PWD/../../common/include/mle/DppGenCode.h \
        $$PWD/../../common/include/mle/DppGenMakefile.h \
        $$PWD/../../common/include/mle/DppGenAnt.h

TEMPLATES = \
        $$PWD/../../common/src/DPPGenerator/TitleCppCode.tmpl \
        $$PWD/../../common/src/DPPGenerator/TitleJavaCode.tmpl \
        $$PWD/../../common/src/DPPGenerator/TitleMakefile.tmpl \
        $$PWD/../../common/src/DPPGenerator/TitleAnt.tmpl \
        $$PWD/../../common/src/layout/TOCCppGlobals.tmpl \
        $$PWD/../../common/src/layout/TOCJavaGlobals.tmpl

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
    # The generators look for their templates in $MLE_ROOT/lib64.
    templates.path = $$MLE_ROOT/lib64
    templates.files = $$TEMPLATES
    INSTALLS += target staticlib headers templates
}
