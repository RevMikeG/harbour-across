TEMPLATE = app
TARGET = harbour-lingua
QT += quick qml gui network concurrent multimedia
CONFIG += c++11 sailfishapp
SOURCES += main.cpp engine-loader.cpp
HEADERS += translator.h engine.h catalogue.h

HEADERS += modelinstall.h
LIBS += -larchive

HEADERS += universal.h

HEADERS += history.h

HEADERS += ocr.h

PICO_DIR = $$PWD/../.build/picotts-import/third_party/picotts/lib
!exists($$PICO_DIR/picoapi.h): error(Run bash scripts/fetch-picotts.sh on the host first)
DEFINES += LINGUA_BUNDLED_PICO
INCLUDEPATH += $$PICO_DIR
SOURCES += speech.cpp $$files($$PICO_DIR/*.c)
HEADERS += speech.h
LIBS += -lm
