QT += core gui quick quickcontrols2 multimedia network testlib
CONFIG += c++17 testcase
DEFINES += KLOK_VERSION=\\\"0.2.0\\\"
TARGET = klok_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/alarmmodel.h ../src/backend.h ../src/theme.h ../src/translator.h
SOURCES += klok_tests.cpp ../src/alarmmodel.cpp ../src/backend.cpp ../src/theme.cpp ../src/translator.cpp
RESOURCES += ../src/resources.qrc
