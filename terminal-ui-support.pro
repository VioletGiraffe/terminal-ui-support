TEMPLATE = lib
TARGET   = terminal_ui_support

QT = core
CONFIG += staticlib

include(config.pri)

Release:OUTPUT_DIR=release
Debug:OUTPUT_DIR=debug

DESTDIR     = ../bin/$${OUTPUT_DIR}
OBJECTS_DIR = ../build/$${OUTPUT_DIR}/$${TARGET}
MOC_DIR     = ../build/$${OUTPUT_DIR}/$${TARGET}

INCLUDEPATH += \
	$$PWD/tvision/include \
	../cpputils \
	../cpp-template-utils

SOURCES += \
	src/ctuidialogs.cpp \
	src/ctuifields.cpp \
	src/ctuilogfile.cpp \
	src/ctuirowlist.cpp \
	src/ctuistockpalette.cpp \
	src/ctuiterminal.cpp

HEADERS += \
	src/ctuidialogs.h \
	src/ctuifields.h \
	src/ctuilogfile.h \
	src/ctuirowlist.h \
	src/ctuistockpalette.h \
	src/ctuiterminal.h
