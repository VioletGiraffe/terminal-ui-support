#pragma once

#include "cterminalscreen.h"

DISABLE_COMPILER_WARNINGS
#include <QByteArray>
#include <QProcessEnvironment>
#include <QString>
#include <QStringDecoder>
#include <QStringList>
RESTORE_COMPILER_WARNINGS

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <string_view>
#include <thread>

// Runs a program in a pseudo-terminal, as a terminal window would, and keeps the screen it draws.
// Unix: forkpty. Windows: ConPTY, which translates the keys into console input and the console into VT output.
class CTerminalSession
{
public:
	struct Program
	{
		QString path;
		QStringList arguments;
		QString workingDir;
		QProcessEnvironment environment;
		bool sixel = false; // The terminal shows Sixel images. No effect on Windows: ConPTY answers the program itself.
	};

	static constexpr std::chrono::milliseconds defaultTimeout{ 10'000 };

	CTerminalSession(const Program& program, int rows, int columns);
	// Kills the program if it still runs
	~CTerminalSession();
	CTerminalSession(const CTerminalSession&) = delete;
	CTerminalSession& operator=(const CTerminalSession&) = delete;

	// Empty when the program started
	[[nodiscard]] const QString& startError() const noexcept { return _startError; }

	void send(std::string_view keys);
	void send(const QString& text);
	// Types into the focused input line in one burst, which Turbo Vision takes for a paste (TEventQueue::getKeyOrPasteEvent).
	// An input line inserts pasted text as typed text, but turns an Enter or Tab inside a paste into a space.
	// Sends End after the text: a paste ends at the first key that is not text, so the next key stays out of it.
	// Must type at the end of the field's text: End moves the cursor there.
	void typeText(const QString& text);

	// Feeds the program's output to the screen until the condition holds; false when the timeout passes first
	[[nodiscard]] bool waitFor(const std::function<bool(const CTerminalScreen&)>& condition, std::chrono::milliseconds timeout = defaultTimeout);
	// The exit code; nullopt when the program still runs after the timeout
	[[nodiscard]] std::optional<int> waitForExit(std::chrono::milliseconds timeout = defaultTimeout);

	[[nodiscard]] const CTerminalScreen& screen() const noexcept { return _screen; }

private:
	// Feeds the screen the output that arrives within `wait`; false once the program's end of the terminal is closed
	bool readOutput(std::chrono::milliseconds wait);
	void write(const char* data, size_t size);
	[[nodiscard]] bool hasExited();
#ifdef _WIN32
	// Runs on _outputReader
	void collectOutputUntilClosed();
#endif

private:
	CTerminalScreen _screen;
	QStringDecoder _decoder{ QStringDecoder::Utf8 };
	QString _startError;
	std::optional<int> _exitCode;

#ifdef _WIN32
	void* _pseudoConsole = nullptr;
	void* _input = nullptr;
	void* _output = nullptr;
	void* _process = nullptr;

	// Reads _output from the pseudo console's creation until it closes: ConPTY blocks while its output is unread
	std::thread _outputReader;
	std::mutex _outputMutex;
	std::condition_variable _outputArrived;
	QByteArray _unreadOutput; // Guarded by _outputMutex
	bool _outputClosed = false; // Guarded by _outputMutex
#else
	int _terminal = -1;
	int _pid = -1;
#endif
};
