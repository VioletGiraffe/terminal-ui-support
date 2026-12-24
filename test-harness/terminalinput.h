#pragma once

#include "compiler/compiler_warnings_control.h"

DISABLE_COMPILER_WARNINGS
#include <QString>
RESTORE_COMPILER_WARNINGS

#include <cassert>
#include <string>
#include <string_view>

// Keys as a VT terminal sends them.
// Escape: wait for its effect on the screen before sending the next key. On POSIX, Turbo Vision reads an Esc that arrives together with the next key as Alt on that key.
namespace TerminalKeys {
inline constexpr std::string_view Enter = "\r", Escape = "\x1b", Tab = "\t", Backspace = "\x7f";

// Navigation and function keys: the ones shift(), alt() and ctrl() take
inline constexpr std::string_view Up = "\x1b[A", Down = "\x1b[B", Right = "\x1b[C", Left = "\x1b[D", Home = "\x1b[H", End = "\x1b[F",
	Insert = "\x1b[2~", Delete = "\x1b[3~", PageUp = "\x1b[5~", PageDown = "\x1b[6~",
	F1 = "\x1bOP", F2 = "\x1bOQ", F3 = "\x1bOR", F4 = "\x1bOS", F5 = "\x1b[15~", F6 = "\x1b[17~", F7 = "\x1b[18~", F8 = "\x1b[19~", F9 = "\x1b[20~",
	F10 = "\x1b[21~", F11 = "\x1b[23~", F12 = "\x1b[24~";

// modifier: xterm's parameter, 2 for Shift, 3 for Alt, 5 for Ctrl
[[nodiscard]] inline std::string withModifier(std::string_view navigationOrFunctionKey, char modifier)
{
	assert(navigationOrFunctionKey.starts_with("\x1b[") || navigationOrFunctionKey.starts_with("\x1bO"));
	const char finalByte = navigationOrFunctionKey.back();
	std::string key{ finalByte == '~' ? navigationOrFunctionKey.substr(0, navigationOrFunctionKey.size() - 1) : std::string_view{ "\x1b[1" } };
	key += ';';
	key += modifier;
	key += finalByte;
	return key;
}

[[nodiscard]] inline std::string shift(std::string_view navigationOrFunctionKey) { return withModifier(navigationOrFunctionKey, '2'); }
[[nodiscard]] inline std::string alt(std::string_view navigationOrFunctionKey) { return withModifier(navigationOrFunctionKey, '3'); }
[[nodiscard]] inline std::string ctrl(std::string_view navigationOrFunctionKey) { return withModifier(navigationOrFunctionKey, '5'); }

[[nodiscard]] inline std::string alt(char character) { return { '\x1b', character }; }
// The control byte: for h, i, j and m, a program reads Backspace, Tab, Enter and Enter
[[nodiscard]] inline std::string ctrl(char letter) { return { static_cast<char>(letter & 0x1f) }; }
}

// The mouse as xterm's SGR mouse mode sends it. Columns and rows are screen cells, counted from 0.
// Wait for the effect on the screen before sending a key: of input that arrives together, Turbo Vision reads a key before the mouse.
// There is no Shift: most terminals keep a click with it for their own text selection.
namespace TerminalMouse {
[[nodiscard]] inline QString leftPress(int column, int row)
{
	return QStringLiteral("\x1b[<0;%1;%2M").arg(column + 1).arg(row + 1);
}

// Moves the pointer here with the left button down
[[nodiscard]] inline QString leftDragTo(int column, int row)
{
	return QStringLiteral("\x1b[<32;%1;%2M").arg(column + 1).arg(row + 1);
}

[[nodiscard]] inline QString leftRelease(int column, int row)
{
	return QStringLiteral("\x1b[<0;%1;%2m").arg(column + 1).arg(row + 1);
}

[[nodiscard]] inline QString leftClick(int column, int row)
{
	return leftPress(column, row) + leftRelease(column, row);
}

[[nodiscard]] inline QString ctrlLeftClick(int column, int row)
{
	return QStringLiteral("\x1b[<16;%1;%2M\x1b[<16;%1;%2m").arg(column + 1).arg(row + 1);
}

[[nodiscard]] inline QString rightClick(int column, int row)
{
	return QStringLiteral("\x1b[<2;%1;%2M\x1b[<2;%1;%2m").arg(column + 1).arg(row + 1);
}

// One notch
[[nodiscard]] inline QString wheel(int column, int row, bool up)
{
	return QStringLiteral("\x1b[<%1;%2;%3M").arg(up ? 64 : 65).arg(column + 1).arg(row + 1);
}
}
