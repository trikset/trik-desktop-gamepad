QT += core gui network widgets
CONFIG += c++17
DEFINES += QT_NO_ACCESSIBILITY

SOURCES += \
	$$PWD/main.cpp \
	$$PWD/gamepadForm.cpp \
	$$PWD/connectForm.cpp \
	$$PWD/connectionManager.cpp \
	$$PWD/standardStrategy.cpp \
	$$PWD/accelerateStrategy.cpp \
	$$PWD/strategy.cpp \
	$$PWD/httpStream.cpp \
	$$PWD/mjpegParser.cpp \
	$$PWD/videoController.cpp \
	$$PWD/videoWidget.cpp

TRANSLATIONS += \
	$$PWD/languages/trikDesktopGamepad_ru.ts \
	$$PWD/languages/trikDesktopGamepad_en.ts \
	$$PWD/languages/trikDesktopGamepad_fr.ts \
	$$PWD/languages/trikDesktopGamepad_de.ts \
	$$PWD/languages/trikDesktopGamepad_es.ts \
	$$PWD/languages/trikDesktopGamepad_vi.ts

HEADERS += \
	$$PWD/gamepadForm.h \
	$$PWD/connectForm.h \
	$$PWD/connectionManager.h \
	$$PWD/standardStrategy.h \
	$$PWD/accelerateStrategy.h \
	$$PWD/strategy.h \
	$$PWD/httpStream.h \
	$$PWD/mjpegParser.h \
	$$PWD/videoController.h \
	$$PWD/videoWidget.h

FORMS += \
	$$PWD/gamepadForm.ui \
	$$PWD/connectForm.ui

RESOURCES += \
	$$PWD/images.qrc \
	$$PWD/fonts.qrc

# Single Application implementation
include(thirdparty/singleApplication.pro)
