QT += testlib gui
CONFIG += testcase

INCLUDEPATH += $$PWD/../.. $$PWD/../../thirdparty/SingleApplication

SOURCES = testSanity.cpp \
    ../../standardStrategy.cpp \
    ../../accelerateStrategy.cpp \
    ../../strategy.cpp

HEADERS += \
    ../../standardStrategy.h \
    ../../accelerateStrategy.h \
    ../../strategy.h
