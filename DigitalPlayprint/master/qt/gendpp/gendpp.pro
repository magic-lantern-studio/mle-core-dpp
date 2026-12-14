include(../tool.pri)

# The Python that python3-config describes, 3.8 or later.
QMAKE_CXXFLAGS += $$system(python3-config --includes)
LIBS += $$system(python3-config --ldflags --embed)

SOURCES += \
        $$PWD/../../common/src/layout/DppLayoutManager.cpp \
        $$PWD/../../common/src/layout/gencode.cpp \
        $$PWD/../../common/src/layout/pymain.cpp \
        $$PWD/../../common/src/layout/dppmodule.cpp

HEADERS += \
        $$PWD/../../common/src/layout/DppLayoutManager.h

copydata.commands = $(COPY_DIR) \"$$PWD/test\" \"$$OUT_PWD\"
first.depends = $(first) copydata
export(first.depends)
export(copydata.commands)
QMAKE_EXTRA_TARGETS += first copydata

DISTFILES += \
    test/dpptest.py
