#pragma once

#include "compiler/compiler_warnings_control.h"

#define Uses_TColorAttr
#define Uses_TPalette
#define Uses_TProgram
DISABLE_COMPILER_WARNINGS
#include <tvision/tv.h>
RESTORE_COMPILER_WARNINGS

#include <vector>

// The colours of Turbo Vision's menus, status line and gray dialogs, by role
struct StockColours
{
	TColorRGB menuBack, menuText, menuShortcut, menuSelectedBack, menuSelectedText, menuSelectedShortcut; // Also the status line's
	TColorRGB disabledText; // In the menus and the dialogs
	TColorRGB frameIcons; // Also the arrows of input lines

	TColorRGB dialogBack, dialogText, dialogFrame, dialogShortcut;
	TColorRGB focusText; // The focused control's label, and the focused button or cluster item
	TColorRGB buttonBack, buttonText, buttonDefaultText, buttonShortcut, buttonShadow;
	TColorRGB controlBack, controlText; // Check boxes, radio buttons and lists
	TColorRGB inputBack, inputText, scrollBarText, scrollBarBack;
	TColorRGB selectionText; // On menuSelectedBack: an input line's selected text and a list's focused item
};

inline constexpr uchar stockApplicationEntryCount = sizeof(cpAppColor) - 1;

// Turbo Vision's application palette, with the entries of the menus, the status line and the gray dialogs in RGB. Entry N is at index N - 1.
// The other entries keep Turbo Vision's colours: BIOS indices into the terminal's 16-colour palette, which colour schemes redefine.
// An application overwrites the entries of the other groups it shows, and appends the entries of its own views.
[[nodiscard]] std::vector<TColorAttr> stockApplicationEntries(const StockColours& colours);

// A view's palette whose entries are `count` consecutive application entries, in order
[[nodiscard]] TPalette applicationEntriesPalette(uchar firstApplicationEntry, size_t count);
