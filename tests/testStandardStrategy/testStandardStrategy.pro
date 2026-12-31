INCLUDEPATH += $$PWD/../../thirdparty/SingleApplication

SOURCES += \
    testStandardStrategy.cpp \
    ../../standardStrategy.cpp \
    ../../accelerateStrategy.cpp \
    ../../strategy.cpp

HEADERS += \
    ../../standardStrategy.h \
    ../../accelerateStrategy.h \
    ../../strategy.h

include(../common.pri)
