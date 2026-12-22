#pragma once

#include "compiler/compiler_warnings_control.h"

DISABLE_COMPILER_WARNINGS
#include <QFile>
#include <QString>
RESTORE_COMPILER_WARNINGS

// While it lives, Qt's messages go to the file: stderr would draw over the terminal UI.
// Truncates the file. Drops the messages if the file cannot be opened.
// Only one may live at a time.
class CTuiLogFile
{
public:
	explicit CTuiLogFile(const QString& filePath);
	~CTuiLogFile();

	CTuiLogFile(const CTuiLogFile&) = delete;
	CTuiLogFile& operator=(const CTuiLogFile&) = delete;

private:
	QFile _file;
};
