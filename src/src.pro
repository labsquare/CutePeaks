#-------------------------------------------------
#
# Project created by QtCreator 2017-01-18T16:19:21
#
#-------------------------------------------------

QT       += core gui widgets svg network
CONFIG   += c++17

lessThan(QT_MAJOR_VERSION, 6): error("CutePeaks requires Qt 6")

TARGET = cutepeaks
TEMPLATE = app

INCLUDEPATH += QFontIcon

include(core/core.pri)
include(gui/gui.pri)
include(QFontIcon/QFontIcon.pri)

SOURCES += main.cpp



TRANSLATIONS = translations/cutepeaks_fr.ts

RESOURCES += \
    resources/resources.qrc


unix {
desktop.files += ../cutepeaks.desktop
desktop.path = /usr/share/applications/

icons.files += ../cutepeaks.png
icons.path = /usr/share/icons/hicolor/48x48/apps

target.path = /usr/bin/

INSTALLS += desktop icons target



}

win32{
RC_ICONS = ../cutepeaks.ico
}


