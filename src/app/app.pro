QT += core gui qml quick

TEMPLATE = app
TARGET = hid_deviceinfo

ROOT = $$clean_path($$PWD/../..)

CONFIG += warn_off no_batch c++14

# Compile the .ts catalogs and embed the resulting .qm files as :/i18n/*.qm.
CONFIG += lrelease embed_translations

TRANSLATIONS += $$ROOT/translations/hid_deviceinfo_zh_CN.ts

# Sources are UTF-8 encoded; MSVC would otherwise assume the ANSI code page.
msvc: QMAKE_CXXFLAGS += /utf-8
msvc: QMAKE_CFLAGS += /utf-8

RC_ICONS = icon.ico
VERSION = 0.0.1.0
QMAKE_TARGET_COMPANY = "COMPANY"
QMAKE_TARGET_DESCRIPTION = "HID device information tool"
QMAKE_TARGET_COPYRIGHT = "COMPANY Copyright(C) 2024"
QMAKE_TARGET_PRODUCT = "hid_deviceinfo"

INCLUDEPATH += \
    $$PWD \
    $$ROOT/src/hid/device

HEADERS += \
    AppConfig.h \
    DeviceListModel.h \
    HidBackend.h

SOURCES += \
    AppConfig.cpp \
    DeviceListModel.cpp \
    HidBackend.cpp \
    main.cpp

RESOURCES += resource.qrc

DISTFILES += qml/main.qml

# The static HidControl library embeds hidapi, which needs these system libs.
win32: LIBS += -lhid
win32: LIBS += -lsetupapi
win32: LIBS += -lUser32
win32: LIBS += -ldwmapi

win32: LIBS += -L$$ROOT/output/lib

CONFIG(debug, debug|release) {
    TARGET = hid_deviceinfo_d
    win32: LIBS += -lHidControl_d
} else {
    win32: LIBS += -lHidControl
}

DESTDIR = $$ROOT/output
OBJECTS_DIR = $$OUT_PWD/obj
MOC_DIR = $$OUT_PWD/moc
RCC_DIR = $$OUT_PWD/rcc
UI_DIR = $$OUT_PWD/ui

# Keep the import library/export file produced for the static QML plugins in
# the build tree instead of dropping them next to the executable.
win32-msvc {
    QMAKE_LFLAGS += /IMPLIB:$$system_quote($$OUT_PWD/$${TARGET}.lib)
}
