# Scab

A small text editor written in **Blood 0.0.25**, with two independently buildable frontends:

| Program         | GUI                   | Integration                                            |
| --------------- | --------------------- | ------------------------------------------------------ |
| `scab-fltk`     | FLTK 1.4.5            | Small, statically linked C++ bridge with a C interface |
| `scab-blood-ui` | Blood `ui` / `ui.app` | Direct Blood integration                               |

| Theme    | Blood-UI                                                                                                    | FLTK                                                                                                |
| -------- | ----------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| Clear    | ![Blood-UI with the Clear theme selected in the open Theme menu](docs/screenshots/blood-ui-clear.png)       | ![FLTK with the Clear theme selected in the open Theme menu](docs/screenshots/fltk-clear.png)       |
| Graphite | ![Blood-UI with the Graphite theme selected in the open Theme menu](docs/screenshots/blood-ui-graphite.png) | ![FLTK with the Graphite theme selected in the open Theme menu](docs/screenshots/fltk-graphite.png) |
| Paper    | ![Blood-UI with the Paper theme selected in the open Theme menu](docs/screenshots/blood-ui-paper.png)       | ![FLTK with the Paper theme selected in the open Theme menu](docs/screenshots/fltk-paper.png)       |
| Classic  | —                                                                                                           | ![FLTK with the Classic theme selected in the open Theme menu](docs/screenshots/fltk-classic.png)   |

Both use the same toolkit-independent Blood core and start with an empty document. Features include:

- Text entry at any position, mouse and Shift selection, dragging, word navigation, and grapheme-aware Backspace/Delete.
- **Soft Wrap is enabled by default** and can be disabled in the View menu. Visual wrapping never changes document text or file contents. Horizontal scrolling is available with wrapping disabled.
- New, Open, Save, and Save As, with an unsaved-changes prompt before creating or opening another document or exiting. A failed or canceled save does not continue the pending action.
- Cut, Copy, Paste, Select All, and shared Undo/Redo. Saving preserves the editing history.
- Literal Find, Find Next, Replace, and Replace All, with an optional Match case setting.
- UTF-8 with or without a BOM, UTF-16 LE/BE, and Windows-1252. BOMs are detected; files without a BOM are first decoded as strict UTF-8. Invalid input opens an encoding prompt. Output encoding is selectable in the menus. Unrepresentable characters cause an error instead of being silently replaced.
- CRLF/LF/CR detection, selectable line endings, and confirmation before normalizing mixed line endings. The status bar shows the logical line/column, encoding, line endings, and wrapping mode.

Files are replaced atomically through a temporary file in the same directory. Binary input containing NUL characters is rejected. Both variants use native file dialogs on Windows and macOS. Blood-UI provides a file browser on Linux with directory navigation, path entry, and overwrite confirmation.

| Action                          | Windows/Linux             | macOS             |
| ------------------------------- | ------------------------- | ----------------- |
| New / Open / Save               | Ctrl+N / O / S            | Cmd+N / O / S     |
| Save As                         | Ctrl+Shift+S              | Cmd+Shift+S       |
| Undo / Redo                     | Ctrl+Z / Y (also Shift+Z) | Cmd+Z / Shift+Z   |
| Cut / Copy / Paste / Select All | Ctrl+X / C / V / A        | Cmd+X / C / V / A |
| Find / Replace / Find Next      | Ctrl+F / H / F3           | Cmd+F / H / F3    |
| Exit                            | Ctrl+Q                    | Cmd+Q             |

Blood-UI renders the document through public drawing and input interfaces, with its own text layout and visible caret. The mouse wheel scrolls vertically; Shift+wheel scrolls horizontally. A vertical scrollbar appears on overflow; a horizontal scrollbar appears when needed with Soft Wrap disabled. Drag the thumbs or click the track to scroll by a page. FLTK uses `Fl_Text_Editor`; its text buffer only displays the shared document. Additional native FLTK control behavior is not a promise of matching extra features in Blood-UI.

## Themes and menus

In FLTK, **View → Theme** switches the running app between **Clear**, **Graphite**, **Paper**, and **Classic**. Clear is the default, and the selection lasts for the current session.

