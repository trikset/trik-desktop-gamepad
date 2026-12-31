INCLUDEPATH += $$PWD/../../thirdparty/SingleApplication
SOURCES += testCrashesAndLeaks.cpp \
    ../../gamepadForm.cpp \
    ../../connectForm.cpp \
    ../../connectionManager.cpp \
    ../../standardStrategy.cpp \
    ../../accelerateStrategy.cpp \
    ../../strategy.cpp \
    ../../httpStream.cpp \
    ../../mjpegParser.cpp \
    ../../videoController.cpp \
    ../../videoWidget.cpp
HEADERS += \
    ../../gamepadForm.h \
    ../../connectForm.h \
    ../../connectionManager.h \
    ../../standardStrategy.h \
    ../../accelerateStrategy.h \
    ../../strategy.h \
    ../../httpStream.h \
    ../../mjpegParser.h \
    ../../videoController.h \
    ../../videoWidget.h
FORMS += \
    ../../gamepadForm.ui \
    ../../connectForm.ui
RESOURCES += \
    ../../images.qrc \
    ../../fonts.qrc

include(../common.pri)
