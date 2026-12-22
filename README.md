# terminal-ui-support

Code shared by terminal front ends built on [Turbo Vision](https://github.com/magiblot/tvision) and QtCore. It holds no
application logic.

## Source map

| Area | Start here |
|------|------------|
| Dialogs: messages, prompts, choosing from a list, waiting with progress | `src/ctuidialogs.{h,cpp}` |
| Text in terminal cells: width, eliding | `src/ctuidialogs.{h,cpp}` |
| A list's cursor, scrolling, keys and mouse | `src/ctuirowlist.{h,cpp}` |
| A dialog's fields, and field histories kept in `QSettings` | `src/ctuifields.{h,cpp}` |
| Turbo Vision's application palette in RGB | `src/ctuistockpalette.{h,cpp}` |
| Running a program in the terminal, the clipboard, win32-input-mode | `src/ctuiterminal.{h,cpp}` |
| Qt's messages in a log file | `src/ctuilogfile.{h,cpp}` |
| Tests: an application in a pseudo-terminal, and the screen it draws | `test-harness/cterminalsession.{h,cpp}`, `test-harness/cterminalscreen.{h,cpp}` |
| Tests: keys and mouse input as a terminal sends them | `test-harness/terminalinput.h` |
| Tests: stand-ins for the programs the application starts | `test-harness/standinprograms.{h,cpp}` |
| Turbo Vision as a static library | `tvision-lib/tvision-lib.pro` |

## Using it

- The module is a submodule at the root of the consumer's repository, beside `cpputils` and `cpp-template-utils`: it
  includes their headers as siblings. The application links `cpputils`.
- `terminal-ui-support.pro` builds the code in `src/` as the static library `terminal_ui_support`.
  `tvision-lib/tvision-lib.pro` builds the nested `tvision` submodule as the static library `tvision`, with the include
  paths and defines of its own CMake build. Both build into the consumer's `bin/<debug|release>`.
- The application's project includes `terminal-ui-support.pri`: the include paths, the two libraries, and ncurses
  (Unix needs ncursesw; macOS links the system ncurses).
- The test project includes `test-harness/test-harness.pri`, which compiles the harness into the test executable. The
  application does not link it.
- `config.pri` takes the compiler settings from `global.pri` at the consumer's root, where there is one.

## Turbo Vision facts the code works around

- A `TButton` key press fires 100 ms later, into whichever dialog is on top by then and after the keys typed meanwhile.
  Dialog buttons are `CTuiButton`, which presses at once. It copies `TButton`'s rule for which keys press it, so it must
  follow tvision's changes to that rule.
- `TListViewer` counts rows in `short`. `CTuiRowList` is a plain `TView` with a cursor, for longer lists.
- Turbo Vision keeps every field's history in one block of `historySize` bytes, 1 KiB by default, allocated when the
  application is constructed. An application with many fields enlarges `historySize` before that.
- Turbo Vision's stock colours are BIOS indices into the terminal's 16-colour palette, which colour schemes redefine.
  Every colour is a role in the palette chain: a view's palette entry indexes its owner's palette, up to the application
  palette, which holds the colours. `stockApplicationEntries` gives that palette RGB colours for the menus and dialogs;
  the application appends the entries of its own views.
- Turbo Vision turns on win32-input-mode, which breaks keys over SSH from Windows Terminal: see `disableWin32InputMode`.
- Enter and Esc in a dialog, and a button press, reach the dialog as an event queued with `putEvent`, which the next
  `getEvent` returns. A `getEvent` override that ends its dialog fetches nothing in that call, or the closing dialog
  would handle the event.
