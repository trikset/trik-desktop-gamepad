QT += testlib network
CONFIG += testcase

# Apple removed AGL from macOS 26 (Tahoe) SDK.
macx: QMAKE_LIBS_OPENGL = -framework OpenGL
macx: LIBS -= -framework AGL

INCLUDEPATH += $$PWD/../..

SOURCES += \
    testHttpStream.cpp \
    $$PWD/../../httpStream.cpp

HEADERS += \
    $$PWD/../../httpStream.h
