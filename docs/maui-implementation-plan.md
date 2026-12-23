# SrvrUI implementation plan for .NET MAUI control gaps

**22 December 2026** · Phases 1–7 implemented within the [verified host scope](host-showcase.md#host-services)

See the [verification record](#verification-and-progress) for tested hosts,
the original SrvrOS desktop test failure and open integration checks.

The [showcase](../examples/showcase.c) adapts Notes and Collection while preserving
editing state. Run it with `--settings` to try [the scrollable form](../examples/settings.c).
Use `--pages` for [workspace navigation and commands](../examples/workspace.c).
Use `--collections` to browse the [sound library](../examples/collections.c).
Use `--drawing` to edit the [Alder Lake route](../examples/drawing.c) and zoom the landscape.
Use `--titlebar` to try client-drawn window controls and Open to choose a BMP.
The current comparison has **38 direct**, **9 partial**, **3 composed** and
**4 absent** catalog entries.

The original [MAUI 11 comparison](maui-comparison.md) at SrvrUI `2900146` found 8 direct
matches, 15 partial matches, 16 interactions assembled by applications and 15 gaps
with no counterpart. Each of the 54 catalog entries has one primary assignment
below. At baseline, 46 needed work or a migration decision. The 38 related elements have
separate assignments. They do not increase the catalog count.

| Phase | Usable result | Dependency |
|---|---|---|
| [1. Layout and composition](#1-layout-and-composition) | Reusable panels in the existing responsive showcase | Current public C API |
| [2. Adaptive containers](#2-adaptive-containers) | A scrollable settings form that adapts to available space | 1 |
| [3. Forms and feedback](#3-forms-and-feedback) | A complete keyboard-operable preferences form | 2 |
| [4. Pages and commands](#4-pages-and-commands) | List, detail and settings pages with Back and modal commands | 2 and the settings form from 3 |
| [5. Collections and gestures](#5-collections-and-gestures) | A large, selectable list or grid with bounded memory | 2, with the page example from 4 for integration |
| [6. Drawing and images](#6-drawing-and-images) | A scalable diagram with images and editable geometry | Can start after 1, independently of 3–5 |
| [7. Host integration](#7-host-integration) | Native service support reported separately for each host | Relevant control or viewport from earlier phases |

## 1. Layout and composition

**Catalog** · `StackLayout`, `HorizontalStackLayout`, `VerticalStackLayout`, `ContentView`, `Border`

**Related** · `ContentPresenter`

### First implementation milestone

1. **Capture the current behavior.** Add geometry assertions to the
   [showcase](../examples/showcase.c) before changing its layout. Record the
   existing three themes and compact view at both densities. Include the control
   frames, caption positions and tab order so a visual match cannot hide a
   hit-testing error.
2. **Add one stack algorithm.** Introduce `include/srvros/desk_layout.h`,
   `src/layout.c` and `tests/test_layout.c`. Register the source and test in
   [CMake](../CMakeLists.txt). Accept a logical rectangle, axis, padding, gap,
   caller-supplied item descriptions and an output array. Support fixed sizes,
   supplied preferred sizes and weighted shares of the remaining space. Align
   or stretch across the other axis. Pass an output rectangle into the next
   call to nest layouts.
3. **Compose a titled panel.** Use existing theme drawing and text metrics to
   return caption and content rectangles, with optional border and inset. A
   caller can place an editor, list or another layout in that slot. Intersect
   the content clip with the incoming clip and restore it after painting.
   Keep one [router](../include/srvros/desk_ui.h) for the existing controls.
   A panel adds no focus stop or registration. Require interactive children to
   fit fully inside the content area until phase 2 adds clipped hit testing.
4. **Migrate the showcase.** Lay out the options row and both titled panes
   through the new helpers. Use the same calculated frames for configuration
   and drawing. Keep the 700-pixel breakpoint in the application. Use zero
   border and inset in this example to preserve the existing captions 20
   pixels above the fields. Exercise visible borders in the panel fixture. After
   configuring all controls, call `desk_ui_layout_changed` once and then
   `srvrui_sdl3_sync_text_input`. Leave existing manual layout callers intact.

Follow the separation between [measurement and arrangement](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/custom).
Measurement must be repeatable without touching live state. In this first
milestone the owner supplies preferred sizes. Add width-dependent measurement
for wrapping content when the grid needs it in phase 2.

**Geometry contract.** Use logical integer pixels and checked intermediate
arithmetic. Omit collapsed items and their gaps. Accept an empty stack.

- Reserve padding, gaps, fixed sizes and each other child's minimum. Distribute
  space toward preferred sizes in proportion to the requested increases, then
  divide any surplus by fill weight. Use cumulative integer division so the
  last eligible item receives the remainder. Clamp cross-axis preferences to
  available space while respecting minima.
- If either axis cannot fit its required sizes, return insufficient space so
  the caller can retry with a compact layout. Validate all inputs, arithmetic
  and output capacity before writing any frames. Exercise failed calls with
  sentinel outputs, zero space, odd dimensions and collapsed children.

**Exit check.** Match the current logical control bounds, given as
`(x, y, width, height)`. Compare captions and captures against the baseline.

| Window | Notes | Collection |
|---|---|---|
| 900×650 | `(20, 183, 424, 368)` | `(456, 183, 424, 368)` |
| 420×500 | `(20, 183, 380, 91)` | `(20, 304, 380, 91)` |

Check widths 699, 700 and 701. Only 699 should stack vertically. Resize while
editing and verify that text, selection, undo, list selection and valid focus
survive while scroll offsets clamp. Separately resize during a drag and verify
that capture cancels and an outside release triggers no action.
Verify that a second instance can use the same panel with independent state.
Stop this milestone here, before adding a grid or changing the router.

## 2. Adaptive containers

**Catalog** · `Grid`, `AbsoluteLayout`, `FlexLayout`, `TwoPaneView`, `ScrollView`, `Frame`

- Build a settings form using [fixed, content-sized and proportional grid tracks](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/grid)
  with spans. Measure wrapped labels after column widths are known. Reject invalid
  spans and bound repeated measurement. Add a two-pane helper with caller-selected
  breakpoints, proportional placement for overlays and wrapping rows with grow,
  shrink and alignment for action strips.
- Add a scrollable viewport. Use the same origin and effective clip for drawing,
  hit testing, wheel routing and focus reveal. Keep a captured drag routed until
  release or cancellation. The [flat router](../src/ui.c) tests whole frames
  and accepts 40 registrations. Add an opt-in clipped routing path before
  allowing partially visible children. Preserve the flat API and its limits.
- Cover obsolete Frame use through the phase 1 panel and Border styling. Document
  any remaining shadow differences in the migration example.

**Exit check.** Resize a two-column form until it wraps and scrolls. Tab to its
last field, scroll back and click the clipped edge. The focused field becomes
visible, hidden controls receive no new presses, and a child at its scroll limit
passes the unused motion to the parent exactly once.

## 3. Forms and feedback

**Catalog** · `RadioButton`, `Switch`, `Stepper`, `Slider`, `ImageButton`, `Picker`, `DatePicker`, `TimePicker`, `ActivityIndicator`

**Related** · `RadioButtonGroup`, `FormattedString`, `Span`

- Replace manual peer clearing with group selection. Add switch and stepper
  interactions, fractional slider values through explicit scaling, and a button
  accepting borrowed pixels. Keep the existing integer slider API.
- Combine palette and calendar models with a reusable field and popup. Add a
  bounded time-of-day model. Keep formatting policy with the caller. Add inline
  text runs and an indeterminate indicator advanced by caller-supplied time.
- Provide accessible names, roles, values and actions as each interaction lands.
  Test keyboard operation in every phase. Expose these semantics to native
  assistive technology in phase 7.

**Exit check.** Operate the form by keyboard and pointer. Test disabled peers,
fractional endpoints, leap day, midnight, cancelled edits and a paused indicator.
Each committed change emits one action. Cancel restores the prior value and focus.

## 4. Pages and commands

**Catalog** · `ContentPage`, `NavigationPage`, `TabbedPage`, `FlyoutPage`

**Related** · `Shell`, `FlyoutItem`, `TabBar`, `Tab`, `ShellContent`, `SearchHandler`, `ToolbarItem`, `MenuItem`, `MenuBarItem`, `MenuFlyout`, `MenuFlyoutItem`, `MenuFlyoutSubItem`, `MenuFlyoutSeparator`, `DisplayAlertAsync`, `DisplayActionSheetAsync`, `DisplayPromptAsync`

- Add a caller-owned page stack, active page, tab and drawer selection, modal
  focus boundaries and restoration by stable ID. Reuse tabs, palette, prompt
  and dialog controls. Applications choose routes, create pages and handle
  unsaved changes. Return results through events without nested loops.
- Extract portable command data and popup behavior from the existing SrvrOS
  menu implementation. Keep OS command translation in SrvrOS. Support keyboard
  navigation, disabled commands, separators, nested menus and toolbar overflow.

**Exit check.** Open detail from a list, switch to the settings tab, change a
picker, open a submenu and cancel a dialog. Back restores selection, scroll and
focus. Background controls receive no modal input. Stack overflow and Back at
the root leave the active page intact.
Run the existing OS menu and popup regressions before accepting extraction.

## 5. Collections and gestures

**Catalog** · `BindableLayout`, `CollectionView`, `CarouselView`, `IndicatorView`, `RefreshView`, `SwipeView`, `ListView`, `TableView`

**Related** · `LinearItemsLayout`, `GridItemsLayout`, `SwipeItem`, `SwipeItemView`, `SwipeItems`, `TextCell`, `ImageCell`, `EntryCell`, `SwitchCell`, `ViewCell`, `TableRoot`, `TableSection`

- Use a caller-provided item builder for [small repeated layouts](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/bindablelayout).
  For a [scrollable collection](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/collectionview),
  reuse a bounded pool of visible rows or tiles. Keep selection by model ID
  across sorting and filtering. Include empty, grouped and multi-select states.
- Add page snapping and position indicators, then swipe actions and pull-to-refresh.
  Resolve drag direction before capture, provide keyboard alternatives and
  return refresh requests to the application. Handle completion and cancellation.
- Migrate legacy ListView and TableView examples to collection templates and
  grouped forms. Keep `desk_table` for sortable data columns.

**Exit check.** Scroll through 10,000 generated records with a fixed pool. Record
peak live views and prove it stays bounded as record count grows. Reorder during
selection, remove a focused row and cancel a swipe. No recycled row retains prior
input or activates the wrong item. Verify one refresh request per gesture.

## 6. Drawing and images

**Catalog** · `GraphicsView`, `Image`, `Rectangle`, `RoundRectangle`, `Line`, `Polyline`, `Polygon`, `Ellipse`, `Path`

Add clipped canvas strokes, fills, per-corner radii and ellipses, then paths with
curves, joins and fill rules. Use bounded caller scratch storage. Expose custom
drawing with explicit invalidation. Extend the existing decoded-pixel image view
with source loading and decoding in the host. Keep file and network access
outside the renderer.

**Exit check.** Render a diagram with all seven shapes and a zoomable image.
Compare tiled and full redraws at both densities, including intersecting paths,
degenerate shapes, exhausted scratch space and failed image replacement. Preserve
the previous image on failure.

## 7. Host integration

**Catalog** · `TitleBar`, `Map`, `WebView`, `HybridWebView`, `BlazorWebView`

**Related** · `Window`, `FilePicker`, `Pin`, geographic `Circle`, `Polygon` and `Polyline`

1. Keep SDL3 as the desktop host. Connect window chrome, file selection, image
   loading, accessibility and IME preedit through adapters. Verify focus,
   cancellation, display-scale changes and teardown per platform. Track text
   shaping, bidirectional layout and grapheme editing separately from IME input.
2. Treat maps and embedded web content as **conditional integrations**. First
   demonstrate one real consumer and evaluate provider availability, licensing,
   runtime size, input ownership and teardown on each target. Maps need a
   projection and overlays. Browser content needs navigation and lifecycle
   management. Hybrid messaging and a Blazor runtime require separate proofs
   beyond displaying HTML. Keep each dependency optional.

**Exit check.** Publish a Windows, macOS and Linux support table for each service.
Distinguish verified support, known lack of support and untested combinations.
Exercise success, cancellation, unavailable providers and shutdown with pending
work. Build and run without every optional provider. An unsupported integration
stays marked absent in the portable matrix even if one host demonstrates it.

## Verification and progress

### Layout and radio groups · 22 December 2026

The [showcase](../examples/showcase.c) uses [stack and panel geometry](../include/srvros/desk_layout.h)
for Options, Notes and Collection. The [radio group](../include/srvros/desk_choices.h)
coordinates the appearance controls without changing the router. The comparison
now counts 13 direct matches, including three named stack layouts backed by one
algorithm. ContentView remains partial. The app owns child behavior and lifetime.

- **Windows.** MSVC core-only passed 10/10. Visual Studio 2026 and MSYS2
  MinGW64 each passed 13/13 with SDL3 in Debug and Release. Both installed showcases passed
  native Windows smoke at 1× and 2×.
- **Ubuntu under WSLg.** System SDL3 and pinned 3.4.12 Release each passed
  13/13. Installed X11 and pinned Wayland smoke passed at both densities.
  The sanitizer build passed 12/12 with the archive boundary run separately
  in the ordinary builds.
- **Behavior.** All eight images from each tested driver matched the original
  showcase byte for byte. Smoke exercises both sides of 700 pixels, tab order,
  edit selection, undo, scroll clamping and capture cancellation on resize.
  Installed CMake consumers ran both new fixtures on Windows and Linux. These
  checks use synthetic input. This change has no new macOS or hardware result.
- **SrvrOS.** The isolated image used SrvrOS
  `ba5945d0f37d24f7f56e7052de1c896171df856b`, SrvrApps
  `5f574c75f2f737fb4c2d35d5ba1de0093ce0d7db` and the SrvrUI working sources
  based on `29001462498a32ef3b8a322cc5cc69ca4ab9388c`. The sorted SHA-256
  manifest of `include/`, `render/` and `src/` had digest
  `77868c96a5f6b0b091f3bfc3db57266f8e933cf3a33179fc82aa8d687bae1380`.
  The widget, Settings and desktop I/O suites passed, the theme preview was
  inspected and the full image built. The three shared header blobs in Git
  match the OS copies byte for byte. The Windows working copies use CRLF.
  The OS pin is unchanged.
- **Desktop VM.** The first theme run reached the Silver desktop and timed out
  selecting Aero. A temporary runner waited for the Settings window's first
  commit and one second of settling before clicking. All original checks passed
  on that retry, including live Aero and Aqua, selection through resize and
  persisted Aqua after restart. The tracked OS harness was left unchanged.
- **Open regression check.** Both the original pinned SrvrUI
  `4c05fc09ce101ee503b26c2b84580a0916a1bded` and the candidate fail to link
  `desktop-session-host` in `make test-desktop`. The SrvrOS Wi-Fi fixture has
  an unresolved `srv_net_status_info` reference. Rerun that suite after the OS
  fixture is fixed.

### Adaptive containers and form controls · 22 December 2026

The [settings form](../examples/settings.c) combines [grid spans and wrapped
labels](../include/srvros/desk_grid.h), [wrapping actions and an overlay](../include/srvros/desk_adaptive.h)
and a [viewport](../include/srvros/desk_viewport.h). The original showcase
uses the two-pane helper. The [migration example](../README.md#adaptive-settings-form)
covers the legacy Frame border and inset. Shadows and general-purpose flex
directions remain outside these helpers.

The initial Phase 3 work added the [switch, stepper, fixed-point slider
conversion and caller-timed indicator](../include/srvros/desk_form.h) to
the radio groups. The example stores applied settings for one session.

- **Behavior.** The settings smoke test narrows the window from 900×650 to
  420×500, scrolls to the last button by Tab, clicks a clipped edge and
  returns to the wider layout. A list with five pixels left consumes five
  of a 32-pixel wheel event. The parent receives the other 27 once. The
  form also exercises Apply, Defaults and Revert. Viewport and form drawing
  tests compare full and clipped tiles with stride guards under all three
  themes at both densities.
- **Windows.** Visual Studio 2026 and MSYS2 MinGW64 passed 19/19 CTest
  checks in Debug and Release. MSVC core-only Release passed 14/14.
- **Ubuntu under WSLg.** System SDL3 and pinned SDL3 3.4.12 Release passed
  19/19 each. The sanitizer build passed 18/18 with the archive boundary
  checked in ordinary builds. Wayland reported Mesa device warnings and
  completed both modes. This does not establish GPU acceleration.
- **Cross-host.** On each installed Windows build, system X11 and pinned
  Wayland, the eight original captures matched the Phase 1 baseline.
  All six settings captures matched across drivers. Input was synthetic.
  Installed package consumers ran all six layout and form fixtures on
  Windows and Ubuntu. No new macOS or physical hardware check was run.
- **Matched SrvrOS.** The isolated build paired SrvrOS
  `ba5945d0f37d24f7f56e7052de1c896171df856b`, SrvrApps
  `5f574c75f2f737fb4c2d35d5ba1de0093ce0d7db` and SrvrUI working sources
  based on `29001462498a32ef3b8a322cc5cc69ca4ab9388c`. The SHA-256 digest of
  the sorted `include/`, `render/` and `src/` checksum manifest was
  `1623dcd37838a75da520df84d720c956ba7c5d50608fdfc9df8a01146fd18145`.
  Only trailing blank lines in two headers changed afterward. The widget,
  Settings and desktop I/O suites passed. After initializing the missing
  linenoise dependency the full image built. The theme preview and Aero
  desktop were inspected. The VM passed live and persisted theme checks with
  the temporary Settings readiness wait described above. The OS pin and
  tracked harness remain unchanged.
- **Outstanding integration check.** `make test-desktop` again failed at
  `srv_net_status_info` on both the original pinned widgets and the candidate.
  The other desktop checks do not establish a passing host session test.

### Forms and feedback, first page stack · 22 December 2026

The [settings example](../examples/settings.c) now uses [a borrowed image
button and styled text](../include/srvros/desk_content.h), and a shared
[picker popup](../include/srvros/desk_picker_field.h) for item, date and time
fields. [Semantics queries](../include/srvros/desk_semantics.h) expose
accessible names, roles, values and supported actions. Native bridges belong
to Phase 7. The slider retains fixed-point steps, so its comparison remains
partial. Text runs wrap by glyph and use the existing atlas.

The first Phase 4 [page stack](../include/srvros/desk_pages.h) tracks tab and
drawer IDs per page. Pickers exercise modal isolation and focus restoration.
The stack tests cover capture cancellation, disabled focus fallback, preserved
scroll, Back at the root and capacity failure. The next record covers the
completed list-to-detail example and portable command controls.

- **Phase 3 checks.** The settings smoke tests use keyboard and pointer events,
  change a selection, cancel with Escape, resize with a modal calendar open,
  select 29 February 2028 and midnight, then exercise Apply, Defaults and Revert.
  Core tests cover stable and invalid IDs, single confirmation, disabled peers,
  signed fractional endpoints, paused animation, clipping and stride guards
  across all three themes at both densities.
- **Windows and Ubuntu.** MSVC and MSYS2 MinGW64 passed 23/23 in Debug and
  Release. Core-only MSVC Release passed 18/18. WSLg system SDL3 and pinned
  SDL3 3.4.12 passed 23/23 in Release. Sanitizers passed 22/22 with the
  archive boundary checked separately. Installed consumers passed 10/10
  on Windows and Ubuntu. All 12 settings captures matched between native
  Windows builds, X11 and Wayland. Each driver's eight original captures
  still matched the baseline. Input was synthetic. No new macOS or physical
  hardware result is claimed.
- **Matched OS checks.** SrvrOS `ba5945d0f37d24f7f56e7052de1c896171df856b`
  and SrvrApps `5f574c75f2f737fb4c2d35d5ba1de0093ce0d7db` used SrvrUI
  working sources based on `29001462498a32ef3b8a322cc5cc69ca4ab9388c`.
  The sorted SHA-256 checksum manifest of `include/`, `render/` and `src/`
  had digest `81844eead1d2d196ff3dc5e2bdb55198b93ed608c977f7b9dced08f51a1ece5c`.
  Widget, Settings, desktop I/O, palette, calendar, slider, dialog, time,
  menu and popup checks passed. The full image built. The theme preview and
  Aero Settings desktop were inspected. The theme-profile VM passed with
  the same temporary Settings readiness wait used for Phases 1 and 2.
  The baseline and candidate both
  fail `test-desktop` on the unresolved `srv_net_status_info` symbol.
  The OS pin remains unchanged.

### Pages and commands · 22 December 2026

The [workspace example](../examples/workspace.c) combines the page stack,
tabs, a drawer, a searchable command palette, a rename prompt, a schedule
picker and confirmation dialogs. The standalone package now includes the
existing menu bar and popup. A [toolbar](../include/srvros/desk_toolbar.h)
and [nested flyout](../include/srvros/desk_flyout.h) share the same command
records. The app chooses routes and handles drafts. SrvrOS owns command
transport. Seven related command entries now have direct counterparts.
The 54 catalog ratings are unchanged because the app still assembles page
content and navigation.

- **Behavior.** At both densities the SDL tests opened a scrolled record,
  switched tabs, changed the picker, opened a submenu, blocked a background
  click and canceled the dialog. Back restored the selected row, scroll
  offset and focus. Tests also covered Apply, Revert, discard, rename,
  drawer selection, command search and three menu levels through More at
  420×500. Core tests cover disabled commands, separators, rejected cycles,
  scrollbar capture, outside release and clipped drawing with stride guards.
- **Windows and Ubuntu.** MSVC and MSYS2 MinGW64 passed 29/29 in both
  Debug and Release. Ubuntu under WSLg passed 29/29 in Release with system
  and pinned SDL3. The MSVC core-only build passed 22/22. ASan and UBSan
  passed 28/28 with the archive boundary checked in ordinary builds.
  Five external consumer tests passed against each of the five installed
  packages. All 16 pages captures matched across Windows, X11 and Wayland.
  The 12 settings and 8 default captures matched their earlier baselines.
  Input was synthetic. macOS and physical input were not retested.
- **Matched OS checks.** SrvrOS `ba5945d0f37d24f7f56e7052de1c896171df856b`
  and SrvrApps `5f574c75f2f737fb4c2d35d5ba1de0093ce0d7db` used SrvrUI
  working sources based on `29001462498a32ef3b8a322cc5cc69ca4ab9388c`.
  The sorted SHA-256 manifest of `include/`, `render/` and `src/` had digest
  `a09b658ab08e299c780def76aadf0c75b663e58faab199ae844ce70c45b97c15`.
  The new menu record matched the OS header byte for byte. The three
  existing shared Git blobs also matched, with CRLF in the Windows checkout.
  Menu, popup, widget, Settings, desktop I/O, palette, dialog, prompt and
  tab checks passed. The image built and the desktop theme VM passed with
  the temporary Settings readiness wait described above. The theme preview
  and Aero Settings desktop were inspected. Both the unchanged OS widget pin
  `4c05fc09ce101ee503b26c2b84580a0916a1bded` and the candidate failed to
  link `test-desktop` because `srv_net_status_info` is unresolved.

### Collections and gestures · 22 December 2026

The [sound library](../examples/collections.c) shows a grouped list or grid,
multi-selection, a selected-only filter, an empty state and a detail page.
The detail carousel snaps to the waveform, recording details or session
summary. The [migration guide](../README.md#collections-and-gestures) covers
reusing list templates and grouping switches. The collection uses fixed-height
rows and one trailing swipe action. Applications own model updates and
refresh completion. The sample uses generated data and simulated refreshes.

- **Bounded views.** The [traversal test](../tests/test_collection.c)
  visited all 100, 10,000 and 100,000 records in separate runs. Each used
  the same eight slots and peaked at four live views in a 70-pixel viewport
  with 20-pixel rows. The SDL scenario peaked at 16 live views in its
  48-slot pool across list, grid and compact layouts. Selection storage
  is independent of view storage.
- **Input.** Tests reordered selected records, filtered and removed the
  focused item, reset recycled slots and invalidated a press across a model
  change. The router deferred capture until a drag direction was known.
  Canceled swipes produced no action. Tests checked direct and keyboard
  activation, a single refresh request while busy, cancellation, completion,
  focus loss and Back with selection and scroll retained. Full and tiled
  repaints matched at both densities with padded stride.
- **Hosts.** MSVC and MSYS2 MinGW64 passed 36/36 in Debug and Release.
  Ubuntu under WSLg passed 36/36 in Release with system and pinned SDL3.
  MSVC core-only passed 27/27. ASan and UBSan passed 35/35 with the archive
  boundary checked in ordinary builds. All five consumer tests passed against
  each of the five installed packages. The 14 new captures matched across
  Windows, X11 and Wayland. All 36 earlier captures still matched their
  baselines. Native smoke used synthetic mouse and keyboard events. macOS,
  physical touch and hardware input were not retested.
- **Matched OS.** SrvrOS `ba5945d0f37d24f7f56e7052de1c896171df856b`
  and SrvrApps `5f574c75f2f737fb4c2d35d5ba1de0093ce0d7db` used SrvrUI
  working sources based on `29001462498a32ef3b8a322cc5cc69ca4ab9388c`.
  The sorted SHA-256 manifest of `include/`, `render/` and `src/` had digest
  `be66a554f5cd6bd2491e0c1f19c39f782990622b78090eb80f90d08af0684052`.
  Widget, table, pointer, Settings, desktop I/O, palette and tab suites
  passed. The image built and the theme VM passed with the temporary
  Settings readiness wait described above. The theme preview and Aero
  Settings desktop were inspected. The existing `test-desktop` link error
  for `srv_net_status_info` remains reproducible with both the candidate
  and original widget pin `4c05fc09ce101ee503b26c2b84580a0916a1bded`.
  The pin remains unchanged.

### Drawing and images · 22 December 2026

The [Alder Lake example](../examples/drawing.c) combines all seven shapes in
a clipped graphics view with an editable waypoint. The adjacent image view
fits, pans and zooms an illustration decoded from memory or a local BMP.
See [how to use the example](host-showcase.md#try-the-showcase) and the
[ownership and drawing contracts](../README.md#drawing-and-images).

- **Drawing.** Quadratic and cubic paths use bounded subdivision and
  caller-owned scratch. Tests cover intersecting contours under both
  [fill rules](https://www.w3.org/TR/SVG2/painting.html#FillRuleProperty),
  all three joins, repeated and collinear points, empty shapes and invalid
  input. Exhausting scratch leaves the canvas untouched. Full and tiled
  repaints matched at 1× and 2× with protected row padding. The showcase
  also checks route edits, resizing and Silver, Aero and Aqua.
- **Images.** The optional adapter checks size and dimensions before using
  [SDL3's BMP decoder](https://wiki.libsdl.org/SDL3/SDL_LoadBMP_IO). Tests
  verify row padding, channel order and repeated replacement. Missing,
  oversized and truncated inputs preserve the previous image and viewport.
  Decoding is synchronous. Network loading and additional formats remain
  outside this adapter.
- **Hosts.** MSVC and MSYS2 MinGW64 passed 42/42 in Debug and Release.
  Both opened a BMP with an accented filename and rejected a missing file.
  Ubuntu under WSLg passed 42/42 in Release with system and pinned SDL3.
  MSVC core-only passed 30/30. ASan and UBSan passed 41/41 with the archive
  boundary checked in ordinary builds. External consumers passed all three
  core tests for each of five installs and the image test for each SDL3
  install. Eight drawing captures matched across Windows, X11 and Wayland,
  and all 50 earlier captures matched their baselines. Input was synthetic.
  macOS and physical hardware were not retested.
- **Matched OS.** SrvrOS `ba5945d0f37d24f7f56e7052de1c896171df856b`
  and SrvrApps `5f574c75f2f737fb4c2d35d5ba1de0093ce0d7db` used SrvrUI
  working sources based on `29001462498a32ef3b8a322cc5cc69ca4ab9388c`.
  The sorted SHA-256 manifest of `include/`, `render/` and `src/` had digest
  `2af951e7d740cf7719ff25c394717e3fddf26225770250c770de83184d70fa62`.
  The archive check caught a dependency on `desk_damage_add`. Invalidation
  now returns the clipped rectangle for the application to queue. Widget,
  image view, decode, image job, bitmap, paint, Sketch, Settings and desktop
  I/O tests passed. The image built and the theme VM passed with the temporary
  Settings readiness wait described above. The theme preview and Aero desktop
  were inspected. The separate `test-desktop` link still fails on
  `srv_net_status_info` with both these sources and the unchanged widget
  pin `4c05fc09ce101ee503b26c2b84580a0916a1bded`.

### Host integration · 22 December 2026

The [service table](host-showcase.md#host-services) records each platform
separately. TitleBar is partial because SDL can manage hit regions and
window commands while the application implements the visual header.
The native picker is limited to a single local BMP. The showcase keeps
the previous viewport on failure, ignores completions during shutdown
and leaves the event loop with the owner.

- **Input and accessibility.** Preedit uses a clipped overlay with UTF-8
  selection. Tests cover focus loss, empty composition, commit, display
  scale and teardown at both densities. The Windows test read an accessible
  description back through MSAA, verified edit contents were omitted and
  checked cleanup. Windows SAPI initialization and injected announcement
  callbacks passed. No audible speech, physical IME, screen reader or
  monitor transition was tested.
- **Selection.** Native Windows Open and Cancel passed with a UTF-8 BMP
  filename. WSLg without a dialog provider returned an error. In a separate
  X11 session Zenity exposed an empty string on cancellation. The adapter
  accepts both that form and an empty list. Open and Cancel then passed
  with both Linux SDL versions. Tests also cover synchronous
  and threaded callbacks, unavailable backends, short buffers, cancellation
  and late completion after teardown.
- **Hosts.** MSVC and MSYS2 MinGW64 passed 46/46 in Debug and Release.
  Both Ubuntu SDL builds passed 46/46. The MSVC core-only suite passed
  30/30. MinGW64 passed 46/46 with native providers disabled. ASan and
  UBSan passed 45/45 with the archive boundary checked in ordinary builds.
  Five consumer tests passed against each of four installed SDL packages. All 68
  captures matched across the two Windows builds, X11 and Wayland. The 50
  earlier captures outside the revised drawing example retained their
  baselines. macOS is untested for this phase.
- **Scope.** No portable source or header changed in this phase. The
  Phase 6 manifest was rechecked against `include/`, `render/` and `src/`.
  The matched SrvrOS results and baseline desktop link failure above still
  apply. No OS pin changed.

#### Conditional providers

No current application in the showcase or matched SrvrApps sources needed
a geographic map or embedded browser. The Alder Lake diagram has local
coordinates. It supplies no geographic projection or map overlays. Map,
WebView, HybridWebView and BlazorWebView therefore remain absent on all
hosts. No provider was installed as a project dependency.

| Candidate | Decision needed for a real consumer |
|---|---|
| Geographic map | Compare [MapKit](https://developer.apple.com/documentation/mapkit/mkmapview) on macOS and suitable Windows and Linux providers. Verify distribution and tile terms, attribution, costs, projection, pin and shape overlays, input ownership and cancellation of outstanding requests. |
| Browser | Evaluate [WebView2 distribution](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/distribution) on Windows, [WebKit](https://developer.apple.com/documentation/webkit/wkwebview) on macOS and [WebKitGTK](https://webkitgtk.org/) on Linux. Before adoption measure installed size, check redistribution and update terms, and demonstrate navigation policy, focus, IME, callbacks and process teardown in SDL. |
| Hybrid and Blazor | Prove message origin, lifetime and cancellation separately from page display. [Blazor Hybrid](https://learn.microsoft.com/en-us/aspnet/core/blazor/hybrid/) additionally requires managed hosting and local interop. Measure the selected runtime and its distribution requirements on each target. |

### Checks for each phase

Keep the eight direct matches under regression throughout · `Button`, `CheckBox`,
`Entry`, `Editor`, `SearchBar`, `Label`, `ProgressBar`, `BoxView`.

| Change | Evidence required |
|---|---|
| Portable API | Start with [core-only CTest](host-showcase.md#core-only-build). Add focused cases, run the ordinary archive boundary check and compile an installed consumer. Keep C11, caller-owned state and themes, and zero toolkit allocations, I/O or hidden loops. |
| Geometry, drawing or interaction | Follow the [density contract](render-density.md). Compare full and clipped repaint with padded stride and guard pixels at 1× and 2× across Silver, Aero and Aqua. Exercise focus, keyboard traversal, pointer capture and cancellation. |
| SDL3 and showcase | Run [standalone CTest and smoke](host-showcase.md#verification-and-limits). Record native results separately for Visual Studio, MSYS2 MinGW64, macOS and Linux. Distinguish dummy, WSLg, physical input and hardware evidence. |
| Core or renderer consumed by SrvrOS | Use a matched checkout and follow [integration instructions](../AGENTS.md). From the OS root run `test-widgets`, affected control tests, `test-desktop`, `test-desktop-io` and `widget-theme-preview`. Inspect the preview and a representative desktop in a matched full-image VM. Run one build or VM harness at a time per checkout. |

Use a separate matched checkout to verify the original pin before testing a
candidate under `userspace/widgets`. Publish SrvrUI before
updating the OS pin and record the exact tested SrvrUI, SrvrOS and SrvrApps
revisions. Leave application behavior in SrvrApps and transport in SrvrOS.

At each phase exit, update the [comparison](maui-comparison.md) with the API,
example, tested revision, remaining limitations and host evidence. Promote a
row to **Direct** only when the public facility performs its primary job.
Keep migration recipes, manual composition and host-specific results explicit.
A completed phase need not turn every assigned entry into a direct match.
