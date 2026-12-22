# Compiler settings of the two libraries.
# A host repository's global.pri, where there is one, replaces the standalone settings.

exists($$PWD/../global.pri) {
	include($$PWD/../global.pri)
} else {
	CONFIG += strict_c++ c++2b

	mac* | linux* | freebsd {
		CONFIG(release, debug|release):CONFIG *= Release optimize_full
		CONFIG(debug, debug|release):CONFIG *= Debug
	}

	Release:DEFINES += NDEBUG=1
	Debug:DEFINES += _DEBUG

	win*{
		DEFINES += WIN32_LEAN_AND_MEAN NOMINMAX
		QMAKE_CXXFLAGS += /MP /Zi /FS /utf-8
		QMAKE_CXXFLAGS += /std:c++latest /permissive- /Zc:__cplusplus
		QMAKE_CXXFLAGS_WARN_ON = /W4
	}
}
