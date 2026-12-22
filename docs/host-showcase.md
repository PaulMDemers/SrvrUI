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

Ubuntu 26.04.1 x64 WSLg verification used GCC 15.2 and CMake 4.2.3.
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

Windows x64 verification used VS 2026 Build Tools (MSVC 19.51), MSYS2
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
```

Smoke uses synthetic SDL events and writes real rendered PPM captures of all
three profiles plus compact layout. It checks theme/state retention, text/undo,
pointer activation, held dragging, outside release, scrolling and resizing.
Trace is optional local diagnostic output: pointer events, capture, geometry and
text length, never text contents. Neither mode establishes human input acceptance.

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
OS-specific battery, listing, file-search, menu and popup interfaces.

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

The current `srv_key_event`, calendar helpers and image limits are small value
contract snapshots. Matched OS tests compare them byte-for-byte to catch drift;
they do not import OS calls, device queues or IPC. The OS key ABI is unchanged.
Future contract changes must update both copies and the comparison tests.

## Verification and limits

Standalone CTest covers actual widget/edit/text/UI/theme regressions, an archive
dependency boundary check, and SDL adapter event/clipboard/resize/format checks.
In a matched OS checkout it additionally compares the three shared headers.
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
Full IME preedit presentation, shaping, bidirectional/grapheme editing, native
accessibility semantics, native menus/dialogs, additional host OS acceptance and
notarized distribution are separate work. A successful macOS host app or x86 VM
does not imply native SrvrOS hardware acceptance.
