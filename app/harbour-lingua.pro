TEMPLATE = app
TARGET = harbour-lingua
QT += quick qml gui network concurrent
CONFIG += c++11 sailfishapp
SOURCES += main.cpp engine-loader.cpp
HEADERS += translator.h engine.h catalogue.h

HEADERS += modelinstall.h
LIBS += -larchive

HEADERS += universal.h

HEADERS += history.h

HEADERS += ocr.h
