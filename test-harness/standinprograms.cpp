#include "standinprograms.h"

DISABLE_COMPILER_WARNINGS
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QString>
RESTORE_COMPILER_WARNINGS

#include <chrono>
#include <cstdio>
#include <thread>

static int recordInvocation(const QStringList& arguments)
{
	const QString recordPath = arguments[2];
	QByteArray lines = "cwd=" + QDir::currentPath().toUtf8() + '\n';
	for (qsizetype i = 3; i < arguments.size(); ++i)
		lines += "arg=" + arguments[i].toUtf8() + '\n';

	QFile partialRecord{ recordPath + QStringLiteral(".part") };
	if (!partialRecord.open(QFile::WriteOnly) || partialRecord.write(lines) != lines.size())
		return 1;
	partialRecord.close();
	return partialRecord.rename(recordPath) ? 0 : 1;
}

static int printThenSleep(const QString& text)
{
	std::fputs(qPrintable(text + u'\n'), stdout);
	std::fflush(stdout);
	std::this_thread::sleep_for(std::chrono::seconds(30));
	std::fputs("finished\n", stdout);
	return 0;
}

std::optional<int> runStandInProgram(const QStringList& arguments)
{
	if (arguments.size() >= 3 && arguments[1] == QLatin1String("--record"))
		return recordInvocation(arguments);
	if (arguments.size() == 3 && arguments[1] == QLatin1String("--print-then-sleep"))
		return printThenSleep(arguments[2]);
	return std::nullopt;
}
