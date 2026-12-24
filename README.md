# terminal-ui-support

Building blocks for C++ terminal user interfaces (TUI) built on [Turbo Vision](https://github.com/magiblot/tvision) and
QtCore: Turbo Vision dialogs that take `QString`, a list view for more than 32,767 rows, input fields with saved
histories, an RGB palette, the clipboard over SSH (OSC 52), and running an editor or a shell in the terminal.

It also holds a test harness for terminal applications, which runs the real program in a pseudo-terminal, sends it keys
and mouse input and reads the screen it draws, and a qmake project that builds Turbo Vision as a static library.

It holds no application logic. It began as part of [File Commander](https://github.com/VioletGiraffe/file-commander)'s
terminal UI.

## Source map

| Area | Start here |
|------|------------|
| Dialogs: messages, prompts, choosing from a list, waiting with progress | `src/ctuidialogs.{h,cpp}` |
| Text in terminal cells: width, eliding | `src/ctuidialogs.{h,cpp}` |
| A list's cursor, scrolling, keys and mouse | `src/ctuirowlist.{h,cpp}` |
| A dialog's fields, and field histories kept in `QSettings` | `src/ctuifields.{h,cpp}` |
| Turbo Vision's application palette in RGB | `src/ctuistockpalette.{h,cpp}` |
| Running a program in the terminal, the clipboard, win32-input-mode, Ctrl+Space | `src/ctuiterminal.{h,cpp}` |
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
- Turbo Vision uses true colour only when `COLORTERM` is `truecolor` or `24bit`. SSH does not pass it on by default:
  `SetEnv COLORTERM=truecolor` in the client's SSH config does, where the server's `AcceptEnv` allows it.
- `suspend()` and `resume()` keep the terminal size from before: `setScreenMode(TDisplay::smUpdate)` reads it again.
- Enter and Esc in a dialog, and a button press, reach the dialog as an event queued with `putEvent`, which the next
  `getEvent` returns. A dialog opened before then takes that event. A `getEvent` override that ends its dialog fetches
  nothing in that call, or the closing dialog would handle the event.
- Turbo Vision sends the terminal only the cells that changed. What `writeToTerminal` draws stays until Turbo Vision
  writes to the same cells, and is not redrawn. `TScreen::screenBuffer` holds the screen as Turbo Vision drew it.

## Terminal input

- Turbo Vision turns on win32-input-mode, which breaks keys over SSH from Windows Terminal: see `disableWin32InputMode`.
- Turbo Vision takes a burst of text keys for a paste, Enter and Tab included, and an input line inserts an Enter or
  Tab inside a paste as a space. A paste ends at the first key that is not text, so scripted input follows its text
  with End (`CTerminalSession::typeText`).
- Which Ctrl combinations arrive depends on how the terminal encodes keys:
  - The Windows console: all of them, decoded from the scan code. Ctrl+Alt is lost on layouts with AltGr.
  - A terminal with an extended keyboard protocol that Turbo Vision requests at start (XTerm's modifyOtherKeys, Kitty's,
    far2l's): all of them.
  - Any other terminal sends control bytes. Ctrl+H, Ctrl+I, Ctrl+J, Ctrl+M and Ctrl+[ arrive as Backspace, Tab, Enter,
    Enter and Esc; Ctrl+Shift+letter as Ctrl+letter; Ctrl+digit and most Ctrl+punctuation not at all.
- Ctrl+Space arrives on every terminal, as Ctrl+@ where control bytes are sent. A Windows console turns that byte into
  Ctrl+Shift+2. `TEditor` inserts the space, the `@` or the `2` as text: use `isCtrlSpace` first.
- Ctrl+C, Ctrl+Z, Ctrl+S and Ctrl+Q arrive as keys: Turbo Vision turns off the terminal's handling of them.
- The terminal emulator's own shortcuts never arrive, such as Windows Terminal's Ctrl+Tab, Ctrl+V and Ctrl+Shift+D.
  Inside tmux, its prefix key (Ctrl+B by default) does not arrive either.
- Ctrl+letter other than H, I, J and M therefore arrives on every terminal, unless the terminal emulator binds it.

## Mouse input

- Of input that arrives together, Turbo Vision reads a key before the mouse events. A test waits for a click's effect before it
  sends a key.
- `mouseEvent()` drops keys and commands until it has a mouse event. `evMouseAuto` does not come while the pointer rests: to
  repeat an action under a held button, read with `getEvent()`, which returns `evNothing` when no input arrives for a moment.
- `popupMenu()` can open under the pointer near the screen's edges, and a button's release on an item chooses it. Read the
  release before opening the menu.
- `TEditor` takes a first click, right button included, for the focus alone, unlike a view with `ofFirstClick`.
- Most terminals keep Shift+click for their own text selection. Ctrl arrives in `controlKeyState`.
