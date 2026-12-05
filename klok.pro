QT += core gui qml quick quickcontrols2 multimedia network

CONFIG += c++17 release
DEFINES += KLOK_VERSION=\\\"0.2.0\\\"
TARGET = klok
TEMPLATE = app

HEADERS += \
    src/alarmmodel.h \
    src/backend.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/alarmmodel.cpp \
    src/backend.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
