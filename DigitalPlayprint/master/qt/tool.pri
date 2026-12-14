# Settings shared by the Digital Playprint tools. Build and install the Magic
# Lantern libraries, among them DPP.pro, playprint.pro and DPPGen.pro of this
# repository, before building a tool.

QT -= gui

CONFIG += c++11 console
CONFIG -= app_bundle

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

DEFINES += MLE_NOT_UTIL_DLL MLE_NOT_MATH_DLL MLE_NOT_DWP_DLL MLE_NOT_DPP_DLL

# A Debug tool links the Debug libraries, which are named with a "d".
CONFIG(debug, debug|release) {
    DEFINES += MLE_DEBUG DEBUG
    LIB_SUFFIX = d
}

# MLE_ROOT, /opt/MagicLantern if not set, has the libraries and takes the
# install.
MLE_ROOT = $$(MLE_ROOT)
isEmpty(MLE_ROOT): MLE_ROOT = /opt/MagicLantern

INCLUDEPATH += $$PWD/../common/include $$PWD/../../runtime/common/include $$MLE_ROOT/include

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

# The Magic Lantern libraries, each one ahead of those that it uses.
MLE_LIBS = DPPGen dpp dwp playprint mlmath mlutil

# A tool with CONFIG += static_tool links the static libraries.
static_tool {
    for(lib, MLE_LIBS): LIBS += $$MLE_ROOT/lib/lib$${lib}$${LIB_SUFFIX}.a
} else {
    LIBS += -L$$MLE_ROOT/lib
    for(lib, MLE_LIBS): LIBS += -l$${lib}$${LIB_SUFFIX}
    unix: QMAKE_RPATHDIR += $$MLE_ROOT/lib
}
unix:!macx: LIBS += -ldl

# Default rules for deployment, into MLE_ROOT.
unix {
    target.path = $$MLE_ROOT/bin
    INSTALLS += target
}
