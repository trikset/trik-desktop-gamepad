TARGET = testConnectionManager
CONFIG += testcase
QT += testlib network
INCLUDEPATH += $$PWD/../..
QMAKE_TEST_ENV = QT_QPA_PLATFORM=offscreen
SOURCES += \
    ../../connectionManager.cpp \
    testConnectionManager.cpp
HEADERS += \
    ../../connectionManager.h