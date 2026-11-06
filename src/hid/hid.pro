QT += core

TEMPLATE = lib
TARGET = HidControl

ROOT = $$clean_path($$PWD/../..)

CONFIG += static warn_off no_batch c++14
CONFIG -= shared

# Sources are UTF-8 encoded; MSVC would otherwise assume the ANSI code page.
msvc: QMAKE_CXXFLAGS += /utf-8
msvc: QMAKE_CFLAGS += /utf-8

INCLUDEPATH += \
    $$PWD/device \
    $$PWD/legacy \
    $$PWD/third_party/hidapi

HEADERS += \
    device/HidDevice.h \
    device/HidEnumerator.h \
    device/HidTypes.h \
    legacy/Cmd.h \
    legacy/CmdControl.h \
    legacy/CmdControlSyncTime.h \
    legacy/ConfigLoader.h \
    legacy/HidControl.h \
    legacy/Utils.h

SOURCES += \
    device/HidDevice.cpp \
    device/HidEnumerator.cpp \
    legacy/CmdControl.cpp \
    legacy/CmdControlSyncTime.cpp \
    legacy/ConfigLoader.cpp \
    legacy/HidControl.cpp \
    legacy/Utils.cpp \
    third_party/hidapi/hidapi.c

# hidapi on Windows is built on top of the HID/setupapi/user32 APIs.
win32: LIBS += -lhid
win32: LIBS += -lSetupApi
win32: LIBS += -lUser32

DESTDIR = $$ROOT/output/lib
OBJECTS_DIR = $$OUT_PWD/obj
MOC_DIR = $$OUT_PWD/moc
RCC_DIR = $$OUT_PWD/rcc
UI_DIR = $$OUT_PWD/ui

CONFIG(debug, debug|release) {
    TARGET = HidControl_d
}
