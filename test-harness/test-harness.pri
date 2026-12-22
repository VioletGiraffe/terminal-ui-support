# For a test project that drives a terminal application: the harness is compiled into it.

INCLUDEPATH += \
	$$PWD \
	$$PWD/../../cpp-template-utils

SOURCES += \
	$$PWD/cterminalscreen.cpp \
	$$PWD/cterminalsession.cpp \
	$$PWD/standinprograms.cpp

HEADERS += \
	$$PWD/cterminalscreen.h \
	$$PWD/cterminalsession.h \
	$$PWD/standinprograms.h \
	$$PWD/terminalinput.h

linux*|freebsd: LIBS += -lutil # forkpty
