QT += testlib gui widgets network
CONFIG += testcase c++17
INCLUDEPATH += $$PWD/..

# Preserve Qt Test output when make check runs from a Windows CI shell.
win32: CONFIG += console

# Apple removed AGL from macOS 26 (Tahoe) SDK.
macx: QMAKE_LIBS_OPENGL = -framework OpenGL
macx: LIBS -= -framework AGL
