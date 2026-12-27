TEMPLATE = app
TARGET = harbour-across
QT += quick qml gui network concurrent multimedia
CONFIG += c++11 sailfishapp
# Sailfish.WebView is loaded by QML only on the online page.
# Linking Gecko here adds a startup dependency on libxul.so.
SOURCES += main.cpp engine-loader.cpp
HEADERS += translator.h engine.h catalogue.h

HEADERS += modelinstall.h
PRIVATE_DEPS = $$clean_path($$PWD/../.build/harbour-prefix)
INCLUDEPATH += $$PRIVATE_DEPS/include
LIBS += $$PRIVATE_DEPS/lib/libarchive.a $$PRIVATE_DEPS/lib/libzstd.a $$PRIVATE_DEPS/lib/libz.a $$PRIVATE_DEPS/lib/libbz2.a -pthread
QMAKE_LFLAGS += -Wl,--exclude-libs,ALL

HEADERS += universal.h

HEADERS += history.h

HEADERS += ocr.h

PRE_TARGETDEPS += $$PRIVATE_DEPS/lib/libarchive.a $$PRIVATE_DEPS/lib/libzstd.a $$PRIVATE_DEPS/lib/libz.a

HEADERS += speech.h

HEADERS += speechmodels.h speech-model-info.h

HEADERS += tts.h

PRE_TARGETDEPS += $$PRIVATE_DEPS/lib/libbz2.a

HEADERS += voicemodels.h voiceinstall.h

HEADERS += languagenames.h
