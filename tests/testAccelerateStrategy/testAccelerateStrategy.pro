TARGET = testAccelerateStrategy
CONFIG += testcase
QT += testlib
INCLUDEPATH += $$PWD/../..
QMAKE_TEST_ENV = QT_QPA_PLATFORM=offscreen
SOURCES += \
    ../../standardStrategy.cpp \
    ../../accelerateStrategy.cpp \
    ../../strategy.cpp \
    testAccelerateStrategy.cpp
HEADERS += \
    ../../standardStrategy.h \
    ../../accelerateStrategy.h \
    ../../strategy.h