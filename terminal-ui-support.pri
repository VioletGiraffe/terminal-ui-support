# For an application built on this module. Include it after DESTDIR is set: the two libraries are built into the same folder.

INCLUDEPATH += \
	$$PWD/src \
	$$PWD/tvision/include

LIBS += -L$${DESTDIR} -lterminal_ui_support -ltvision
mac*|linux*|freebsd: PRE_TARGETDEPS += $${DESTDIR}/libterminal_ui_support.a $${DESTDIR}/libtvision.a

linux*|freebsd {
	CONFIG += link_pkgconfig
	PKGCONFIG += ncursesw
}
mac*: LIBS += -lncurses
