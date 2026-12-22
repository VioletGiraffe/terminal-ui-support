#include "ctuilogfile.h"

DISABLE_COMPILER_WARNINGS
#include <QByteArray>
#include <QtLogging>
RESTORE_COMPILER_WARNINGS

#include <cstdlib>
#include <mutex>

namespace {
std::mutex g_logMutex;
QFile* g_logFile = nullptr; // Guarded by g_logMutex

// Fires on any thread
void logToFile(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
	const QByteArray line = qFormatLogMessage(type, context, message).toUtf8() + '\n';
	{
		std::lock_guard lock{ g_logMutex };
		if (g_logFile)
		{
			g_logFile->write(line);
			g_logFile->flush();
		}
	}

	if (type == QtFatalMsg)
		abort(); // Installing a handler suppresses Qt's own abort on a fatal message
}
}

CTuiLogFile::CTuiLogFile(const QString& filePath) : _file(filePath)
{
	if (_file.open(QFile::WriteOnly | QFile::Truncate))
	{
		std::lock_guard lock{ g_logMutex };
		g_logFile = &_file;
	}
	qInstallMessageHandler(logToFile);
}

CTuiLogFile::~CTuiLogFile()
{
	qInstallMessageHandler(nullptr);
	std::lock_guard lock{ g_logMutex };
	g_logFile = nullptr;
}
