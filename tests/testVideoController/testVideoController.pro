# VideoController test suite (TDD red phase)
# Tests are written before the VideoController class — they won't compile yet.
# Expected status: compilation failure with "undefined reference" errors.

QT += testlib core network gui
CONFIG += testcase

# Apple removed AGL from macOS 26 (Tahoe) SDK.
macx: QMAKE_LIBS_OPENGL = -framework OpenGL
macx: LIBS -= -framework AGL

INCLUDEPATH += $$PWD/../..

SOURCES += \
    testVideoController.cpp \
    ../../videoController.cpp \
    ../../httpStream.cpp \
    ../../mjpegParser.cpp

HEADERS += \
    ../../videoController.h \
    ../../httpStream.h \
    ../../mjpegParser.h
