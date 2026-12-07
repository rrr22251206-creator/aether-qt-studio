cmake_minimum_required(VERSION 3.16)
project(AetherQtStudio VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8 -Wall -Wextra)
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(AetherQtStudio WIN32
    src/main.cpp
    src/SystemMonitor.h
    src/SystemMonitor.cpp
    src/TelemetryChartWidget.h
    src/TelemetryChartWidget.cpp
    src/ParticleCanvasWidget.h
    src/ParticleCanvasWidget.cpp
    src/MainWindow.h
    src/MainWindow.cpp
)

target_link_libraries(AetherQtStudio PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
