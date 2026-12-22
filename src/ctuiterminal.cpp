#include "ctuiterminal.h"

#define Uses_TClipboard
#define Uses_TGroup
#define Uses_TProgram
DISABLE_COMPILER_WARNINGS
#include <tvision/tv.h>
#include <QByteArray>
#include <QByteArrayView>
#include <QCoreApplication>
#include <QProcess>
#include <QtEnvironmentVariables>
RESTORE_COMPILER_WARNINGS

#ifdef _WIN32
#include <Windows.h>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <unistd.h>
#endif

#include <cstdio>

namespace
{
#ifdef _WIN32
BOOL WINAPI ignoreInterrupt(DWORD controlType)
{
	return controlType == CTRL_C_EVENT || controlType == CTRL_BREAK_EVENT;
}
#endif

#ifndef _WIN32
// Writes past Turbo Vision's output buffer, to the terminal it draws on
void writeToTerminal(QByteArrayView bytes)
{
	const int tty = ::open("/dev/tty", O_WRONLY | O_CLOEXEC);
	const int fd = tty >= 0 ? tty : STDOUT_FILENO;
	while (!bytes.isEmpty())
	{
		const ssize_t written = ::write(fd, bytes.data(), (size_t)bytes.size());
		if (written > 0)
			bytes = bytes.sliced(written);
		else if (written == 0 || errno != EINTR)
			break;
	}
	if (tty >= 0)
		::close(tty);
}
#endif
} // namespace

void disableWin32InputMode()
{
#ifndef _WIN32
	writeToTerminal("\x1B[?9001l");
#endif
}

void freeDrawBuffers(TGroup& group)
{
	group.freeBuffer();
	group.forEach([](TView* view, void*) {
		if (auto* subgroup = dynamic_cast<TGroup*>(view))
			freeDrawBuffers(*subgroup);
	}, nullptr);
}

std::expected<void, QString> runInTerminal(const QString& program, const QStringList& arguments, const QString& workingDir, bool waitForEnter)
{
	QProcess process;
	process.setProgram(program);
	process.setArguments(arguments);
	process.setWorkingDirectory(workingDir);
	process.setProcessChannelMode(QProcess::ForwardedChannels);
	process.setInputChannelMode(QProcess::ForwardedInputChannel);
#ifndef _WIN32
	process.setUnixProcessParameters(QProcess::UnixProcessFlag::ResetSignalHandlers); // The program must not inherit the ignored interrupts
#endif

	TProgram::application->suspend();

	// The terminal sends Ctrl+C to every process attached to it: only the program must stop
#ifdef _WIN32
	SetConsoleCtrlHandler(&ignoreInterrupt, TRUE);
#else
	struct sigaction ignore {};
	ignore.sa_handler = SIG_IGN;
	struct sigaction previousSigInt {}, previousSigQuit {};
	sigaction(SIGINT, &ignore, &previousSigInt);
	sigaction(SIGQUIT, &ignore, &previousSigQuit);
#endif

	process.start();
	const bool started = process.waitForStarted(-1);
	if (started)
	{
		process.waitForFinished(-1);
		if (waitForEnter)
		{
			std::fputs(qUtf8Printable(QStringLiteral("\nPress Enter to return to ") + QCoreApplication::applicationName()), stdout);
			std::fflush(stdout);
			for (int c = std::getchar(); c != '\n' && c != EOF; c = std::getchar()) {}
		}
	}

#ifdef _WIN32
	SetConsoleCtrlHandler(&ignoreInterrupt, FALSE);
#else
	sigaction(SIGINT, &previousSigInt, nullptr);
	sigaction(SIGQUIT, &previousSigQuit, nullptr);
#endif

	TProgram::application->resume();
	TProgram::application->redraw();

	if (!started)
		return std::unexpected(process.errorString());
	return {};
}

void copyToClipboard(const QString& text)
{
	const QByteArray utf8 = text.toUtf8();
#ifndef _WIN32
	// Turbo Vision tries the local clipboard tools first, which over SSH reach the remote machine's clipboard
	if (!qEnvironmentVariableIsEmpty("SSH_CONNECTION"))
	{
		const QByteArray sequence = "\x1B]52;c;" + utf8.toBase64() + '\a';
		writeToTerminal(sequence);
		return;
	}
#endif
	TClipboard::setText(TStringView{ utf8.constData(), (size_t)utf8.size() });
}
