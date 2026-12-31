INCLUDEPATH += $$PWD/../../thirdparty/SingleApplication

SOURCES += \
    testAccelerateStrategy.cpp \
    ../../accelerateStrategy.cpp \
    ../../standardStrategy.cpp \
    ../../strategy.cpp

HEADERS += \
    ../../accelerateStrategy.h \
    ../../standardStrategy.h \
    ../../strategy.h

include(../common.pri)
