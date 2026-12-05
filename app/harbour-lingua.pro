TEMPLATE = app
TARGET = harbour-lingua
QT += quick qml gui network
CONFIG += c++11 sailfishapp
SOURCES += main.cpp
HEADERS += translator.h engine.h catalogue.h
# Engine wrapper is compiled by upstream CMake with its exact include paths/flags.
isEmpty(LINGUA_ENGINE_OBJECT): error(LINGUA_ENGINE_OBJECT is required)
isEmpty(LINGUA_ENGINE_LIBS): error(LINGUA_ENGINE_LIBS is required)
LIBS += $$LINGUA_ENGINE_OBJECT $$LINGUA_ENGINE_LIBS
