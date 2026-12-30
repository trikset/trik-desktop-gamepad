QT += testlib
CONFIG += testcase

INCLUDEPATH += $$PWD/../..

SOURCES += \
    testMjpegParser.cpp \
    $$PWD/../../mjpegParser.cpp

HEADERS += \
    $$PWD/../../mjpegParser.h
