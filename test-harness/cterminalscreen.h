#pragma once

#include "compiler/compiler_warnings_control.h"

DISABLE_COMPILER_WARNINGS
#include <QByteArray>
#include <QString>
RESTORE_COMPILER_WARNINGS

#include <vector>

// The text a VT terminal shows after receiving a program's output. Colours and modes are ignored, except the cursor's visibility.
// Covers the sequences Turbo Vision and ConPTY write: cursor movement, erasing, inserting and deleting, line feeds that scroll.
// Keeps the clipboard writes and the Sixel images too.
class CTerminalScreen
{
public:
	struct SixelImage
	{
		int row, column; // Of its top left corner
		QString data; // The sequence without its introducer (ESC P) and terminator
	};

	// sixel: a terminal that shows Sixel images, with cells of sixelCellWidth by sixelCellHeight pixels
	CTerminalScreen(int rows, int columns, bool sixel = false);

	static constexpr int sixelCellWidth = 10, sixelCellHeight = 20;

	void feed(QStringView text);

	[[nodiscard]] int rows() const noexcept { return (int)_lines.size(); }
	// One UTF-16 unit per column, except that a combining mark takes no column and follows its base character
	[[nodiscard]] const QString& row(int index) const { return _lines[(size_t)index]; }
	// Every row, numbered, for a test failure's report
	[[nodiscard]] QString text() const;
	[[nodiscard]] bool contains(QStringView text) const;
	// Also reported while the cursor is hidden: it can then be on any row, such as that of a view that no longer has the focus
	[[nodiscard]] int cursorRow() const noexcept { return _row; }
	[[nodiscard]] int cursorColumn() const noexcept { return _column; }
	[[nodiscard]] bool cursorVisible() const noexcept { return _cursorVisible; }

	// Answers to the program's queries of the cursor's position, the device attributes and the cell size, to be written back to it
	[[nodiscard]] QByteArray takeReplies();
	// The text of the last clipboard write (OSC 52)
	[[nodiscard]] const QString& clipboardText() const noexcept { return _clipboardText; }
	// Every image received, in order. Those written over later stay in the list.
	[[nodiscard]] const std::vector<SixelImage>& sixelImages() const noexcept { return _sixelImages; }

private:
	// The index after the sequence starting at `start`, or -1 when it is incomplete
	[[nodiscard]] qsizetype escape(QStringView text, qsizetype start);
	void csi(QStringView parameters, QChar final);
	void osc(QStringView body);
	void dcs(QStringView body);
	void put(QChar c);
	void lineFeed();
	void reverseLineFeed();
	void clear(int row, int fromColumn, int toColumn);
	// Where the column starts in the row's text; the text's size past the last column
	[[nodiscard]] qsizetype textIndexOfColumn(int row, int column) const noexcept;
	void moveCursorTo(int row, int column);

private:
	std::vector<QString> _lines;
	const int _columns;
	const bool _sixel;
	int _row = 0, _column = 0;
	int _savedRow = 0, _savedColumn = 0;
	bool _cursorVisible = true;
	// Set by a character in the last column: the next character wraps to the next row first
	bool _wrapPending = false;
	QString _incompleteSequence;
	QByteArray _replies;
	QString _clipboardText;
	std::vector<SixelImage> _sixelImages;
};
