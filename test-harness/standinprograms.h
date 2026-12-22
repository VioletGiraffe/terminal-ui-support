#pragma once

#include "compiler/compiler_warnings_control.h"

DISABLE_COMPILER_WARNINGS
#include <QStringList>
RESTORE_COMPILER_WARNINGS

#include <optional>

// The test executable stands in for the programs that the application under test starts: its main() calls this before running the tests.
// Returns the exit code when the arguments select a stand-in, nullopt otherwise.
// - `--record <file> <arguments>...` stands in for an editor.
//   Writes its working folder and its arguments to <file>, one per line. The file appears complete: it is renamed into place.
// - `--print-then-sleep <text>` stands in for a long-running program: prints <text>, sleeps for 30 s, then prints "finished".
//   The process that printed <text> is the one an interrupt has to stop.
[[nodiscard]] std::optional<int> runStandInProgram(const QStringList& arguments);