Colors, borders, spacing, menus, scrollbars, buttons, and app-owned dialogs update immediately, including an already open Find window. Document text, selection, caret, Undo/Redo, and scrolling are retained. With Soft Wrap, reflow is anchored around the previously visible text when the layout changes.

Blood-UI offers **Clear**, **Graphite**, and **Paper** under **View → Theme**, using flat borders without bevels. Clear is the default, and the selection lasts for the current session. The search bar, fields, buttons, scrollbars, and app-owned dialogs update immediately. Font size and editor spacing stay consistent across these themes to preserve wrapping and scrolling.

The Blood-UI **File · Edit · View · Format** menu bar opens vertical menus over the document without moving the editing area. Theme, Encoding, and Line Endings have submenus; checkmarks indicate the selected options. **F10** opens menu navigation, arrow keys move between entries, **Enter/Space** select an entry, and **Escape** closes the submenu before the main menu. Clicking outside closes the menu without moving the document caret. On Windows/Linux, **Alt+F/E/V/O** open File, Edit, View, and Format. Existing editing and file shortcuts remain available.

Scab-owned code, application text, build messages, documentation, and the [HTML theme gallery](docs/designs/fltk-gallery.html) use American English. Native dialog controls and window decorations follow the operating system's language and appearance. Scab-supplied dialog titles and file filters are English. User documents and original third-party license texts are never translated.

## Windows: setup, build, and run

From the project directory in PowerShell:

```powershell
./scripts/setup.ps1 -Backend all
./scripts/build.ps1 -Backend all -Verify

& ./dist/windows-x86_64/fltk/scab-fltk.exe
& ./dist/windows-x86_64/blood-ui/scab-blood-ui.exe
```

Use `fltk` or `blood-ui` instead of `all` to prepare or build just one variant. `-Verify` runs the shared core tests, frontend tests, `blood check`, and `blood lint` before building. FLTK also runs native scrollbar and theme regression tests through CTest; these briefly open test windows and require a graphical session. Builds use `--frozen`; dependencies are fetched during the separate setup step.

Windows builds compress the EXE with **UPX 5.3.1** by default (`--best`, retaining relocations). Setup reuses a matching installed version or downloads the verified official Windows x64 archive into `.tools`. Each packed executable passes `upx --test` and the Windows GUI subsystem check. Build output reports the size reduction. The unpacked original stays in `build/windows-x86_64/<backend>/unpacked/`; the checked packed EXE is placed in `dist/`. A packing or integrity-check failure preserves the unpacked executable and reports an error.

To build without UPX, for example while debugging:

```powershell
./scripts/build.ps1 -Backend all -NoUpx
```

Linux and macOS builds do not use UPX.

Setup checks installed tools and, when necessary, downloads Blood with a pinned SHA-256 checksum into `.tools/blood`. If Clang or `lld-link` is missing, it uses existing **7-Zip** to extract only the compiler, linker, archiver, and resource headers from the verified LLVM 21.1.8 archive into `.tools/llvm`. It does not run installers or make persistent PATH or registry changes.

Requirements:

- Windows x64; Blood's Windows support is experimental.
- Installed MSVC x64 build tools and Windows SDK. The scripts detect their locations and set `INCLUDE`/`LIB` for the build process.
- FLTK only: CMake ≥ 3.20 and Ninja. Existing installations are reused. Examples, FLUID, OpenGL, printing support, and optional image libraries are not built as targets.
- 7-Zip is needed only when LLVM must be extracted. Blood-UI needs no additional graphics libraries on Windows.

The Windows executables use the Visual C++ runtime (`VCRUNTIME140.dll`) and Windows system libraries. FLTK is statically linked; no separate FLTK DLL is needed.

The scripts configure their environment per process. Run `./scripts/build.ps1`; do not dot-source it into a persistent session. Set `BLOOD_CC` to select another compatible Clang.

## Linux and macOS

