# Standalone SrvrUI and the native showcase

Native showcase builds have been verified on macOS ARM64, Windows x64 and
Ubuntu under WSLg. SDL3 showcase acceptance is tracked separately for each host.
The standalone package contains the widget library and its host adapter. Silver, Aero and Aqua use the same controls,
software drawing and font atlas as SrvrOS.

[Linux and WSLg build instructions](#linux-and-wslg)

[Windows x64 build instructions](#windows-x64)

## Core-only build

Use a C11 compiler, CMake 3.16+ (3.21+ on Windows) and Python 3.9+ for tests
to build and test the portable core from the SrvrUI root. This build needs neither SDL3 nor a SrvrOS checkout.

```sh
cmake -S . -B build-core -DSRVRUI_BUILD_SDL3=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build-core --parallel 4
ctest --test-dir build-core --output-on-failure
```

## Build and run the showcase

Requirements: C11 compiler, CMake 3.16+ (3.21+ on Windows), Python 3.9+ for
tests, and SDL3 3.2+ with its CMake package. Use a current CMake for SDL. The tested
host uses Xcode Clang 21, CMake 4.4.0 and SDL3 3.4.12 on macOS 26.6.2 ARM64.
No OS checkout, cross compiler, VM, system fonts or runtime font parser is needed.

From a standalone SrvrUI checkout:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/showcase
```

On macOS, `build/SrvrUIShowcase.app` is also a launchable application. A build
against Homebrew's shared SDL depends on that installation. For a local bundle
without an external SDL dylib, use the pinned static dependency recipe:

```sh
sh tools/bootstrap-sdl3.sh build/deps
cmake -S . -B build-pinned -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$PWD/build/deps/install"
cmake --build build-pinned --parallel 4
ctest --test-dir build-pinned --output-on-failure
./build-pinned/showcase
```

The explicit bootstrap downloads SDL3 3.4.12 from its official GitHub release,
checks SHA-256 `f07b958a9ac5020fb7a44cadb957f658b2149c3c8abb4f63145fac9303249db7`,
and builds/installs under the given directory. Configuration never downloads
dependencies. Normal compilation uses the checked-in atlas; regeneration alone
requires the Pillow/FreeType versions recorded in [font provenance](../assets/fonts/README.md).

## Linux and WSLg

On Ubuntu 26.04 under WSL2 with WSLg, install the system dependencies and
build from the SrvrUI root.

```sh
sudo apt-get update
sudo apt-get install build-essential cmake python3 pkg-config libsdl3-dev libdecor-0-plugin-1-cairo curl
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux --parallel 4
ctest --test-dir build-linux --output-on-failure
cmake --install build-linux --prefix "$PWD/build-linux/install"
SDL_VIDEO_DRIVER=x11 ./build-linux/install/bin/showcase
```

This WSLg defaults to X11 through XWayland. With WSLg 1.0.79 and Ubuntu's
SDL 3.4.2, forcing Wayland failed at SDL_StartTextInput because
zwp_text_input_v3 was unavailable. Set SDL_VIDEO_DRIVER=x11 as a fallback.
For Wayland use pinned SDL 3.4.12.

```sh
sh tools/bootstrap-sdl3.sh "$HOME/.cache/srvrui/sdl3-3.4.12"
cmake -S . -B build-linux-pinned -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/.cache/srvrui/sdl3-3.4.12/install"
cmake --build build-linux-pinned --parallel 4
ctest --test-dir build-linux-pinned --output-on-failure
cmake --install build-linux-pinned --prefix "$PWD/build-linux-pinned/install"
SDL_VIDEO_DRIVER=wayland ./build-linux-pinned/install/bin/showcase
SDL_VIDEO_DRIVER=x11 ./build-linux-pinned/install/bin/showcase
SDL_VIDEO_DRIVER=wayland ./build-linux-pinned/install/bin/showcase --smoke build-linux-pinned/native-review
```

Smoke and trace print the selected driver. For WSLg Mesa acceleration
warnings, try `LIBGL_ALWAYS_SOFTWARE=1`.

Initial Ubuntu 26.04.1 x64 WSLg verification used GCC 15.2 and CMake 4.2.3.
System SDL Debug and Release and pinned Release each passed 11/11 CTest
checks. Installed CMake consumers were verified. All eight X11 and pinned
Wayland captures matched Windows byte-for-byte. GUI automation checked
editor key entry, Ctrl+Z, list selection and typeahead on system X11;
collection focus and typeahead also passed on pinned Wayland. Physical
Linux hardware remains unverified.

## Windows x64

Use native Windows CMake 3.21 or newer, Python 3.9 or newer for tests, and an x64
compiler. Visual Studio 2022 (generator `Visual Studio 17 2022`) or a
compatible newer CMake with Visual Studio 2026 (generator
`Visual Studio 18 2026`) can build the MSVC configuration. For MinGW use
MSYS2 MinGW64 GCC and native Windows CMake and Ninja. Keep compiler and SDL
flavors matched. Run these commands from the SrvrUI root in PowerShell.

The bootstrap is explicit and downloads the official SDL3 3.4.12 archive
with a pinned SHA-256. Configuration itself never downloads dependencies.
Choose one flavor per build directory.

Use Developer PowerShell for Visual Studio. Put native Windows CMake
ahead of POSIX CMake on PATH and check `Get-Command cmake`. The devkitPro
POSIX CMake cannot generate Visual Studio projects.

### Visual Studio

```powershell
cmake -DSDL_FLAVOR=VC -P tools/bootstrap-sdl3-windows.cmake
$sdl = "$($PWD.Path)/build/deps/VC/SDL3-3.4.12/cmake"
cmake -S . -B build-vs -G "Visual Studio 18 2026" -A x64 "-DSDL3_DIR=$sdl"
cmake --build build-vs --config Release --parallel 4
ctest --test-dir build-vs -C Release --output-on-failure
Start-Process -FilePath .\build-vs\Release\showcase.exe -Wait
cmake --install build-vs --config Release --prefix "$($PWD.Path)/build-vs/install"
```

For VS 2022 substitute its generator name. Use a CMake version supporting
the selected generator.

### MSYS2 MinGW64

Use a MinGW64 environment with GCC on PATH and native Windows CMake and
Ninja available. In the MSYS2 MinGW64 shell use Windows paths for native
CMake arguments, or run the following PowerShell commands with
`C:\msys64\mingw64\bin` on PATH. Adjust that prefix for your installation.

```powershell
$env:PATH = "C:\msys64\mingw64\bin;$env:PATH"
cmake -DSDL_FLAVOR=mingw -P tools/bootstrap-sdl3-windows.cmake
$sdl = "$($PWD.Path)/build/deps/mingw/SDL3-3.4.12/cmake"
cmake -S . -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=C:/msys64/mingw64/bin/gcc.exe "-DSDL3_DIR=$sdl"
cmake --build build-mingw --parallel 4
ctest --test-dir build-mingw --output-on-failure
Start-Process -FilePath .\build-mingw\showcase.exe -Wait
cmake --install build-mingw --prefix "$($PWD.Path)/build-mingw/install"
```

Both builds stage the SDL DLL beside the executable and install it in bin.
For native smoke, select the Windows driver and wait for each installed
GUI process to finish.

```powershell
$env:SDL_VIDEO_DRIVER = 'windows'
Start-Process -FilePath .\build-vs\install\bin\showcase.exe -ArgumentList '--smoke build-vs/native-review' -Wait
Start-Process -FilePath .\build-vs\install\bin\showcase.exe -ArgumentList '--density 2 --smoke build-vs/native-review-2x' -Wait
Remove-Item Env:SDL_VIDEO_DRIVER
```

Use the corresponding build-mingw/install/bin path for MinGW. CTest uses
SDL_VIDEO_DRIVER=dummy for deterministic adapter and showcase checks. Native
Windows driver smoke exercises the actual window and presentation path with
synthetic events. Physical input acceptance remains separate.

Initial Windows x64 verification used VS 2026 Build Tools (MSVC 19.51), MSYS2
MinGW64 GCC 16.2, CMake 4.3.1 and SDL3 3.4.12. Debug and Release CTest
passed 11/11 for both toolchains. Core-only MSVC Release passed 8/8.
An installed CMake package consumer built and ran with both toolchains.
Installed native Windows smoke passed at 1x and 2x for both compilers,
with all eight captures byte-identical between compilers. Windows GUI
automation verified Aqua selection, checkbox, Notes text entry and Ctrl+Z
on MSVC. A temporary dummy-driver fixture simulated 125%, 150%, 175% and
200% display scales. Physical multi-monitor behavior was not verified.

## Try the showcase

Select an appearance, toggle the option, drag or arrow-key the slider, edit Notes,
and scroll or select the collection. Tab/Shift-Tab follows the controls; Enter
or Space activates buttons. Control/Command-A/C/X/V/Z and Shift-Command-Z select,
copy, cut, paste, undo and redo. Native committed UTF-8 and dead keys are separate
from physical key events. Type in a focused collection to use its typeahead.

Resize between the default 900×650 and minimum 420×500 logical layouts.
Windows scales initial and minimum window sizes by display content scale.
The narrower layout stacks Notes above the collection.
Themes retain text/selection, control
values and scroll position; resizing retains model state while clamping viewports.
Focus loss, resize and cancellation disarm capture. Failed inserts retain text,
selection and undo history. Notes have a 2047-byte UTF-8 capacity.

```sh
./build/showcase --smoke build/review
./build/showcase --trace build/native-events.log
./build/showcase --settings
./build/showcase --settings --density 2 --smoke build/settings-2x
./build/showcase --pages
./build/showcase --pages --density 2 --smoke build/pages-2x
./build/showcase --collections
./build/showcase --collections --density 2 --smoke build/collections-2x
./build/showcase --drawing
./build/showcase --drawing --image overlook.bmp
./build/showcase --drawing --density 2 --smoke build/drawing-2x
./build/showcase --titlebar
./build/showcase --settings --speak
```

Default smoke uses synthetic SDL events and writes rendered PPM captures of all
three profiles, a preedit selection and the compact layout. It checks theme/state retention, text/undo,
pointer activation, held dragging, outside release, scrolling and resizing.
Trace is optional local diagnostic output: pointer events, capture, geometry and
text length, never text contents. Neither mode establishes human input acceptance.

Use `--settings` to open a separate, session-only preferences form. On Windows,
run `.\build-vs\install\bin\showcase.exe --settings` after installing the build.
Resize until labels move above the fields and the buttons wrap. Tab through
the fields to bring each into view. Space toggles activity, arrow keys change
copies and spacing, and the startup list scrolls before the page. Apply changes
keeps a snapshot in memory. Use defaults edits the draft. Revert restores the
snapshot. The image button beside the profile name clears it. Open a backup
field with Enter, Space or a click. Use arrows to change the selection, date
or time. Tab moves between the hour and minute controls and the buttons.
Choose confirms the draft. Escape and Cancel discard it and return focus to
the field. All settings and schedules are examples held in memory.

Settings smoke writes `settings-wide.ppm`, `settings-compact.ppm`,
`settings-schedule.ppm`, `settings-date.ppm`, `settings-time.ppm` and
`settings-actions.ppm` with the animation phase held constant.

Use `--pages` to try the [workspace library](../examples/workspace.c). On Windows,
run `.\build-vs\install\bin\showcase.exe --pages`. Press End and Enter to open
the last workspace. Right selects Settings. Tab to Backups and press Enter
to change the schedule. F10 opens Actions. Right opens Preferences and Enter
offers to restore defaults. Escape cancels and returns focus to Backups.

Navigate opens the drawer, F2 renames the workspace and Find command searches
available actions. Narrow the window to move commands into More. Apply changes
saves the draft in memory. Escape or Back prompts before discarding changes.
The pages smoke test captures the library, overview, submenu, dialog, drawer,
command search, overflow and compact form.

Use `--collections` for the [sound library](../examples/collections.c).
On Windows run `.\build-vs\install\bin\showcase.exe --collections`.
All 10,000 recordings, waveforms and metadata are generated examples.
No audio files or devices are required.

- Click a recording or use arrows and Space to select up to 64 items. Use
  Newest or Oldest to reorder, Selected to filter and Grid to switch layouts.
  The footer reports current and peak live slots for this window.
- Press Enter to open the focused recording, or swipe left and click Open.
  Shift+F10 reveals the same action. Swipe the preview or press Left or Right
  to change pages. Esc returns to the library.
- Drag down at the top of the library or press F5 to request a refresh.
  The example simulates completion after 600 ms. Esc cancels it.

The collections smoke tests capture the list, grid, empty filter, swipe
action, details, refresh and compact layout. They inject SDL mouse and
keyboard events. They do not exercise a physical touch screen.

Use `--drawing` for the [Alder Lake trail map](../examples/drawing.c). On
Windows run `.\build-vs\install\bin\showcase.exe --drawing`. The sample
creates and decodes its own landscape, so no external assets are required.

- Click the map to move the solid waypoint. With Show route focused,
  use arrows to move it, Backspace to reset it and Space to hide or show
  the trail. Resizing preserves the waypoint in map coordinates.
- Click the image or Tab to it. Press `+` or `-` to zoom, `1` for actual
  size and `0` to fit. Drag or use the arrows to pan a zoomed image.
- Click Open, press Ctrl/Command+O or drop a local BMP to replace the illustration.
  If the picker is unavailable, use drag and drop or the startup option. A failed
  drop leaves the previous image and viewport intact. Pass `--image FILE.bmp`
  at startup to load a file directly. An invalid startup file exits with
  an error.

Drawing smoke captures the initial view, zoom, failed replacement and
compact layout. It checks incremental drawing against a fresh tiled repaint
on a padded buffer and exercises the waypoint with mouse and keyboard input.
It also writes a small `drawing-sample.bmp` fixture in the smoke output
directory and runs the Open command through an injected chooser.

## Host services

Phase 7 results on 22 December 2026. Windows tests used MSVC and MSYS2
MinGW64. Linux tests used Ubuntu under WSLg with system SDL3 on X11 and
pinned SDL3 on Wayland. An untested cell has no Phase 7 acceptance evidence.
The earlier macOS showcase run predates these services.

| Service | Windows x64 | macOS | Linux |
|---|---|---|---|
| SDL window and optional title bar | Verified with both toolchains | Untested | Verified on X11 and Wayland |
| Open one BMP | Native Open and Cancel verified with both compilers | Untested | Verified with Zenity on isolated X11. Default WSLg provider unavailable. Injected results passed on both drivers |
| BMP file, memory and replacement | Verified, including UTF-8 path | Untested | Verified with both SDL builds |
| Preedit, commit, focus loss, resize and scale changes | Synthetic events verified | Untested | Synthetic events verified |
| Focused control description | Microsoft Active Accessibility (MSAA) readback verified with both compilers | No native bridge | No native bridge |
| Accessible focus announcements | Callback and Windows SAPI initialization verified. Speech output untested | Callback untested. No bundled speech provider | Callback verified. No bundled speech provider |
| Native accessibility tree and assistive actions | Absent | Absent | Absent |
| Geographic map, pins and overlays | Absent | Absent | Absent |
| WebView, hybrid messaging and Blazor runtime | Absent | Absent | Absent |

### Window controls

Use `--titlebar` to open the drawing example with a custom draggable header,
resize edges, Open, minimize, maximize/restore and close. Without this option,
the window manager draws the frame. The [chrome adapter](../adapters/sdl3/srvrui_sdl3_chrome.h)
keeps native decorations when [SDL hit testing](https://wiki.libsdl.org/SDL3/SDL_SetWindowHitTest)
is unavailable. Attach it to a decorated, resizable window. After layout,
pass the drag rectangle and an exclusion for interactive content in logical
coordinates. Keep the adapter at a stable address and detach it before
destroying the host. Close returns a quit request for the owner to handle.
Smoke verified hit regions, keyboard close and scale handling. Physical
window dragging, minimizing and monitor transitions were not exercised.

### File selection and shutdown

The [picker](../adapters/sdl3/srvrui_sdl3_picker.h) copies the selected
path inside the [asynchronous SDL callback](https://wiki.libsdl.org/SDL3/SDL_ShowOpenFileDialog).
The callback can run on another thread. Start and poll on the main thread.
The example uses a 4096-byte UTF-8 path buffer and decodes only after success.
Canceling or destroying the picker detaches the owner. SDL does not expose
a way to dismiss the native dialog through this API. When closing the
showcase, finish or cancel any open dialog. The app continues pumping SDL
events, discards the result and then destroys the window and quits SDL.

Run `test_sdl3_picker --native` from the build output to test a real dialog.
Choose a known BMP, then rerun and cancel. The command prints the outcome
without the path. Linux needs an available SDL dialog backend. The default
WSLg session returned an error on both drivers and had neither an XDG
desktop portal nor Zenity. An isolated Xvfb session with Zenity 4.2.1
passed Open and Cancel with both SDL versions. Zenity ignored the parent
attachment hint. Applications should allow for a non-modal dialog.
A failed request leaves the image intact.

### Composition and announcements

Set [`SDL_HINT_IME_IMPLEMENTED_UI`](https://wiki.libsdl.org/SDL3/SDL_HINT_IME_IMPLEMENTED_UI)
to `composition` before initializing SDL. Call `srvrui_sdl3_draw_preedit`
after drawing controls and before presenting. The adapter copies the editing
event, underlines the composition and highlights its selection. Only committed
text enters the document. A focus change, an empty editing event or a resize
clears the overlay. Candidate selection remains with the input method.
The built-in font atlas limits glyph coverage. Complex shaping, bidirectional
layout and grapheme editing remain separate work.

On Windows the showcase uses [MSAA direct annotation](https://learn.microsoft.com/en-us/windows/win32/winauto/using-direct-annotation)
to publish the focused control's description on the SDL client area. The
adapter sends a description change event and clears the annotation when
focus leaves or the service shuts down. Use `srvrui_sdl3_access_window`
on a stable object and destroy it before destroying the window.
This is one client description. There is no per-control accessibility tree.

Pass `--speak` to opt in to Windows focus speech. Applications can instead
initialize the [announcement adapter](../adapters/sdl3/srvrui_sdl3_access.h)
with a callback and pass focused `desk_semantics_query` snapshots. The
adapter omits edit contents. Destroy it on its initializing thread. This
service offers spoken feedback only. Existing screen readers may also speak.

To exercise fallbacks without native providers, configure with
`-DSRVRUI_NATIVE_DIALOG=OFF -DSRVRUI_NATIVE_SPEECH=OFF -DSRVRUI_NATIVE_ACCESSIBILITY=OFF`. The callback
interfaces, local BMP decoding and native window frame still work.

## Embed the toolkit

`srvrui` contains allocation-free controls/models, renderer and font data.
`srvrui_sdl3` is an optional adapter that may allocate host resources. Disable it
with `-DSRVRUI_BUILD_SDL3=OFF` for a core-only build; SDL is then unnecessary.
Use `add_subdirectory` and link those targets, or install the CMake package:

```sh
cmake --install build-pinned --prefix "$PWD/build/install"
```

```cmake
find_package(SrvrUI CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE SrvrUI::srvrui_sdl3)
```

Point `CMAKE_PREFIX_PATH` at the installation and SDL's installation. Link
`SrvrUI::srvrui` for core-only usage. The installed portable headers exclude
OS-specific battery, listing and file-search interfaces. The portable package
includes the menu bar, popup, nested flyout and toolbar. SrvrOS supplies its
own command transport.

Applications own the main-thread event loop, SDL initialization, window, UI,
control instances, models and theme. Initialize the adapter with a borrowed window
and `desk_ui`; dispatch relevant SDL events through `srvrui_sdl3_event`. On its
LAYOUT flag, reconfigure control frames and call `desk_ui_layout_changed`.
Draw into `host.canvas` and call `srvrui_sdl3_present` when dirty. Call
`srvrui_sdl3_sync_text_input` after application-driven focus/layout changes.
Destroy the adapter before its borrowed UI/window. There is no hidden event loop,
worker, global theme, filesystem service or transport inside the core.

The adapter owns an RGB canvas and converts its format when presenting to SDL's
window surface. It reacquires that surface after resizing. On Retina the existing
logical raster is scaled with nearest-neighbor sampling: pixel and input geometry
match, but this is not a new high-resolution font rasterizer. Display content scale
and pixel density are treated separately. SDL's native clipboard lives outside
controls; Cut deletes only after clipboard publication succeeds.

The current `srv_key_event`, calendar helpers, image limits and `desk_menu_item` are small value
contract snapshots. Matched OS tests compare them byte-for-byte to catch drift;
they do not import OS calls, device queues or IPC. The OS key ABI is unchanged.
Future contract changes must update both copies and the comparison tests.

## Verification and limits

For [host integration](maui-implementation-plan.md#verification-and-progress),
MSVC and MSYS2 MinGW64 passed 46/46 in Debug and Release. Ubuntu under WSLg
passed 46/46 in Release with system and pinned SDL3. Installed Windows, X11
and Wayland runs produced 68 matching captures at 1× and 2× across all six modes.
Input was synthetic. macOS and physical hardware were not retested.

Standalone CTest covers actual widget/edit/text/UI/theme regressions, an archive
dependency boundary check, and SDL adapter event/clipboard/resize/format checks.
In a matched OS checkout it additionally compares the four shared headers.
Tests keep assertions enabled in Release. Dummy-backend tests are deterministic
adapter checks. Native Cocoa and Windows operation are separate acceptance
activities.

```sh
cmake -S . -B build-sanitize -DCMAKE_BUILD_TYPE=Debug -DSRVRUI_SANITIZE=ON
cmake --build build-sanitize --parallel 4
ctest --test-dir build-sanitize --output-on-failure -E '^widget_boundary$'
```

Run the archive boundary check in the ordinary build: sanitizer runtime imports
are intentionally outside its pure-function allowlist. The original OS continues
to run `test-widgets`, `test-desktop`, `test-desktop-io`, `widget-theme-preview`,
a matched full image build and its representative desktop/theme VM check.

This milestone retains atlas glyph coverage and replacement-glyph fallback.
Physical IME acceptance, shaping, bidirectional/grapheme editing, native
accessibility trees, native menus, additional host OS acceptance and
notarized distribution are separate work. A successful macOS host app or x86 VM
does not imply native SrvrOS hardware acceptance.
