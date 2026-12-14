# As in the CMake build, dumpmedia is linked statically.
CONFIG += static_tool

include(../tool.pri)

SOURCES += \
    $$PWD/../../common/src/dumpmedia/dumpmedia.cpp
