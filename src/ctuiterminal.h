#pragma once

#include "compiler/compiler_warnings_control.h"

DISABLE_COMPILER_WARNINGS
#include <QString>
#include <QStringList>
RESTORE_COMPILER_WARNINGS

#include <expected>

class TGroup;

// Hands the terminal to the program until it exits. The error: the program did not start.
// waitForEnter: the program's output stays on screen until Enter is pressed. The prompt names QCoreApplication::applicationName().
[[nodiscard]] std::expected<void, QString> runInTerminal(const QString& program, const QStringList& arguments, const QString& workingDir, bool waitForEnter);
// Opens the file in the user's editor, until it exits: VISUAL or EDITOR, else a common one found in PATH. The error, for the user: none was found or it did not start.
[[nodiscard]] std::expected<void, QString> editFileInTerminal(const QString& filePath);
// The clipboard of the computer the user types on: over SSH the terminal's (OSC 52), otherwise Turbo Vision's choice.
// Neither path reports whether the copy arrived.
void copyToClipboard(const QString& text);

// Must be called once the application is constructed and in its resume(): Turbo Vision enables win32-input-mode whenever it sets up the console.
// In that mode Windows Terminal sends each key as a ~20-byte sequence, which SSH can deliver in two parts.
// Turbo Vision waits only 10 ms for the rest of a sequence, then drops the key and inserts its bytes as text.
// Not covered: the console set up again after SIGCONT, which bypasses resume().
// Unix only: on Windows Turbo Vision reads console input records, not escape sequences.
void disableWin32InputMode();

// Must be called before a redraw() that has to draw every view of the group: a group draws its subviews again only when it has no buffer
void freeDrawBuffers(TGroup& group);
