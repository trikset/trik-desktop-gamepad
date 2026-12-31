# VideoController test suite (TDD red phase)
# Tests are written before the VideoController class — they won't compile yet.
# Expected status: compilation failure with "undefined reference" errors.

SOURCES += \
    testVideoController.cpp \
    ../../videoController.cpp \
    ../../httpStream.cpp \
    ../../mjpegParser.cpp

HEADERS += \
    ../../videoController.h \
    ../../httpStream.h \
    ../../mjpegParser.h

include(../common.pri)
