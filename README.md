# SrvrUI — native desktop widget library

Start with [AGENTS.md](AGENTS.md), the [host build guide](docs/host-showcase.md)
and the [widget development skill](.agents/skills/srvrui-widget/SKILL.md).

Explicit [1x/2x backing density](docs/render-density.md) keeps widget geometry
logical and adds native 2x font coverage. Existing canvases default to 1x.

The portable core and optional SDL3 adapter now have a standalone CMake build.
See [the host guide](docs/host-showcase.md) for macOS, Windows and Linux WSLg showcases, reproducible
SDL3 dependency, embedding contract, tests and current platform limits.
The [host service table](docs/host-showcase.md#host-services) separates native
window controls, file selection, preedit and focus announcements by platform.

The [.NET MAUI control comparison](docs/maui-comparison.md) maps each catalog
entry to portable SrvrUI APIs and explains what the application must supply.
The [phased implementation plan](docs/maui-implementation-plan.md) starts
with reusable layout and composition in the SDL3 showcase.

The new desktop's shared controls live here. Files, Text and subsequent native
apps should use and extend this library rather than maintain private controls.
The base C API is `include/srvros/desk_widgets.h`, with focused headers for richer
controls and models; the build produces
`build/userspace/widgets/libdeskwidgets.a`. It is independent of the legacy
`ui.h` / `gui2.h` implementations.

The optional [file chooser controller](https://github.com/PaulMDemers/SrvrOS/blob/main/docs/desktop-chooser.md) belongs to
`userspace/desktop_runtime`, above this library. Text and Preview share its
asynchronous browse/cancel ownership while the picker widget remains pure.

## Component map

| Need | Shared API | Application example |
| --- | --- | --- |
| Theme, labels, buttons, scrollbars | `desk_widgets.h` | Every native app |
| Horizontal and vertical stacks, titled panels | [`desk_layout.h`](include/srvros/desk_layout.h) | SDL3 showcase |
| Grid tracks, spans and wrapped labels | [`desk_grid.h`](include/srvros/desk_grid.h) | [Settings form](examples/settings.c) |
| Two panes, overlays and wrapping action rows | [`desk_adaptive.h`](include/srvros/desk_adaptive.h) | Default showcase and Settings |
| Scrollable layout and clipped input | [`desk_viewport.h`](include/srvros/desk_viewport.h) | Settings form |
| Switch, stepper, fixed-point conversion and activity indicator | [`desk_form.h`](include/srvros/desk_form.h) | Settings form |
| Image buttons and styled text runs | [`desk_content.h`](include/srvros/desk_content.h) | Clear profile name and session note |
| Item, date and time fields | [`desk_picker_field.h`](include/srvros/desk_picker_field.h) | Backup schedule |
| Accessible control properties | [`desk_semantics.h`](include/srvros/desk_semantics.h) | Form and picker queries |
| Page history and modal focus | [`desk_pages.h`](include/srvros/desk_pages.h) | [Workspace library](examples/workspace.c) and Settings popups |
| Toolbar and nested menus | [`desk_toolbar.h`](include/srvros/desk_toolbar.h), [`desk_flyout.h`](include/srvros/desk_flyout.h) | Workspace actions and overflow |
| Repeated child frames | [`desk_repeat.h`](include/srvros/desk_repeat.h) | Recording review switches |
| Virtual rows, grids and selection | [`desk_collection.h`](include/srvros/desk_collection.h) | [Sound library](examples/collections.c) |
| Routed swipe actions and refresh | [`desk_collection_view.h`](include/srvros/desk_collection_view.h), [`desk_gesture.h`](include/srvros/desk_gesture.h) | Open a recording or refresh the library |
| Snapping pages and position markers | [`desk_carousel.h`](include/srvros/desk_carousel.h) | Recording details |
| Exclusive radio groups | [`desk_choices.h`](include/srvros/desk_choices.h) | Showcase appearance selector |
| Text wrapping and focus/capture routing | `desk_flow.h`, `desk_ui.h` | Files, Clock |
| Text storage, history and editing | `desk_text.h`, `desk_edit.h` | Text |
| Literal search and replacement | `desk_text.h`, `desk_searchbar.h` | Text |
| Lists and sortable tables | `desk_list.h`, `desk_table.h` | Files, System, Find Files |
| Choices, sliders and tabs | `desk_widgets.h`, `desk_slider.h`, `desk_tabs.h` | Settings, Sketch, System |
| Menus and contextual popups | `desk_menu.h`, `desk_popup.h` | Desktop shell, Files |
| Prompts, dialogs and file picking | `desk_prompt.h`, `desk_dialog.h`, `desk_file_picker.h` | Text, Files, Sketch |
| Information fields | `desk_properties.h` | Files item information |
| Wrapped structured documents | `desk_document.h` | Help, Network Utility |
| Custom drawing and invalidation | [`desk_graphics.h`](include/srvros/desk_graphics.h) | [Alder Lake trail map](examples/drawing.c) |
| Shapes, curves and compound paths | [`desk_shapes.h`](include/srvros/desk_shapes.h), [`desk_vector.h`](include/srvros/desk_vector.h) | Trail map and [landscape](examples/landscape.c) |
| Images and pan/zoom | [`desk_image.h`](include/srvros/desk_image.h), optional [SDL3 BMP loader](adapters/sdl3/srvrui_sdl3_image.h) | Preview and the SDL3 overlook |
| Bitmap history, drawing and colors | `desk_bitmap.h`, `desk_paint.h`, `desk_color_panel.h` | Sketch |
| Terminal model and view | `desk_terminal.h`, `desk_terminal_view.h` | Terminal |
| Calendar, durations, timers and notices | `desk_calendar.h`, `desk_time_model.h`, `desk_notice.h` | Desktop, Clock |
| Launcher-style matching | `desk_palette.h` | Desktop launcher |
| Paths, directory snapshots and search results | `desk_path.h`, `desk_listing.h`, `desk_file_search.h` | Files, picker, Find Files |

The sections below document ownership and limits for these APIs. Their headers
are the authoritative declarations. For desktop workflows and keyboard shortcuts,
see the [native desktop guide](https://github.com/PaulMDemers/SrvrOS/blob/main/docs/native-desktop.md).

## Stacks and panels

Use `desk_stack_layout` to arrange a row or column in logical pixels.
The caller supplies separate item and output arrays. For example, a fixed
label and a flexible field can share one row.

```c
#include <srvros/desk_layout.h>

int field_row(struct desk_rect bounds, struct desk_rect frames[2]) {
    const struct desk_layout_item items[] = {
        {.minimum=100},
        {.minimum=60, .preferred=160, .weight=1}
    };
    struct desk_stack row = {.axis=DESK_HORIZONTAL, .padding=4, .gap=8};
    return desk_stack_layout(bounds, row, items, 2, frames, 2);
}
```

Apply frames on success. On `DESK_LAYOUT_NO_SPACE`, retry with a compact
arrangement. Invalid inputs return `DESK_LAYOUT_INVALID`. Both leave previous
frames untouched. The stack satisfies minima, shares space toward preferred
sizes, then distributes the surplus by weight. With no weights, unused space
stays at the end. Collapsed items receive empty frames without consuming gaps.
Keep their controls out of focus traversal by disabling them during configuration.

Nest another stack in a returned rectangle or pass it to `desk_panel_configure`.
Use the resulting `content` frame to configure children. Draw the background and
caption with `desk_panel_draw` before drawing the controls. For custom painting,
save the clip returned by `desk_panel_clip` and restore it with `desk_clip`.
The flat router tests whole frames. Keep controls inside a panel or attach a
viewport for clipped interaction. The [showcase](examples/showcase.c) uses
`desk_two_pane_layout` to stack Notes and Collection below 700 logical pixels.

## Adaptive settings form

Run `showcase --settings` to try the [session-only example](examples/settings.c).
Its grid puts each label above its field when the inner width drops below 530
logical pixels. Fixed, automatic and weighted tracks can span up to 32 rows or
columns per axis. Supply intrinsic widths and a line bound for wrapped text.
The grid measures text once at the resolved width. Its returned height can
exceed the available height. Use that extent to size a scrollable document.

1. Zero-initialize a `desk_viewport` and attach it with `desk_ui_set_viewport`.
   Keep the viewport alive while attached. Retain each unscrolled rectangle
   relative to the content origin.
2. On resize, call `desk_viewport_configure`, translate each rectangle with
   `desk_viewport_place`, configure controls and call `desk_ui_layout_changed`.
3. When layout, focus or input returns `DESK_UI_SCROLLED`, translate and
   configure the controls again before the next input or draw. Skip
   `desk_ui_layout_changed` for that translation so a drag stays captured.
   On SDL3, call `srvrui_sdl3_sync_text_input` after placement.
4. Intersect custom drawing with the viewport clip and restore the original
   clip. `desk_ui_draw` handles the controls and scrollbars. Tab reveals focus
   and a scrolling child passes unused wheel movement to its parent.

The router still accepts 40 controls. Rebuild clients that embed `desk_ui`
because the optional viewport pointer changes its size.

To migrate a legacy MAUI Frame, follow the example's `desk_panel_configure`
and `desk_panel_draw` calls. Enable the theme border and reserve an inset in
the panel or pad the inner grid. The panel draws no drop shadow.

The example uses `DESK_CONTROL_SWITCH` and `DESK_CONTROL_STEPPER` for keyboard
and pointer input. The line-spacing slider stores hundredths and displays
them through `desk_slider_to_parts`. The host supplies the phase to
`desk_indeterminate_draw` and stops requesting animation frames when disabled.

## Picker fields and modal input

The [settings form](examples/settings.c) uses one caller-owned popup for
three fields. Keep the form and popup at stable addresses. A picker holds
a committed item ID, Gregorian date or hour and minute. The owner formats
the field's display text. Keep item storage available for subsequent opens.

1. Configure the field's button and register `DESK_CONTROL_PICKER_FIELD`
   with a descriptive label. On `DESK_PICKER_OPEN`, open the popup and
   call `desk_pages_open_modal` with its router.
2. Route events only to the active UI. Pass its returned actions to
   `desk_picker_popup_update`. For Escape, pass a nonzero cancel argument.
   The draft stays private until confirmation. A confirmed choice yields
   one `DESK_WIDGET_ACTIVATED` and adds `DESK_WIDGET_CHANGED` if the value
   changed. Cancellation emits neither.
3. When the popup field becomes null, close the modal and refresh formatted
   values. The page stack restores focus by ID. In an SDL3 app, switch the
   adapter to `desk_pages_ui` and resynchronize text input on each transition.

`desk_pages` borrows up to 16 page routers and 8 modal routers. Each entry
needs a unique nonzero ID. A failed push or Back at the root leaves the stack
intact. The application creates screens and handles routes, drawing and prompts.

## Pages and commands

Run `showcase --pages` to try the [workspace library](examples/workspace.c).
The library and detail page keep separate routers. The active page stores tab
and drawer choices by ID. A modal temporarily receives all input. Closing it
restores the previous router and its focus. Back from detail also preserves
the list selection and scroll position. The example owns all edits and asks
before discarding a changed draft.

Use the same [command records](include/srvros/desktop_menu.h) in a toolbar,
menu bar, popup or nested flyout. Shortcut strings are display labels. The
application maps keys and executes commands.

1. Register `desk_toolbar_init` once with stable, borrowed items. Each command
   and the More button need a distinct nonzero router ID. Allow one registration
   per command plus More. The toolbar accepts up to 32 commands.
2. Call `desk_toolbar_layout` on resize, then `desk_ui_layout_changed` after
   configuring the remaining controls. The toolbar exposes its hidden commands
   through `overflow` and `overflow_count` in their original order.
3. Initialize a `desk_flyout` and attach it with `desk_ui_set_flyout`. On More,
   pass the overflow items to `desk_flyout_open`. Each submenu definition maps
   a parent command ID to child rows. Keep definitions and rows alive while
   open. Paths may span four levels including the root.
4. Route input and drawing through the active `desk_ui`. While the flyout
   owns input, suppress page shortcuts. Handle `DESK_WIDGET_ACTIVATED` once
   using the returned command ID. An outside press dismisses the menu and
   consumes its release. Resynchronize SDL text input after opening a flyout
   or changing the active router.

## Collections and gestures

Run `showcase --collections` to browse [10,000 generated recordings](examples/collections.c).
The example supplies 48 reusable presentation slots and space for 64 selected IDs.
The catalog and review flags belong to the application. The number of controls
registered with the router stays constant as the catalog grows.

### Moving a list to a collection

1. Zero-initialize a `desk_collection_view`. Call `desk_collection_init` on its
   `collection` with a slot array, a selection array and the model callbacks.
   Register the view once as `DESK_CONTROL_COLLECTION`. Set `multiple` to let
   clicks and Space toggle selection. Enter activates the focused record.
2. Supply a `get` callback that returns a stable 64-bit ID for each visual
   row and column. Return zero for a missing tile. A header in column zero
   spans the row. Call `desk_collection_view_configure` with the number of
   visual rows including headers, the column count and a fixed row height.
   Allow `(inner_height / row_height + 2) * columns` slots for partially
   visible rows. The view reserves two vertical pixels for its border.
3. Reset any per-slot state in `bind`, including on invalidation. The draw
   callback receives a clipped frame, selection and focus. Use that frame
   immediately. It can move during a swipe. Keep edits in the model under
   the item ID. One slot can represent many different IDs over its lifetime.
4. Reconfigure after sorting, filtering or changing the row count. For a
   data change with identical geometry, `desk_collection_refresh` rebinds
   the pool. Filtered selections survive. Call `desk_collection_forget`
   for permanent removals. If the focused item disappears, focus moves
   to the first available item. `desk_collection_focus` reveals an ID.
   Visible IDs use the pool for lookup. Resolving an offscreen ID or
   rechecking focus after a sort may scan the model.
5. Set `action_label` to enable a trailing swipe action. Handle
   `DESK_COLLECTION_ACTION` using `view.action_id`. Set `refresh_enabled`
   to receive `DESK_COLLECTION_REFRESH` once per pull or F5 request.
   Finish or cancel the work in the app and call
   `desk_gesture_refresh_complete(&view.gesture)`. Request a repaint.

The router tracks a candidate press separately until the drag direction is
known. Continue sending held pointer motion and release even before
`desk_ui_captured` becomes true. Model rebinding, focus loss and resizing
invalidate active presses. The SDL3 adapter handles these transitions.

### Grouped forms and paged content

For legacy TableView-style settings, group ordinary controls under headings.
Use `desk_repeat_stack` to give each repeated child a frame and configure it
in a caller-supplied builder. The example uses this for the Review and Delivery
switches. Keep `desk_table` for sortable data columns.

Register a `desk_carousel` as `DESK_CONTROL_CAROUSEL`, supply its page drawing
callback and configure the count. The carousel clips the current and adjacent
pages during horizontal drags. A quarter-width drag advances one page on
release. Left, Right, Home and End navigate by keyboard. The position markers
follow the selected page and show at most nine positions.

## Drawing and images

Run the showcase with `--drawing` to edit a trail and zoom into an illustration.
The [map callback](examples/drawing.c) uses all seven shape APIs. Configure a
zeroed `desk_graphics` with a frame, draw callback and borrowed context.
`desk_graphics_draw` intersects the canvas clip with the frame, calls the
callback in canvas coordinates and restores the clip. Map pointer coordinates
with `desk_graphics_map_point`. When the model changes, pass local damage to
`desk_graphics_invalidate` and add the returned canvas rectangle to the
application's damage list. Invalidate both frames when moving the view.

Use logical pixels and packed RGB colors. Rectangles, independently rounded
corners and ellipses use inside strokes. Lines, polylines, polygons and paths
use centered strokes with butt caps. Set `filled` to paint the interior and
`width` to zero to omit the stroke. Vector coordinates range from −32767 to
32767 and stroke widths from 0 to 4096. Choose round, bevel or miter joins.
Miters beyond four stroke radii fall back to bevels.

Path commands specify the endpoint before any quadratic or cubic control
points. Start each contour with `DESK_MOVE_TO`. Filling implicitly closes
open contours under the nonzero or even-odd rule. Use `DESK_CLOSE` to stroke
the closing edge. Supply one scratch slot per flattened point for paths,
polylines and polygons. A curve can require many slots. On
`DESK_VECTOR_FULL`, retry with more space. Failed calls leave pixels intact.

The optional `SrvrUI::srvrui_sdl3` target supplies `srvrui_sdl3_image.h`.
Pair one zeroed owner with one initialized image view. Load a local BMP by
UTF-8 path or pass encoded bytes to `srvrui_sdl3_image_load_memory`. On
success the owner releases the previous buffer and the view borrows the new
pixels. Failure returns −1 and preserves the pixels, zoom and pan.

```c
struct desk_image view;
struct srvrui_sdl3_image owner = {0};
desk_image_init(&view);
desk_image_configure(&view, (struct desk_rect){0, 0, 320, 240}, 1);
if (srvrui_sdl3_image_load_file(&owner, &view, "overlook.bmp") == 0) {
    /* Draw the view and route input while the owner is alive. */
}
srvrui_sdl3_image_destroy(&owner, &view);
```

The loader checks file size, dimensions and pixel count against the shared
image limits. It performs synchronous local decoding and does no network I/O.
SrvrOS Preview retains its [separate image worker](#image-view-and-folder-snapshots).

## Content and semantics

`desk_image_button_set` borrows immutable ARGB pixels with stride in pixels.
An image button uses ordinary button input. Its router label names the action.
`desk_runs_height` and `desk_runs_draw` share glyph-boundary wrapping for
UTF-8 runs with individual fonts and colors. They honor explicit newlines.

`desk_semantics_query` reads supported form controls by registration and
returns a role, name, current value, enabled and focused state, and available
actions. Names and text are borrowed. Disabled controls report no actions.
Use `desk_semantics_indicator` for indeterminate progress. The optional
[announcement adapter](adapters/sdl3/srvrui_sdl3_access.h) formats a focused
snapshot for an application callback, a Windows MSAA client description
or optional Windows speech. It skips edit contents.
A full screen-reader tree and assistive action routing remain open.

## SDL3 host services

The [showcase](examples/showcase.c) demonstrates each adapter. Launch it with
`--titlebar` to try a draggable Alder Lake header with window buttons. Use
Open or Ctrl/Command+O to choose a BMP. Native decorations remain the default
for `--drawing`. Add `--speak` for optional focus speech on Windows.

- [Window chrome](adapters/sdl3/srvrui_sdl3_chrome.h) borrows the SDL host
  and uses logical drag and exclusion rectangles. The app draws its own
  controls, handles close requests and detaches the callback before teardown.
- [File selection](adapters/sdl3/srvrui_sdl3_picker.h) accepts one asynchronous
  request at a time. Poll on the main thread and load only a successful path.
  Keep pumping events until the native dialog finishes before quitting SDL.
- [Text input](adapters/sdl3/srvrui_sdl3.h) keeps uncommitted UTF-8 separate
  from the document. Render the preedit overlay after controls and before
  presentation. Rebuild consumers with the matching adapter header.

These services live outside the portable widget and rendering libraries.

## Adding a native application

For multiple windows, use the optional [window/model ownership
layer](https://github.com/PaulMDemers/SrvrOS/blob/main/docs/desktop-window-ownership.md) in `userspace/desktop_runtime`.
Normal Text and Files share its stable allocations, owned-dialog routing,
sequential Quit and explicit accepted-work retirement. It adds no fixed window
count and keeps allocation/transport outside the pure widgets. Read the
[application lifecycle
contract](https://github.com/PaulMDemers/SrvrOS/blob/main/docs/desktop-application-lifecycle.md)
for shared connections, parented dialogs and cooperative Quit. Use the packet
version in the matched SrvrOS checkout. `desk_app` is the per-window interface. The single-window sequence below
is not a reason to create a new process or transport for each document. Read the
[desktop API evolution](https://github.com/PaulMDemers/SrvrOS/blob/main/docs/desktop-api-evolution.md) for allocation budgets
and the distinction between window growth and process/descriptor limits.

Keep one application-owned state object containing its `desk_app` transport,
control instances, document/model state and any worker jobs. `deskclock` is a
useful composed-control example; `desknet` demonstrates bounded read-only jobs,
and `deskfind` adds validation and sorting of worker-produced results. Do not
start from the old `gui2` apps.

1. Initialize the pure models and register controls once with stable, nonzero
   IDs through `desk_ui_add`. Item arrays, label strings and model buffers must
   outlive every control that borrows them. Check initialization failures.
2. Open the surface with `desk_app_open`. On configure, recompute content-space
   rectangles, configure controls, and call `desk_ui_layout_changed`. Layout may
   cancel capture and repair focus. Test at the minimum 280×240 client size as
   well as the normal size; hide secondary content before making primary
   controls unreachable.
3. Poll transport in bounded batches. `desk_app_poll` returning 2 means it handled
   an internal transport event, not an application action. Route window focus,
   key, pointer, scroll and cancellation events to the appropriate model or
   router. Respect modal ownership. A control's REDRAW/CHANGED/ACTIVATED flags
   request application behavior; controls do not call application callbacks.
4. Advance file/image/diagnostic/clipboard jobs without blocking. Completion
   applies to the snapshot that started the job. Recheck document revisions,
   selections and destinations before accepting delayed results. Sanitized text
   and validated metadata reach controls; raw worker bytes do not.
5. Publish menu snapshots and service `desk_app_menu_tick`. Use the same action
   handlers for shortcuts, menu commands and contextual actions. Global heading
   names **SrvrOS**, **Arrange** and **Window** are reserved. Apps may publish
   at most 32 entries and four headings; the shared popup model supports up to
   32 rows per group and scrolls when the screen cannot display them all.
6. Draw only when `desk_app_canvas` returns 1. Present through
   `desk_app_present`; never retain and mutate a sealed pixel buffer while the
   compositor owns it. Keep polling releases/configures even when no repaint is
   needed. Mark the window dirty after model or layout changes.
7. Close jobs and transport on exit. Unsaved work needs a visible decision.
   Canceling a read-only child and interrupting an accepted file mutation have
   different contracts. Preserve a worker's result until the parent has reaped it.

The client runtime lives under `userspace/lib`, outside this archive:

| Runtime service | Contract |
| --- | --- |
| `desk_app.h` | One-window surface, transport, menu, title and launch lifecycle |
| `desk_clipboard.h` | Asynchronous shared clipboard; caller checks stale edits |
| `desk_file_job.h` | Persistent bounded file requests; inspect response status, not just transport completion |
| `desk_image_job.h` | Cancelable read-only decode; take owned pixels and release with returned dimensions |
| `desk_command_job.h` | Explicit argv, read-only child, bounded output and timeout/cancel; never use for a mutating command |
| `desk_capture_job.h` | Owned bitmap snapshot and verified background file save; close does not kill an accepted writer |
| `desk_notify.h` | Bounded asynchronous desktop notification publication |

Add focused model/controller host checks, including clipped/tiled drawing and
capture cancellation if adding a control. Then exercise the real workflow in a
disposable VM and independently check saved bytes. Register new product apps in
the shared application catalog, add a contextual Help topic, and extend the
lifecycle check. An app's private test UI is not a reason to add a duplicate
widget implementation.

## Boundaries

- **Renderer** (`desk_render.h`): pixels, glyphs, rectangles and damage.
- **Widget library**: theme, control geometry, interaction state and drawing.
  State belongs to each client instance. No allocation, syscalls, IPC, file
  access, logging, hidden event loop or application callbacks occur here.
- **Client/application**: layout, event routing, focus ownership, document model,
  application actions, file work, dirty tracking and surface commits.
- **Compositor**: window management, cross-window focus/capture, input transport
  and presentation. It uses the shared menu control for global UI, but does not
  own application documents.

Control drawing intersects the incoming canvas clip and preserves it. This
supports parent clipping and damage redraw without controls repainting outside
their assigned area. Coordinates and rectangles use the renderer's pixel units
and half-open bounds. Applications supply explicit frames; no implicit layout
tree or dynamic object graph is introduced yet.

## Base controls

- Immutable `desk_theme_silver` and compatible `desk_theme_quiet` with cool silver surfaces, blue focus and selection,
  fonts and spacing. `desk_theme_configure()` resolves caller-owned Blue/Graphite/Teal
  palettes and Solid/Subtle/Clear chrome. `desk_theme_glass()` provides clipped,
  rounded destination blending without allocations or neighboring-pixel sampling.
  `desk_theme_configure_style()` selects complete Silver, Aero or Aqua profiles
  with the same geometry and interaction contracts. Aero adds luminous bevels
  and stronger cool selection; Aqua uses neutral silver and softer controls.
  The original configure function remains a Silver wrapper. `style=0` preserves
  custom initializers; selection and field primitives share the profile rules.
  Applications use SrvrOS's `desk_app_theme()` adapter for each window's current
  authoritative appearance. See the [global theme contract](https://github.com/PaulMDemers/SrvrOS/blob/main/docs/desktop-theme.md).
  Pass an application-owned copy for a different theme. The appended `field` and `shadow` colors fall back to `surface` and `border` when zero, preserving older custom initializers.
- Clipped labels and rectangle containment/inset helpers. A shared 11×8 native
  checkmark draws menu and checkbox state without depending on font coverage.
- Vertical scrollbar with independent content/viewport extents, bounded wheel
  deltas, thumb grab offset, page clicks and captured drag outside the track.
  Release applies its final coordinate. Cancellation, geometry changes and
  non-scrollable content disarm it. Empty/tiny frames are valid no-op layouts.
- Button with press feedback, release-inside activation, cancellation, disabled
  state, focus indication and an abstract keyboard activation event. A press
  beginning outside never activates it. Disable, resize and focus loss disarm it.
  `desk_button_centered` optionally centers short labels, as used by Calculator.

The existing `/fat/bin/deskclient` study now uses the shared scrollbar and a
Text size button. Ctrl-L remains its keyboard shortcut. The content, typing
strip and document state are still study code; this is not yet a text editor.
The app adapts `desk_packet` to toolkit events, so control code has no dependency
on the transport packet or protocol version.

## Ownership and event contract

Zero-initialize state once, then call `*_configure` on layout/enable changes.
Do not mutate the state fields directly. Configuring a changed frame cancels
capture; the application must mark affected areas dirty after configuration.
`*_event` returns a bitmask: REDRAW requests visual invalidation, CHANGED reports
a value change, and ACTIVATED reports an action to perform in application code.

For example, a client with a `desk_button save` routes an event as follows:

```c
unsigned result = desk_button_event(&save, event);
if (result & DESK_WIDGET_REDRAW) dirty = 1;
if (result & DESK_WIDGET_ACTIVATED) request_save(document);
```

`request_save` is application behavior, outside the toolkit. File work must not
block the application's input/render path as that workflow is developed.

Route pointer events to the relevant control, retaining its capture through
release outside the frame. Send CANCEL when the compositor cancels capture;
send FOCUS_OUT when a control loses keyboard focus. Focus and pointer capture
are separate. A keyboard router sends ACTIVATE only for the focused control,
after interpreting the app's key bindings. The button itself does not infer a
key from console bytes or steal input from another control.

The legacy study retains its original bindings. The application desktop now
uses structured key/modifier events, explicit focus notifications and Alt-Tab
for window switching. Within-window Tab/Shift-Tab traversal, editing selection
and shared clipboard actions are handled by the router and client runtime
described below; widgets remain independent of the IPC transport.

## Build and verification

```sh
tools/host-env.sh make widget-library
make test-widgets test-desktop test-desktop-io
tools/host-env.sh make -j2 all
tools/host-env.sh python3 tools/desktop_compositor_smoke.py --resolution 1280x800
```

Consumers add `-I userspace/widgets/include` and link `libdeskwidgets.a` before
the existing renderer/runtime objects or library. The `DESKCLIENT_OBJ` and
`USER_DESKCLIENT` rules in the root Makefile provide the first integration.
The public API is an evolving source API, not a promised stable binary ABI.

Host tests exercise capture, page clicks, outside release, cancellation,
resize/content changes, disabled controls, focus, abstract keyboard activation,
integer extremes, tiny frames and nested clipping. Full-frame rendering must
match tiled rendering, including stride/guard preservation. QEMU exercises the
library button and scrollbar through actual client/compositor IPC alongside
the existing focus, move, resize, close and lifecycle regression.

Initial verification on 2026-10-18: full OS build, widget/desktop/I/O host suites,
widget address/undefined-behavior sanitizers and the 1280×800 QEMU compositor
regression passed. The rendered study was visually checked. Archive symbol
inspection showed only renderer/font dependencies, with no runtime I/O or
allocation dependencies. Evidence is retained at `build/review/widgets-20261018/`.
This extraction has not been deployed to the laptop; the accepted hardware boot
and its independent backup remain available.

`make test-widget-boundary` (also included in `test-widgets`) inspects the archive's
external symbols with `HOST_NM` (default `nm`). Its allowlist contains renderer
primitives and pure memory/string/formatting helpers. New OS, allocation, file,
network, logging or threading imports fail the check. This enforces link
boundaries; it does not replace review of runtime behavior. To inspect the
freestanding archive as well:

```sh
python3 tools/check_widget_boundary.py build/tests/widgets/libdeskwidgets.a build/userspace/widgets/libdeskwidgets.a
```

## Extending the library

Add controls as useful workflows require them. Layout, focus traversal, fields,
lists, editors, dialogs and menus are now shared components. Selection, caret
and scrolling behavior belongs here;
directory enumeration, document storage, save policy and unsaved-change decisions
belong to the applications. Keep the editor's document model separate from its
view so storage and large-document behavior can be tested without rendering.

Preserve the accepted desktop/I/O checkpoint while replacing the study content
incrementally. Toolkit changes need focused host and QEMU checks; request a new
physical trial when a meaningful workflow or input behavior is ready to assess.

## Editor, lists and focus (2026-10-18)

The toolkit now also exports `desk_text.h`, `desk_edit.h`, `desk_list.h` and
`desk_ui.h`. `desk_text_buffer` uses two caller-owned buffers, validates UTF-8,
tracks caret/anchor byte boundaries and offers one-level undo/redo by default.
Attach a caller-owned `desk_text_history` and payload arena for up to 256 edit
records, bounded by both record count and byte storage. Each record stores only
deleted/inserted bytes and the original selection; old records are evicted when
needed. A new edit after undo discards the redo branch. Loads clear history;
saving is outside the model and does not clear it. The arena must fit twice the
maximum document size so every valid edit remains undoable. Use
`desk_text_buffer_can_undo` for menu availability and `text.data` for content,
since the default buffers swap roles. Text allocates a 256 KiB history arena;
allocation failure retains single-step undo. Editing is codepoint-based;
grapheme clusters, shaping and composition remain future work. The view supports selection, keyboard navigation, word movement, clipping,
caret reveal and scrolling, independently of storage. The app chooses capacity;
Text currently allows 64 KiB.

`desk_list` borrows item strings and metadata from its caller, and provides
selection, keyboard navigation, double-click activation and a shared scrollbar.
`desk_ui` routes Tab/Shift-Tab, focus, primary-pointer capture and normalized
keyboard events across stable control IDs. Register controls once, configure
frames/enabled state during layout, then call `desk_ui_layout_changed`.
Window focus loss, cancellation and layout changes cancel pointer capture.

The common `desk_app.h` client runtime owns surface/IPC lifecycle. It is separate
from this library. Files and Text use a persistent `deskfs` worker with bounded,
nonblocking request/response polling; widgets never perform file operations.

Lists also support timed ASCII name-prefix selection (using key-event timestamps)
and repeated-letter cycling. The shared clipboard transport lives in the client
runtime (`desk_clipboard.h`), outside the toolkit; editor actions request it and
the app rechecks selection/revision before applying asynchronous results.

## Terminal screen and view

`desk_terminal.h` is a bounded screen model. Callers supply scrollback rows and
an alternate-screen buffer. It parses arbitrarily fragmented UTF-8 and a useful
ANSI/VT subset: cursor movement, erase/insert/delete, margins, scrolling,
16/256/RGB colors, basic rendition, alternate screen, cursor visibility,
application cursor mode and bracketed-paste mode. Responses to cursor/status
queries are queued for the application to send. OSC/DCS strings are consumed
without clipboard, filesystem, title or other side effects. Sequence meanings
are checked against the [xterm control-sequence reference](https://invisible-island.net/xterm/ctlseqs/ctlseqs.html).
This is a subset, not a complete xterm or VT100 implementation.

`desk_terminal_view.h` supplies monospace drawing, clipped colored cells,
selection/copy, the shared scrollbar, output-following/scrollback anchoring,
pointer capture and keyboard-to-terminal encoding. Applications own PTYs,
clipboard transfers, paste policy, command lifetime and input/output queues.
The Terminal app demonstrates this separation. It uses bounded batches on both
sides of a nonblocking master descriptor and retains a completed session for
inspection until its window is closed.

The model accepts at most 160 columns and 64 visible rows. The app retains 576
rows including the visible screen; resizing preserves the cursor and retained
rows but does not reflow text. Cells hold one Unicode scalar; shaping, combining
marks and double-width glyphs remain future work. Selection is canceled on new
output or resize. Terminal key shortcuts use Ctrl-Shift-C/V for copy/paste and
Ctrl-C for the foreground command; Shift-PageUp/PageDown scroll history.


## Menus and application commands

`desk_menu.h` is an owned, bounded menu bar and popup control with release-based
pointer activation, press-drag selection, hover switching, F10/arrow/Home/End
navigation, Escape cancellation, disabled items, checkmarks and shortcut labels.
It validates UTF-8 labels and unique action IDs. Flat headings group at most
32 rows each by default; inline snapshots contain 96 entries and eight headings.
`desk_menu_bind_storage` borrows caller-owned larger item storage, copies the
existing snapshot and disarms pending pointer activation. Larger groups remain
scrollable; group count and arithmetic bounds still validate. Replacement compares
old/new group contents before copying, without variable-sized stack storage. The
compositor uses this same control for its global UI. Drawing preserves parent
clips and supports tiled damage; opening, changing or closing a popup damages
only its old/new bounds and the menu bar.

On SrvrOS, applications publish up to 32 entries/four headings using `desk_app_menus` and
service bounded nonblocking sends with `desk_app_menu_tick`. The desktop keeps
the previous complete menu until a replacement validates. Commands include the
snapshot revision; the runtime rejects unknown, disabled, unfocused or stale
actions. The server adds its SrvrOS, Arrange and Window menus and routes app actions back
to the focused process. Shared controls never execute commands or perform IPC.
`desk_edit_command` exposes selection, undo/redo and clipboard requests directly
so menus and keyboard shortcuts use the same editor behavior. Content updates
use `desk_menu_replace`: an open heading remains open, an unchanged selected
item stays selected, and changed popup contents disarm pointer release. Removed
headings fall back to the first menu without selecting a command. This keeps a
background update from sending the user's next Enter into the document.

## Modal dialogs and wrapped text

`desk_dialog.h` owns a bounded title/message and up to three choices, using the
shared button/focus router. Apps choose the initial safe focus and cancel ID;
Escape activates cancellation, and Enter activates the focused choice. Blank
or outside clicks preserve keyboard focus and do not dismiss the dialog.
Focus loss and actual geometry/enabled-state changes cancel captures. Repeating
`desk_dialog_configure` with an unchanged effective layout preserves a held
button until release; it does not restart or cancel the click. Applications own modal lifetime
and any Save/Replace/Close behavior. Text and Terminal now use this component.
The shared text-block helper wraps words and long UTF-8 words without allocation,
honors explicit newlines, and preserves the incoming drawing clip.

## File picker

`desk_file_picker.h` composes the shared editors, list, scroll bar and buttons
into a reusable Open/Save panel. It owns the location/filename text and borrows
validated listing items. It returns Browse, Accept and Cancel requests with a
bounded absolute path; it never performs I/O or assumes a particular filesystem.
The app marks loading and supplies a completed listing or error. Cancel stays
available while loading. Repeating `desk_picker_configure` with the same bounds
preserves pointer capture; a resize, loading transition or new listing cancels
it. Ctrl-L edits the folder, Alt-Up navigates to its parent,
F5 refreshes, Enter opens/accepts, and Escape cancels. Clipboard requests identify
the relevant editor field. Lexical validation preserves UTF-8 but filesystem
rules may further restrict names (the current exFAT writer creates ASCII names).

Text adapts this control to its asynchronous file worker. Ctrl-O opens the
picker, Ctrl-S saves (choosing a path for a new document), and Ctrl-Shift-S uses
Save As. Ctrl-L still focuses the explicit document path field. Canceling a
picker drains/discards pending listing work and keeps the document; deferred
clipboard edits cannot mutate a closed picker or its underlying document.
Save/replace confirmation and verified writes remain application behavior.

## Checkboxes and radio choices

`desk_check` shares button capture, release activation, focus, disable and
cancellation semantics. Checkboxes toggle. For exclusive selection, initialize
`desk_radio_group` over a stable array of radio checks. Register each check
with `desk_ui` and call `desk_radio_group_set` with its index when the router
reports `DESK_WIDGET_CHANGED`. For manual dispatch use `desk_radio_group_event`
instead. Use `SIZE_MAX` to clear the group. Both control types integrate with `desk_ui`
for Tab traversal, Space/Enter activation, repeat suppression and clipped drawing.
Settings uses them for text size, clock options and desktop color.

The asynchronous `desk_file_job` transport is in the shared userspace library
(`srvros/desk_file_job.h`), separate from controls. Text, Files and the desktop's
preference owner use it to keep filesystem work out of their UI event loops.
`desk_preferences` provides validated field merging, a bounded text format and
fixed-offset clock formatting. These models perform no file operations.

## Tables

`desk_table.h` provides up to eight columns and 256 borrowed rows. Unique stable
row IDs retain selection across data refreshes or application sorting. The first
cell supplies row typeahead; arrows, Home/End and Page Up/Down navigate rows.
Headings request sorting with `DESK_TABLE_SORT`; the app applies the order and
resubmits rows. The control shows the selected sort column/direction. F6 switches
between headings and rows; Left/Right chooses a heading and Enter/Space requests
its sort. Tab continues normal control traversal. Fixed-width columns and
remaining-space columns share one clipped viewport; narrow layouts clip trailing
columns. The shared list navigation and scrollbar provide scrolling, double-click
activation and capture cancellation without embedding a data source in the UI.

## Text prompts

`desk_prompt.h` composes the shared dialog, editor and focus router into an owned,
bounded single-line prompt. Opening selects the initial text; Enter submits the
field, Escape cancels, and Tab reaches Cancel/Accept. Outside clicks preserve
focus, while focus loss and resize cancel captures. Clipboard requests identify
the field so the application can apply the existing revision/selection guards.
Name validation, overwrite policy and the resulting operation stay in the app.
Files uses this for Rename and Duplicate, and the shared safe-default dialog for
permanent deletion.

## Search palettes

`desk_palette.h` combines a single-line editor and selectable result list. It owns
up to 64 validated item snapshots with 64-bit identities, label/detail strings,
and a bounded query. Space-separated tokens match labels or details; ASCII case
is ignored and other UTF-8 bytes match exactly. Up/Down moves the result selection
while typing, Enter activates, Tab reaches the list, and Escape or an outside
press requests cancellation. Replacing items preserves the selected identity.
The owner handles actions and clipboard requests, then calls `desk_palette_filter`
after external edits. No launching, focus policy or clipboard transport lives in
the control.

`desk_palette_choose` opens a selection-only palette using the existing item
storage, with list focus and no query field; the owner supplies ordering and
actions. `desk_palette_open` restores searchable mode. Call `desk_palette_configure` for layout after
opening either mode. This adds no allocation or transport policy. The desktop
uses selection-only mode for its held-key window switcher.

The compositor uses this for Command-Space application/window search. Open windows
use stable window identities; application entries explicitly launch a new instance.
Opening suspends client focus, cancel restores it, and outside clicks are consumed
through release. The query shares the desktop clipboard with applications.

## Search bars and text search

`desk_searchbar.h` is a modeless single-line query with Previous/Next, a case
checkbox, and Close. It returns commands and editing/clipboard flags; the owner
controls focus between bar and document and supplies result feedback. Enter and
Shift-Enter request forward/backward search; Escape closes. The compact 72-pixel
layout fits the editor's minimum width and preserves parent clips.

`desk_text_find` searches UTF-8 byte boundaries in either direction, wrapping once
and reporting whether it wrapped. Case-insensitive matching folds ASCII only;
other Unicode bytes compare exactly. It changes neither the document nor its undo
history. Text uses the bar with Ctrl-F, Ctrl-G/Shift-Ctrl-G and F3/Shift-F3; repeat
search also works after the bar closes. File pickers and modal dialogs close the
bar while retaining its query. Clipboard results recheck its lifetime and focus.

## Calendar and tabs

`desk_calendar.h` is a date browser for Gregorian years 1–9999. It owns a selected
date and an optional Today highlight supplied by its owner, accepts any first
weekday, and lays out adjacent-month days in six rows. Arrows move days/weeks,
Page Up/Down moves months (Shift moves years), Home/End chooses month bounds,
and Ctrl-Home chooses Today. Pointer release inside selects a date; the owner
handles any action. No clock, timezone, appointment or storage logic lives here.
The desktop's menu-bar clock uses it in a focus-isolated popup.

`desk_tabs.h` owns up to 16 validated tab snapshots with stable IDs. Selection
survives replacement/reordering by identity, and disabled tabs are skipped.
Left/Right/Home/End selects a page; Enter/Space activates it. The strip is one
Tab focus stop and integrates with `desk_ui`. Pointer capture follows the shared
release-inside/cancel rules. Frames have equal-width items, with clipped labels;
use at least 24 pixels per item and 24 pixels in height to enable interaction.
The app owns page contents and their retained state. System uses separate tables
under Processes and Network, retaining process selection when switching pages.

## Image view and folder snapshots

`desk_image.h` presents a borrowed immutable `0xAARRGGBB` pixel buffer. Fit keeps
an image at or below 100%; explicit zoom steps run from 6.25% to 400%. Zoom keeps
the image point at the viewport center. Dragging, wheel/trackpad deltas and arrow
keys pan; Page Up/Down pans by a viewport, Home/End chooses its bounds. `+`/`−`
zooms, `0` fits, and `1` selects actual pixels. The view clips to its frame,
composites alpha over a checkerboard, and participates in shared focus/capture.
The widget does not allocate, decode, open files or own its source pixels.

Preview uses a separate read-only `imageworker` for PNG/JPEG/BMP. Its transport
in `desk_image_job.h` snapshots a path, drains at most 64 KiB per poll, checks the
complete response before exposing pixels, and supports cancellation with a
nonblocking worker reap. The caller adopts completed pixels with `take` and
releases them using `desk_image_pixels_release` with the response dimensions.
Source, large decode and received pixel buffers use mapped memory rather than
the small process heap. Limits are 8 MiB input, 4096 pixels per dimension,
4 million total pixels and 64 MiB peak decoder payload allocation.

`desk_listing_decode` validates a complete worker folder snapshot before changing
caller-owned entry/item/detail arrays. It rejects malformed names, duplicate
identities/names and bad lengths, sorts folders first, and builds borrowed list
items. Files and Preview's picker share it; filesystem calls remain in their
workers. `desktop_apps.h` owns the launch catalog, pinned dock positions and image
extension associations. Preview is available through the launcher and Files.

## Structured documents

`desk_document.h` is a read-only, scrollable document made of title, heading,
paragraph, code and note blocks. The view copies up to 64 descriptors and borrows
immutable UTF-8 strings; each block is limited to 4095 bytes and total source text
to 32768 bytes. IDs are unique and nonzero. Invalid replacements leave the current
page intact. Word wrapping, explicit newlines and tabs are shared with dialogs
through `desk_flow.h`; code blocks use the mono font, while paragraphs reflow at
the supplied body size. Notes have a restrained inset rule.

The control owns its scrollbar and integrates with shared focus/capture, wheel,
arrows, Page Up/Down, Space/Shift-Space and Home/End. `jump` reveals a block subject
to scroll bounds; `text` measures or exports a plain-text page with blank lines
between blocks. It does not parse markup, select text, navigate links or access
files. The owner supplies navigation, history and clipboard behavior.

Help uses this view for offline application guides, with the shared search palette
for topics, 16-entry history and scroll restoration. The global SrvrOS menu and
F1 open Help; F1 chooses the active app's topic. Help and Preview remain launcher
entries, keeping the six dock pins stable. About SrvrOS opens the guide's About
page. Preferences reflow Help's body text without changing its content.

`desk_label_ellipsis` draws a single-line label, replacing an overflowing tail
with U+2026 at a UTF-8 boundary. It measures against the complete assigned frame,
not the current damage clip, so tiled redraws do not move the marker. It draws
nothing if the marker itself cannot fit. Titles, lists, tables and tabs use this;
ordinary clipped labels remain available for content that should not be elided.
Image sampling uses exact rational stepping, preserving the direct-division
reference output while avoiding a divide per displayed pixel.


### Notices, progress and time models

`desk_notice` owns validated UTF-8 heading/body snapshots and draws a restrained
information, success or warning card. It has no clock, focus or I/O policy. Owners
can reserve trailing heading space and bottom body space for accessories.
`desk_progress_draw` takes caller-defined unsigned value/maximum units, clamps
progress, handles an empty maximum and preserves the parent clip.

`desk_time_model` provides allocation-free countdown and stopwatch state driven by
caller-supplied monotonic microseconds. Countdown expiry is reported exactly once;
pause/resume keeps accumulated time. Parsing accepts seconds, m:ss and h:mm:ss,
from one second through 24 hours. Formatting and the 100-hour stopwatch limit are
shared by Clock and host tests. No model reads a hardware clock or schedules work.
`desk_font_digits_32` is a small monospace face for time displays.

Desktop notifications are a separate protocol service, not a widget side effect.
`desk_notify_client` snapshots one pending notice and retries its serial until an
ACK or bounded timeout. The server validates text, derives application identity
from its registered client, limits accepted notices to one per second per client,
and retains at most four per client / sixteen per desktop session. Duplicate
serials are idempotent even after history is cleared. A notice does not focus its
source window. Banners expire after eight seconds; pointer capture defers expiry
and replacement through release. Alerts and Command-Shift-N open history, where
Open app restores the source window or launches its application if it has closed.
History is intentionally session-only; notices have no sound or persistence.

Clock is a small independent application demonstrating these pieces. Its timer
and stopwatch can run together while minimized. Copy time exports the displayed
value; Copy laps exports tab-separated elapsed/split values for the latest 64
laps. Closing an active clock requires confirmation. The application owns timer
completion and notification policy; controls remain reusable. Closing the desktop
ends timers, and these are not persistent or wake-from-sleep alarms.

Validation targets: `make test-notices test-time-model test-clock-app`;
`tools/host-env.sh python3 tools/desktop_clock_smoke.py` exercises the native VM
workflow and independently compares saved text, copied time and lap data.

### Standalone popup menus

`desk_popup` owns up to 32 validated menu rows (actions, disabled/checked rows and
separators), using the same `desk_menu_item` format as the global menu. It clamps
its anchor to caller-supplied bounds and scrolls overflow with a shared scrollbar.
Arrow/Home/End and first-letter navigation skip disabled rows and reveal the
selection. Enter/Space activates once; Escape/Tab cancels. A pointer action needs
an inside press and release. An outside press dismisses the popup and consumes its
release; applications must route exclusively while `desk_popup_active` is true.
Cancel on focus loss, resize or input discontinuity. Rendering preserves the
parent clip and uses separate label/shortcut column widths with UTF-8 ellipsis.

Protocol v7 adds server-originated `DESK_CONTEXT` requests for a secondary click,
Control-click, Shift-F10 or the keyboard Menu key. It carries a surface generation;
stale requests are discarded during resize. Unpressed pointer motion is separately
marked and coalesced, so hover updates cannot replace a release. The kernel
rejects forged application-originated context requests. `desk_list_index_at` and
`desk_list_row_rect` expose row geometry without duplicating a table/list's layout.

Files and editable fields in the standard tools use this popup. Context opening
preserves editor selections; Files selects the clicked row without opening it.
File operations still use their guarded worker and confirmation paths. Desktop
background menus provide Files, Text, Terminal, Settings, System and Help. Physical
Control-click behavior awaits a future laptop test; all three input paths were
exercised in the VM, and the accepted hardware image remains unchanged.


### Property views and file information

`desk_properties` owns up to sixteen UTF-8 label/value pairs with unique IDs,
47-byte labels and 383-byte values. It uses two columns at wider sizes and stacks
labels above values below 360 pixels. Both columns wrap; wheel/scrollbar and
Arrow/Page/Home/End navigation expose all content. It participates in `desk_ui`
focus/capture routing as `DESK_CONTROL_PROPERTIES`. Setting a snapshot is atomic,
including borrowed input from the existing view. Text export measures or writes
exact `Label: value` lines with a trailing newline. No filesystem/clipboard work
occurs inside the widget.

Files' Information view (Ctrl-I, File menu or contextual menu) uses a read-only
`DESK_FILE_STAT` worker request with the selected inode as an identity guard.
Changing the file's contents can update its metadata; replacing its identity at
the same path returns a changed-item error. The bounded response carries file
kind, exact size and modification time without reading contents, so metadata is
not limited by the editor's 64-KiB document limit. Folder contents are not totaled.
Closing during a pending read never reopens the view when the result arrives.
Copy path / Copy details use the existing asynchronous clipboard. Ctrl-C exports
details; Ctrl-Shift-C exports the path; Escape returns to the folder.

Host checks: `make test-properties test-file-info`; native workflow:
`tools/host-env.sh python3 tools/desktop_file_info_smoke.py`.

### Desktop capture service

The global screenshot command snapshots the compositor's RAM canvas after pending
painting, then `desk_capture_job` streams an owned immutable copy to `shotworker`
through nonblocking pipes (at most 16 KiB per desktop iteration). The worker
encodes a standard bottom-up 32-bit BMP and saves it through a new temporary file,
flush/readback verification, a guarded non-replacing rename, and final verification.
The desktop never performs file I/O or reads the hardware framebuffer to capture.
The current 8-MiB BMP limit matches Preview's file limit and includes 1920×1080.

Command-Shift-3 and SrvrOS > Save screenshot save to the session Home’s
`Screenshots` directory: `/fat/home/Screenshots` normally, or
`/work/srvros-work/Screenshots` in the prepared USB laptop trial.
A server-owned notification destination opens that folder; arbitrary client
notifications cannot supply executable paths or launch targets. Normal session
exit waits for a pending save. The emergency exit closes pipes without killing an
already accepted filesystem mutation; an incomplete transfer is abandoned.

Checks: `make test-capture test-notices`; end-to-end verification:
`tools/host-env.sh python3 tools/desktop_capture_smoke.py`.

### Sliders, color panels and editable canvases

`desk_slider` is a horizontal signed 32-bit scalar control with an inclusive
range and positive step. Pointer values snap relative to the minimum; Home/End,
arrows and Page Up/Down are supported. Shift-arrows step by ten units. Thumb
presses preserve the exact value, including ranges finer than screen pixels.
Resize, disable and focus loss cancel capture. Wheel scrolling leaves values
alone. It participates in `desk_ui` as `DESK_CONTROL_SLIDER`.

`desk_color_panel` composes three sliders, twelve preset swatches, a color preview
and Use/Cancel/Copy buttons. It owns an RGB draft and a seven-byte uppercase hex
representation. Only Use asks the owner to adopt the draft; Copy returns a request
for the owner to handle with its clipboard client. The compact panel fits a
280×240 application and supports both body fonts.

`desk_bitmap` owns no allocation: the caller supplies an arena for the working
image and 2–8 committed history states. A stroke/shape/clear is one transaction.
Preview restore and cancel return to the last committed image. Commit discards
redo, rotates history pointers when full, and skips unchanged results. Saved
revision IDs distinguish a completed background snapshot from newer edits.
Imported straight alpha is flattened onto white; working pixels are opaque.

`desk_paint` binds that model to the shared image viewport. Pen joins successive
points continuously; Line and Box preview a replacement shape. Pan, zoom, scroll
and keyboard navigation use `desk_image`. `desk_image_point` exposes the same
viewport-to-pixel mapping used by rendering, with optional clamping to visible
pixels. Focus loss, resize, Escape or tool changes cancel an unfinished gesture.
The view participates in `desk_ui` as `DESK_CONTROL_PAINT`.

Sketch uses these components with four undo steps, image import, global menus,
file pickers and a background verified BMP-copy save. Existing files are never
replaced by Save copy. New/Open/Close prompt for unsaved work. A save remembers its
revision, so drawing during a save cannot mark newer content clean. Preview's
Edit in Sketch hands off its current image. There are no layers, object editing,
text tools or flood fill in this first version.

Checks: `make test-slider test-color-panel test-bitmap test-paint test-sketch-app`;
native workflow: `tools/host-env.sh python3 tools/desktop_sketch_smoke.py`.


### Literal replacement

`desk_text_buffer_replace_range` edits an explicit UTF-8 range with the original
selection restored by Undo. Equal bytes are a no-op. `desk_text_replace` replaces
the selected exact match or all nonoverlapping occurrences in the original
buffer. It uses the same ASCII case folding as Find, never searches newly
inserted text, and performs the whole transformation as one undo step. Supply
external scratch storage; insufficient document/scratch capacity or invalid
UTF-8 leaves content, selection and history unchanged. Match count includes
occurrences whose replacement is already identical; result 0 distinguishes a
no-op from an edit. Neither operation allocates or performs I/O.

`desk_searchbar_replacing` enables the reusable Find/With composite before
`configure`. Allow 144 pixels of height for replacement mode (72 for Find).
Replace/Replace all emit actions for the owning application. The With field emits
ordinary clipboard requests; Enter requests Replace and Ctrl/Command-Enter
requests Replace all. An empty replacement is meaningful. The application owns
confirmation policy, document limits, status feedback and focus restoration.

### Scrollable text views

`desk_edit_scrollbars(edit, 1)` opts a multiline editor into automatic vertical
and horizontal scrollbars. They share the toolkit's paging and captured-thumb
behavior. Dragging or scrolling the viewport preserves selection, document
revision and undo state; typing and navigation reveal the caret again. Both bars
appear only when needed, and their intersection is inert. Single-line fields
retain their existing layout. Use `desk_edit_viewport` for the actual text area.
Revealing after an external text-model change updates content measurements.

Document extents are cached by text revision and font. Painting skips whole
physical lines above the viewport before measuring glyphs, and caret positioning
measures only the current physical line. Drawing remains const and honors tiled
clips and padded stride. Wrapping is not yet enabled; long lines use horizontal
scrolling. `desk_scrollbar_configure_horizontal` exposes the same axis behavior
for other controls, while the original configure function remains vertical.

## Background read-only commands

The client runtime's `desk_command_job.h` is separate from the widget library.
It invokes a caller-selected executable and explicit argv, collects merged
stdout/stderr through a nonblocking pipe, and bounds work to 16 KiB per poll.
Caller-owned output is NUL-terminated and capped; excess bytes are drained and
reported as truncation. Completion requires EOF and the parent's wait status.
Timeout/cancel terminates the child and keeps its PID until reaped. Use it only
for read-only diagnostics; accepted filesystem mutations use the file worker's
completion protocol instead. Network Utility demonstrates UI composition around
this transport, including target validation, retained partial output and report
export. Raw command bytes must be validated or sanitized by the application.

## File-name search results

`desk_file_search.h` supplies allocation-free canonical UTF-8 path validation,
root-boundary checks, literal name matching (ASCII case folding) and validation
of a bounded `desktop_search.h` worker snapshot. Decode checks the entire reply
before changing caller storage, including unique paths, query/kind/root matches,
metadata bounds and consistent truncation counters. It does no filesystem work.
Find Files composes the existing table, tabs, editors, buttons, popup and focus
router around this model. A read-only worker enumerates the mounted VFS; the app
uses `desk_command_job` to collect it outside the input/render loop. Results are
limited to 256 entries and 159-byte paths, with explicit omitted-result notices.

## Shared paths

`desk_path.h` normalizes absolute UTF-8 paths, joins a single child name and finds
a parent without filesystem access. Repeated slashes and `.` are collapsed;
`..` removes a component and stops at root. These are lexical operations, not
symbolic-link resolution. All operations accept overlapping input/output and
leave output unchanged on invalid UTF-8, control characters or capacity failure.
Inputs are bounded to 4095 bytes, and callers choose the output capacity. Files,
the shared Open/Save picker and Find Files use these helpers, preserving their
159-byte actionable path limit and any filesystem-specific creation rules.


Protocol v9 retains `DESK_BRIGHTNESS` for the Settings display slider. Requests carry
an increasing serial and value 0 (query) or 5–100 (set); replies echo the serial
and return a percentage or `UINT32_MAX` for unavailable/error. The compositor
retries replies, and Settings rejects stale responses and bounds its response
wait. Only focused Settings can set; focus regain refreshes the current reading.
The control uses the existing slider and scrollable Settings layout. Brightness
is separate from persistent desktop preferences and discovery never changes it.

Protocol v9 extends `desk_preferences` with `disable_while_typing`, a boolean
with its own update mask, default zero. The strict v3 preference file persists
it; v1/v2 decode with the new field off. Settings uses the shared checkbox.
`SYS_GUI_POINTER_CONFIG` retains two arguments: speed and flags (bit 0 enables
acceleration, bit 1 opts into disable-while-typing); unknown bits are rejected.


Protocol v10 adds `tap_to_click` and `two_finger_tap` preferences, with independent
`DESK_PREF_TAP_CLICK` and `DESK_PREF_TWO_FINGER_TAP` masks. Settings exposes both
under Trackpad. Defaults and v1/v2/v3 migration enable them; v4 saves their choices.
They map to `SRV_POINTER_TAP_CLICK` and `SRV_POINTER_TWO_FINGER_TAP` flags in the
owner-only pointer syscall. Secondary taps reuse the existing right-button /
`DESK_CONTEXT` path: widgets do not implement their own tap recognizers.

### Caller-owned palette storage

`desk_palette_bind_storage` binds item and visible-list arrays supplied by the
caller. It copies existing items, preserves query and selected identity, and
cancels pointer capture. Capacity must cover the existing model and stay within
the list geometry bound; invalid binding/replacement leaves it intact. The caller
keeps storage alive until rebind or destruction. Widgets perform no allocations.
The desktop owns growth and accounts for both model and scratch arrays. Ordinary
small users retain inline defaults. Do not move initialized palette/menu objects;
internal pointers and UI-control references require a stable owner address.

Application event dispatch, waits, timers and command snapshots live in the
[shared desktop runtime](https://github.com/PaulMDemers/SrvrOS/blob/main/docs/desktop-application-runtime.md), above this
pure widget archive. Controls retain their model/input/rendering responsibilities.

## Repository integration

SrvrUI mounts at `userspace/widgets/` in SrvrOS. It supplies client-side pure
controls, models, themes, the software renderer and font atlases. Desktop runtime,
IPC and OS services remain in SrvrOS. Build/test the matched OS integration with
`sh tools/macos/build.sh test-widgets widget-theme-preview` on Apple Silicon,
or `make test-widgets widget-theme-preview` on a supported host. The preview
writes actual toolkit pixels to `build/review/theme/silver.ppm`.

History was extracted from SrvrOS `74d38d59`. Publish a SrvrUI commit before
updating the OS gitlink. The standalone target is a portable subset; OS-specific
battery, listing and file-search models remain in the matched OS
build. Changes to rendering or runtime interfaces require matched integration
revisions. SDL stays in its optional adapter and never enters the widget archive.
