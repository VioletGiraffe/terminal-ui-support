#pragma once

#include "compiler/compiler_warnings_control.h"

#define Uses_TCheckBoxes
#define Uses_TGroup
#define Uses_THistory
#define Uses_TInputLine
DISABLE_COMPILER_WARNINGS
#include <tvision/tv.h>
#include <QString>
#include <QStringList>
RESTORE_COMPILER_WARNINGS

#include <initializer_list>

// Turbo Vision's, defined in histlist.cpp and declared by no header: the size of the one block holding every field's history.
// Read when the application starts.
extern ushort historySize;

[[nodiscard]] QString inputText(const TInputLine* input);
// Selects all of it, so typing replaces it
void setInputText(TInputLine* input, const QString& text);

// The items' states, in the items' order
void setChecked(TCheckBoxes* checkBoxes, std::initializer_list<bool> checked);
[[nodiscard]] bool isChecked(TCheckBoxes* checkBoxes, int item);

// A field's earlier texts, most recent first, kept in QSettings under settingsKey
class CTuiSavedFieldHistory
{
public:
	// Loads the texts, and the newest that fit into Turbo Vision's history.
	// historyId: Turbo Vision's history ids are global, so every field of the application needs its own.
	CTuiSavedFieldHistory(QString settingsKey, uchar historyId, qsizetype maxSavedEntries);

	[[nodiscard]] QString mostRecent() const { return _entries.value(0); }
	// Moves the text to the front and saves the history, at most maxSavedEntries of it. Empty text is not recorded.
	void record(const QString& text);
	// The button beside `input` that opens the list. It never records the field's text: the dialog calls record().
	[[nodiscard]] THistory* newButton(const TRect& bounds, TInputLine* input) const;

private:
	QStringList _entries;
	const QString _settingsKey;
	const uchar _historyId;
	const qsizetype _maxSavedEntries;
};

struct FieldWithHistory
{
	TInputLine* input;
	THistory* historyButton;
};

// A labelled input line from fieldX to fieldEnd, the last 3 columns holding the history's button
FieldWithHistory insertFieldWithHistory(TGroup& owner, const CTuiSavedFieldHistory& history, const char* label, int y, int labelX, int fieldX, int fieldEnd, int maxBytes);
void setFieldEnd(const FieldWithHistory& field, int fieldEnd);
