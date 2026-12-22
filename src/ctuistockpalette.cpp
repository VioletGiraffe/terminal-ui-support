#include "ctuistockpalette.h"

#include <algorithm>
#include <iterator>

std::vector<TColorAttr> stockApplicationEntries(const StockColours& c)
{
	static constexpr char biosColors[] = cpAppColor;
	std::vector<TColorAttr> entries;
	entries.reserve(stockApplicationEntryCount);
	for (size_t i = 0; i < stockApplicationEntryCount; ++i)
		entries.push_back(TColorAttr{ (uchar)biosColors[i] });

	// Entries 2-7: the menus and the status line
	const TColorAttr menuColors[]{
		{ c.menuText, c.menuBack },                         // Normal text
		{ c.disabledText, c.menuBack },                     // Disabled text
		{ c.menuShortcut, c.menuBack },                     // Shortcut
		{ c.menuSelectedText, c.menuSelectedBack },         // Selected
		{ c.disabledText, c.menuSelectedBack },             // Selected disabled
		{ c.menuSelectedShortcut, c.menuSelectedBack },     // Selected shortcut
	};

	// Entries 32-63: gray dialogs, the type of a TDialog unless it chooses another
	const TColorAttr grayDialogColors[]{
		{ c.dialogText, c.dialogBack },             // Frame passive
		{ c.dialogFrame, c.dialogBack },            // Frame active
		{ c.frameIcons, c.dialogBack },             // Frame icons
		{ c.scrollBarText, c.scrollBarBack },       // Scroll bar page area
		{ c.scrollBarText, c.scrollBarBack },       // Scroll bar controls
		{ c.dialogText, c.dialogBack },             // Static text
		{ c.dialogText, c.dialogBack },             // Label normal
		{ c.focusText, c.dialogBack },              // Label selected
		{ c.dialogShortcut, c.dialogBack },         // Label shortcut
		{ c.buttonText, c.buttonBack },             // Button normal
		{ c.buttonDefaultText, c.buttonBack },      // Button default
		{ c.focusText, c.buttonBack },              // Button selected
		{ c.disabledText, c.dialogBack },           // Button disabled
		{ c.buttonShortcut, c.buttonBack },         // Button shortcut
		{ c.buttonShadow, c.dialogBack },           // Button shadow
		{ c.controlText, c.controlBack },           // Cluster normal
		{ c.focusText, c.controlBack },             // Cluster selected
		{ c.dialogShortcut, c.controlBack },        // Cluster shortcut
		{ c.inputText, c.inputBack },               // Input line normal
		{ c.selectionText, c.menuSelectedBack },    // Input line selected
		{ c.frameIcons, c.inputBack },              // Input line arrows
		{ c.buttonText, c.buttonBack },             // History arrow
		{ c.buttonBack, c.dialogBack },             // History sides
		{ c.scrollBarBack, c.scrollBarText },       // History window scroll bar page area
		{ c.scrollBarBack, c.scrollBarText },       // History window scroll bar controls
		{ c.controlText, c.controlBack },           // List viewer normal
		{ c.selectionText, c.menuSelectedBack },    // List viewer focused
		{ c.dialogShortcut, c.controlBack },        // List viewer selected
		{ c.scrollBarBack, c.controlBack },         // List viewer divider
		{ c.scrollBarText, c.scrollBarBack },       // Info pane
		{ c.disabledText, c.controlBack },          // Cluster disabled
		0x00,                                       // Reserved
	};

	static_assert(std::size(menuColors) == 6 && std::size(grayDialogColors) == 32);

	std::ranges::copy(menuColors, entries.begin() + 1);
	std::ranges::copy(grayDialogColors, entries.begin() + 31);
	return entries;
}

TPalette applicationEntriesPalette(const uchar firstApplicationEntry, const size_t count)
{
	std::vector<TColorAttr> entries(count);
	for (size_t i = 0; i < count; ++i)
		entries[i] = TColorAttr{ (uchar)(firstApplicationEntry + i) };
	return TPalette{ entries.data(), (ushort)entries.size() };
}