```sh
sh scripts/setup.sh fltk
sh scripts/build.sh fltk --verify
./dist/linux-x86_64/fltk/scab-fltk

# Alternatively, select blood-ui or both variants:
sh scripts/setup.sh all
sh scripts/build.sh all --verify
```

Output follows `dist/<platform>/<backend>/scab-<backend>`. Platforms are `linux-x86_64`, `linux-arm64`, and `macos-arm64`. macOS requires **15 or newer on Apple Silicon** and Xcode Command Line Tools; Blood-UI requires version 16.3 or newer of those tools. CMake and Ninja are required only for FLTK (`brew install cmake ninja` if missing).

For FLTK on Debian/Ubuntu:

```sh
sudo apt-get install clang-19 lld-19 cmake ninja-build pkg-config \
  libx11-dev libxext-dev libxft-dev libxrender-dev libfontconfig1-dev
```

The minimal FLTK profile uses **X11** on Linux, or XWayland on Wayland desktops. A native Wayland FLTK profile is not configured. The C++ standard library and its development files are also required; on Debian/Ubuntu, `g++` provides them.

### Blood-UI on Linux

In addition to Clang ≥ 19, install Vulkan with a working driver and the GUI development libraries:

```sh
sudo apt-get install pkg-config libwayland-dev libxcb1-dev libxcb-randr0-dev \
  libxkbcommon-dev libfreetype-dev libharfbuzz-dev libfontconfig1-dev \
  mesa-vulkan-drivers
```

**wgpu-native v29** must provide `webgpu.h` and `wgpu.h` in `/usr/local/include/webgpu/` and `libwgpu_native.so` in `/usr/local/lib/`. Setup checks these dependencies and reports missing packages; it never runs `sudo`. See [wgpu-native releases](https://github.com/gfx-rs/wgpu-native/releases) and the [Blood-UI Linux instructions](https://github.com/anomalyco/blood/blob/v0.0.25/pkg/ui/README.md#linux-install-wgpu-native-outside-the-system-search-paths).

The build creates a compiler wrapper that includes the wgpu headers, `/usr/local/lib`, and a runtime library search path. Blood-UI executables need these graphics libraries at runtime on Linux. Blood 0.0.25's `ui.desktop` has no Linux file dialogs, so Scab uses its own browser. A small C adapter provides the native Windows file dialog; macOS uses `ui.desktop` directly.

## Project structure

```text
packages/editor-core/  Document, session, undo, layout, encodings, controller, and tests
apps/fltk/            Blood entry point and C++ bridge for FLTK
apps/blood-ui/        Blood-UI entry point, drawing, and input adapter
locks/                Separate reproducible Blood package resolutions
scripts/              Setup, builds, and generated workspaces
docs/                 Validation records, theme gallery, and license texts
```

The core owns document text, selection, modified state, and revision. `EditorSession` manages edits and shared Undo/Redo history. Pure layout code computes visual lines, grapheme boundaries, and caret positions; the GUI adapter supplies text measurement. Search and encodings are GUI-independent.

`Application` processes commands and produces effects for dialogs, clipboard access, and exiting. Each adapter executes those effects. File operations receive the caller's explicit `std.sys.Fs` capability; tests use an in-memory filesystem. The core declares no host capabilities (`caps: []`), FFI, or GUI dependency.

Blood 0.0.25 requires local package dependencies to be workspace members. The scripts copy the two required source packages into **separate generated workspaces** under `build/<platform>/<backend>/src`, where native intermediate files are also generated. `packages/` and `apps/` are the only maintained sources; do not edit generated copies. There is no shared root workspace that would load both GUI dependencies.

`locks/fltk.lock` has no external Blood packages. `locks/blood-ui.lock` pins the required official packages, including `ui.desktop`, to exact commits and content checksums. Generated workspaces pin the compiler. Downloads live in `.tools`; `.tools`, `build`, and `dist` are ignored by Git. Blood caches remain outside the repository: Windows uses `%LOCALAPPDATA%/blood/cache`, and Linux/macOS use `${XDG_CACHE_HOME:-$HOME/.cache}/blood`. A supplied `BLOOD_PKG_CACHE` is respected and must also be outside the checkout.

# 
