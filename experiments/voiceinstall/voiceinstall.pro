QT = core
CONFIG += console c++11
CONFIG -= app_bundle
TEMPLATE = app
TARGET = voiceinstall

SOURCES += main.cpp
INCLUDEPATH += ../../app

PRIVATE_DEPS = $$clean_path($$PWD/../../.build/harbour-prefix)

INCLUDEPATH += $$PRIVATE_DEPS/include

LIBS += $$PRIVATE_DEPS/lib/libarchive.a \
        $$PRIVATE_DEPS/lib/libzstd.a \
        $$PRIVATE_DEPS/lib/libz.a \
        $$PRIVATE_DEPS/lib/libbz2.a \
        -pthread

QMAKE_LFLAGS += -Wl,--exclude-libs,ALL
