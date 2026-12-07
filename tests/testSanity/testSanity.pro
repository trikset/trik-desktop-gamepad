QT += testlib gui
CONFIG += testcase

INCLUDEPATH += $$PWD/../.. $$PWD/../../thirdparty/SingleApplication

SOURCES = testSanity.cpp \
    ../../standardStrategy.cpp \
    ../../strategy.cpp

HEADERS += \
    ../../standardStrategy.h \
    ../../strategy.h
