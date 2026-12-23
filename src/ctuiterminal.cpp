#include "ctuiterminal.h"

#define Uses_TClipboard
#define Uses_TEvent
#define Uses_TGroup
#define Uses_TKeys
#define Uses_TProgram
#define Uses_TScreen
DISABLE_COMPILER_WARNINGS
#include <tvision/tv.h>
#include <QByteArray>
#include <QByteArrayView>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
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
#include <initializer_list>
#include <utility>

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

// The program and its arguments from the first of the environment variables that holds a command, else the first fallback program found.
// The program is its full path when PATH has it: Windows completes a bare name only with ".exe", which misses a ".com" program.
// Empty when there is none.
[[nodiscard]] QStringList commandFromEnvironment(std::initializer_list<const char*> variables, std::initializer_list<const char*> fallbackPrograms)
{
	for (const char* variable : variables)
	{
		if (QStringList command = QProcess::splitCommand(qEnvironmentVariable(variable)); !command.isEmpty())
		{
			if (QString path = QStandardPaths::findExecutable(command.front()); !path.isEmpty())
				command.front() = std::move(path);
			return command;
		}
	}

	for (const char* program : fallbackPrograms)
	{
		if (QString path = QStandardPaths::findExecutable(QString::fromLatin1(program)); !path.isEmpty())
			return { std::move(path) };
	}

	return {};
}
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

std::expected<int, QString> runInTerminal(const QString& program, const QStringList& arguments, const QString& workingDir, const WaitForEnter waitForEnter)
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
	int exitCode = -1;
	if (started)
	{
		process.waitForFinished(-1);
		if (process.exitStatus() == QProcess::NormalExit)
			exitCode = process.exitCode();
		if (waitForEnter == WaitForEnter::Yes || (waitForEnter == WaitForEnter::AfterFailure && exitCode != 0))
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
	// Reads the terminal's size again and redraws: no resize event arrives for a change made while the program ran
	TProgram::application->setScreenMode(TDisplay::smUpdate);

	if (!started)
		return std::unexpected(process.errorString());
	return exitCode;
}

std::expected<void, QString> editFileInTerminal(const QString& filePath)
{
#ifdef _WIN32
	QStringList command = commandFromEnvironment({ "VISUAL", "EDITOR" }, { "edit" });
	const QString noEditorError = QStringLiteral("No editor was found. Install Microsoft Edit (winget install Microsoft.Edit), or set the VISUAL or EDITOR environment variable to an editor program.");
#else
	QStringList command = commandFromEnvironment({ "VISUAL", "EDITOR" }, { "nano", "vi" });
	const QString noEditorError = QStringLiteral("No editor was found. Set the VISUAL or EDITOR environment variable to an editor program.");
#endif
	if (command.isEmpty())
		return std::unexpected(noEditorError);

	const QString program = command.takeFirst();
	command.push_back(QDir::toNativeSeparators(filePath));
	const std::expected<int, QString> ran = runInTerminal(program, command, QFileInfo{ filePath }.absolutePath(), WaitForEnter::No);
	if (!ran)
		return std::unexpected(QStringLiteral("%1 did not start: %2").arg(program, ran.error()));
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

bool isCtrlSpace(const TEvent& event)
{
	if (event.what != evKeyDown || !(event.keyDown.controlKeyState & kbCtrlShift) || (event.keyDown.controlKeyState & kbAltShift))
		return false;
	// Under far2l the event has the space bar's scan code alone.
	// A Windows console turns the byte of Ctrl+@ into Ctrl+Shift+2, as over SSH.
	static constexpr uchar spaceBarScanCode = 0x39, digit2ScanCode = 0x03;
	const uchar character = event.keyDown.charScan.charCode, scanCode = event.keyDown.charScan.scanCode;
	return character == ' ' || character == '@' || scanCode == spaceBarScanCode
		|| (scanCode == digit2ScanCode && (event.keyDown.controlKeyState & kbShift));
}
