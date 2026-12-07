QT       += core gui widgets
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = AetherQtStudio
TEMPLATE = app
CONFIG += c++14

QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8 -Wall -Wextra -O2

SOURCES += \
    src/main.cpp \
    src/SystemMonitor.cpp \
    src/TelemetryChartWidget.cpp \
    src/ParticleCanvasWidget.cpp \
    src/MainWindow.cpp

HEADERS += \
    src/SystemMonitor.h \
    src/TelemetryChartWidget.h \
    src/ParticleCanvasWidget.h \
    src/MainWindow.h
