# .NET MAUI 11 and SrvrUI control comparison

**22 December 2026** · [SrvrUI baseline 2900146](https://github.com/PaulMDemers/SrvrUI/tree/29001462498a32ef3b8a322cc5cc69ca4ab9388c) · [MAUI 11 control catalog](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/?view=net-maui-11.0)

This working tree includes [layout and composition](../include/srvros/desk_layout.h), [adaptive forms](../examples/settings.c), [picker fields](../include/srvros/desk_picker_field.h), [pages and commands](../examples/workspace.c), [collections and gestures](../examples/collections.c), [drawing](../examples/drawing.c) and [SDL3 host services](host-showcase.md#host-services). See the [implementation record](maui-implementation-plan.md#verification-and-progress) for host checks and limits.

SrvrUI covers basic forms well. All four text entries in this comparison have a direct counterpart.
SrvrUI layouts return rectangles for caller-owned controls. Applications still manage
page creation, templates, routes and the flow of data to widgets.

[Coverage](#coverage) · [Catalog matrix](#catalog-matrix) · [Related elements and APIs](#related-elements-and-apis) · [SrvrUI specialties](#srvrui-specialties) · [Scope and sources](#scope-and-sources)

## Coverage

| MAUI catalog group | Direct | Partial | Compose | Absent | Total |
|---|---:|---:|---:|---:|---:|
| Pages | 1 | 1 | 2 | 0 | 4 |
| Layouts | 5 | 2 | 0 | 0 | 7 |
| Views including shapes | 32 | 6 | 1 | 4 | 43 |
| **Total** | 38 | 9 | 3 | 4 | 54 |

- **Direct** means a public SrvrUI API already does the primary job.
- **Partial** means a related widget handles part of the job but lacks a defining behavior, such as continuous slider values or runtime control templates.
- **Compose** means the application can assemble the interaction from specific lower-level parts. It must supply the behavior described in the last column.
- **Absent** means the portable package has no comparable facility. The evidence link points to the nearest API or the build inventory that defines the boundary.

Partial ratings reflect missing defining behavior, such as horizontal linear collections or general-purpose swipe and refresh containers. These counts measure catalog entries. Several entries can use one SrvrUI implementation, and a direct match does not imply identical styling, accessibility, data binding or platform integration.

### What changes in a port

| Porting task | Practical consequence |
|---|---|
| Build a form | Keep widget state and buffers alive in the owner. The [focus router](../include/srvros/desk_ui.h) accepts 18 control kinds and at most 40 registrations per instance. Composite controls can have their own router. |
| Resize a page | Compute new frames, reconfigure controls and call `desk_ui_layout_changed`. The [showcase](../examples/showcase.c) stacks the editor and collection below 700 logical pixels. |
| Display data | Use a [collection view](../include/srvros/desk_collection_view.h) for caller-drawn rows or tiles with bounded slots, a [data table](../include/srvros/desk_table.h) for aligned columns, or a [properties view](../include/srvros/desk_properties.h) for read-only pairs. The [collections example](../examples/collections.c) combines generated grouped records, a one- or two-column grid, a trailing swipe action, pull refresh, a detail carousel and grouped switches. |
| Host a desktop app | The [SDL3 adapter](../adapters/sdl3/srvrui_sdl3.h) presents pixels and translates events. The application owns the window and event loop. The [host guide](host-showcase.md) records Windows, macOS and Linux under WSLg. Microsoft's [platform list](https://learn.microsoft.com/en-us/dotnet/maui/supported-platforms?view=net-maui-11.0) covers Android, iOS, Mac Catalyst and Windows, with Tizen support from Samsung. |
| Support text and accessibility | The [SDL3 adapter](../adapters/sdl3/srvrui_sdl3.h) draws transient UTF-8 composition with the existing atlas. [Focus descriptions](../adapters/sdl3/srvrui_sdl3_access.h) use form semantics, Windows MSAA and optional speech. Native accessibility trees, action routing, complex shaping, bidirectional layout and grapheme editing remain open. |

## Catalog matrix

Microsoft's four pages, seven layouts and 43 views each appear once. The views are grouped by use.
Select a MAUI name for Microsoft's documentation or a SrvrUI name for the relevant source.

### Pages

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [ContentPage](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/pages/contentpage?view=net-maui-11.0) | Host one screen of content | **Compose** | [`desk_page_entry`](../include/srvros/desk_pages.h) | Pair a stable page ID with a router. The owner creates the screen, arranges its content and draws it. |
| [FlyoutPage](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/pages/flyoutpage?view=net-maui-11.0) | Pair a navigation drawer with a detail page | **Compose** | [`desk_pages_select_drawer`](../include/srvros/desk_pages.h) | The [workspace example](../examples/workspace.c) opens a modal drawer and remembers the destination. The app draws the drawer and changes the content. |
| [NavigationPage](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/pages/navigationpage?view=net-maui-11.0) | Push and pop pages with back navigation | **Direct** | [`desk_pages`](../include/srvros/desk_pages.h) | Push and pop up to 16 pages including the root. Back restores focus by ID and preserves the viewport. The app supplies navigation chrome. |
| [TabbedPage](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/pages/tabbedpage?view=net-maui-11.0) | Navigate between pages by tab | **Partial** | [`desk_pages_select_tab`](../include/srvros/desk_pages.h) | Each page retains a selected tab ID. The [example](../examples/workspace.c) connects the strip to its Overview and Settings controls. |

### Layouts

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [AbsoluteLayout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/absolutelayout?view=net-maui-11.0) | Place children by coordinates or proportions | **Direct** | [`desk_overlay_layout`](../include/srvros/desk_adaptive.h) | Use pixels or fractions of the parent dimension for each offset and size. Recompute on resize. |
| [BindableLayout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/bindablelayout?view=net-maui-11.0) | Generate children from a bound collection | **Partial** | [`desk_repeat_stack`](../include/srvros/desk_repeat.h) | Computes repeated equal-item stack frames in caller-provided storage and invokes a builder. The application supplies data and control lifetime. There is no binding or template engine. |
| [FlexLayout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/flexlayout?view=net-maui-11.0) | Wrap and align children using flex rules | **Partial** | [`desk_action_rows`](../include/srvros/desk_adaptive.h) | Rows wrap at minimum widths, shrink toward minima and grow by weight. Only horizontal strips with a common row height are supported. |
| [Grid](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/grid?view=net-maui-11.0) | Arrange children in rows, columns and spans | **Direct** | [`desk_grid_layout`](../include/srvros/desk_grid.h) | Use fixed, auto and weighted tracks with spans. Supply intrinsic widths. Wrapped text sets height after sizing columns. Each axis supports up to 32 tracks. |
| [HorizontalStackLayout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/horizontalstacklayout?view=net-maui-11.0) | Arrange children in one row | **Direct** | [`desk_stack_layout`](../include/srvros/desk_layout.h) | Use DESK_HORIZONTAL with fixed sizes, preferences, weights and gaps. Configure the controls with the resulting frames. |
| [StackLayout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/stacklayout?view=net-maui-11.0) | Stack children on either axis | **Direct** | [`desk_stack_layout`](../include/srvros/desk_layout.h) | Switch axes and nest stacks by passing the resulting frames into another call. The caller supplies preferred sizes. |
| [VerticalStackLayout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/layouts/verticalstacklayout?view=net-maui-11.0) | Arrange children in one column | **Direct** | [`desk_stack_layout`](../include/srvros/desk_layout.h) | Use DESK_VERTICAL. A collapsed item consumes no space or gap. The owner disables hidden controls. |

### Actions

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [Button](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/button?view=net-maui-11.0) | Invoke an action from a labeled button | **Direct** | [`desk_button`](../include/srvros/desk_widgets.h) | Handles press, release, cancellation and keyboard activation. The owner executes the action. |
| [ImageButton](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/imagebutton?view=net-maui-11.0) | Activate an action by clicking an image | **Direct** | [`desk_image_button`](../include/srvros/desk_content.h) | A themed button draws borrowed ARGB pixels with a caller-supplied stride. The router handles pointer and keyboard activation. |
| [CheckBox](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/checkbox?view=net-maui-11.0) | Toggle a checked state | **Direct** | [`desk_check`](../include/srvros/desk_widgets.h) | Checkbox mode toggles and reports changes. The owner sets the initial value. |
| [RadioButton](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/radiobutton?view=net-maui-11.0) | Choose one option in a group | **Direct** | [`desk_radio_group`](../include/srvros/desk_choices.h) | The group enforces exclusive selection across radio checks. With desk_ui, forward the changed index to desk_radio_group_set. |
| [Switch](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/switch?view=net-maui-11.0) | Toggle an on/off switch | **Direct** | [`desk_switch`](../include/srvros/desk_form.h) | Keyboard and pointer input toggle a track and thumb. State changes are immediate. |
| [Slider](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/slider?view=net-maui-11.0) | Drag to choose a continuous numeric value | **Partial** | [`desk_slider_to_parts`](../include/srvros/desk_form.h) | Convert signed integer steps to and from fixed-point parts at a caller-selected scale. Continuous floating-point input remains unsupported. |
| [Stepper](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/stepper?view=net-maui-11.0) | Increment or decrement a bounded value | **Direct** | [`desk_stepper`](../include/srvros/desk_form.h) | One focus stop provides bounded integer increments and decrements by pointer or keyboard. Draw the current value separately. |

### Text

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [Entry](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/entry?view=net-maui-11.0) | Edit a single line of text | **Direct** | [`desk_edit`](../include/srvros/desk_edit.h) | Use single-line mode with a caller-owned UTF-8 buffer. Masking and platform keyboard selection are missing. |
| [Editor](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/editor?view=net-maui-11.0) | Edit multiple lines of text | **Direct** | [`desk_edit`](../include/srvros/desk_edit.h) | Multiline editing supports selection, undo and optional scrollbars. Long lines scroll without soft wrapping. |
| [SearchBar](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/searchbar?view=net-maui-11.0) | Enter a query and request a search | **Direct** | [`desk_searchbar`](../include/srvros/desk_searchbar.h) | Provides find, previous, next, case and optional replace controls. The owner runs the search. |
| [Label](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/label?view=net-maui-11.0) | Display read-only text | **Direct** | [`desk_label_draw`](../include/srvros/desk_widgets.h) | Ellipsis and wrapped text helpers are available. Rich inline spans and complex text shaping are missing. |

### Pickers

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [DatePicker](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/datepicker?view=net-maui-11.0) | Choose a calendar date through a picker | **Direct** | [`desk_picker_popup`](../include/srvros/desk_picker_field.h) | A Gregorian calendar popup handles years 1–9999. Use a caller-formatted field. Native presentation and optional date restrictions remain application concerns. |
| [TimePicker](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/timepicker?view=net-maui-11.0) | Choose a time of day | **Direct** | [`desk_time_of_day`](../include/srvros/desk_picker_field.h) | The popup edits hours 0–23 and minutes 0–59. The caller formats the committed value. |
| [Picker](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/picker?view=net-maui-11.0) | Select one item from a compact field | **Direct** | [`desk_picker_field`](../include/srvros/desk_picker_field.h) | A field opens a single-choice list of up to 64 options. Confirming returns the stable ID through the field. The app supplies display text. |

### Collections

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [CollectionView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/collectionview/?view=net-maui-11.0) | Present selectable, templated lists or grids | **Direct** | [`desk_collection_view`](../include/srvros/desk_collection_view.h) | Caller-drawn fixed-height grouped rows or tiles reuse bounded slots. Selection uses model IDs. The owner supplies data, drawing and reset on rebinding. There is no template engine. |
| [ListView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/listview?view=net-maui-11.0) | Scroll and select legacy list cells | **Direct** | [`desk_collection_view`](../include/srvros/desk_collection_view.h) | Caller-drawn grouped rows can replace legacy list cells. Item templates and data binding remain application work. MAUI recommends CollectionView. |
| [TableView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/tableview?view=net-maui-11.0) | Group different settings cells into sections | **Compose** | [Grouped switches example](../examples/collections.c) | Compose section headings and controls in the application. The example uses grouped switches. There is no general legacy table-cell host. |
| [CarouselView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/carouselview/?view=net-maui-11.0) | Swipe through a sequence of item views | **Direct** | [`desk_carousel`](../include/srvros/desk_carousel.h) | Caller-drawn pages snap after horizontal drag and support keyboard navigation. Looping and a template runtime are absent. |
| [IndicatorView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/indicatorview?view=net-maui-11.0) | Mark the active item in a carousel | **Direct** | [`desk_carousel`](../include/srvros/desk_carousel.h) | The carousel draws bounded position markers. There is no separate configurable indicator control. |

### Containers

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [ContentView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/contentview?view=net-maui-11.0) | Encapsulate reusable content and behavior | **Partial** | [`desk_panel`](../include/srvros/desk_layout.h) | A reusable caption and content slot accepts child geometry. State, behavior and control lifetime stay with the caller. |
| [Border](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/border?view=net-maui-11.0) | Wrap a child with a background and stroke | **Direct** | [`desk_panel`](../include/srvros/desk_layout.h) | The themed border and inset reserve a content rectangle. The stroke is fixed at one logical pixel. |
| [Frame](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/frame?view=net-maui-11.0) | Wrap content with legacy border and shadow | **Partial** | [`desk_panel`](../include/srvros/desk_layout.h) | Migrate to a bordered panel with an inset, as in the [settings example](../examples/settings.c). The legacy drop shadow has no equivalent. |
| [ScrollView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/scrollview?view=net-maui-11.0) | Scroll an arbitrary child or layout | **Direct** | [`desk_viewport`](../include/srvros/desk_viewport.h) | Attach one viewport per router for clipping, scrolling, capture and focus reveal. Reposition child frames when the scroll offset changes. |
| [RefreshView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/refreshview?view=net-maui-11.0) | Pull scrollable content to request a refresh | **Partial** | [`desk_collection_view`](../include/srvros/desk_collection_view.h) | An opt-in pull gesture returns a refresh request. The owner performs work and completes or cancels it. It is not a general-purpose refresh container. |
| [SwipeView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/swipeview?view=net-maui-11.0) | Reveal contextual actions by swiping content | **Partial** | [`desk_collection_view`](../include/srvros/desk_collection_view.h) | A row can reveal one trailing action. The owner handles the returned model ID. Arbitrary directional action trays are absent. |
| [TwoPaneView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/twopaneview?view=net-maui-11.0) | Adapt two panes to available space | **Direct** | [`desk_two_pane_layout`](../include/srvros/desk_adaptive.h) | Choose a breakpoint and gaps for two equal panes. The [showcase](../examples/showcase.c) stacks them below 700 logical pixels. |

### Display

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [ActivityIndicator](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/activityindicator?view=net-maui-11.0) | Show animated, indeterminate activity | **Direct** | [`desk_indeterminate_draw`](../include/srvros/desk_form.h) | Draw a moving segment with a caller-supplied phase. The application owns timing and visibility. |
| [ProgressBar](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/progressbar?view=net-maui-11.0) | Show a known fraction complete | **Direct** | [`desk_progress_draw`](../include/srvros/desk_notice.h) | Draws a clamped value against a maximum. The owner supplies updates, animation and redraw timing. |
| [Image](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/image?view=net-maui-11.0) | Load and display an image | **Direct** | [`desk_image`](../include/srvros/desk_image.h) and [SDL3 image adapter](../adapters/sdl3/srvrui_sdl3_image.h) | The optional SDL3 adapter loads BMP from memory or a local file and owns decoded pixels. The view fits, zooms and pans them. Failed replacement preserves the prior image. Network fetching and other formats are not provided. |
| [BoxView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/boxview?view=net-maui-11.0) | Draw a colored rectangular block | **Direct** | [`desk_fill`](../include/srvros/desk_render.h) | Fills a clipped rectangle. Use theme helpers for gradients and rounded effects. |
| [GraphicsView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/graphicsview?view=net-maui-11.0) | Provide a custom 2D drawing surface | **Direct** | [`desk_graphics`](../include/srvros/desk_graphics.h) | A borrowed callback draws inside a clipped frame. The owner maps input and requests local invalidation. The application owns dispatch and redraw timing. |

### Shapes

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [Rectangle](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/shapes/rectangle?view=net-maui-11.0) | Draw a filled or outlined rectangular shape | **Direct** | [`desk_rectangle`](../include/srvros/desk_shapes.h) | Draws a fill and inside stroke in logical pixels. |
| [RoundRectangle](https://learn.microsoft.com/en-us/dotnet/api/microsoft.maui.controls.shapes.roundrectangle?view=net-maui-11.0) | Draw a shape with rounded corners | **Direct** | [`desk_round_rectangle`](../include/srvros/desk_shapes.h) | Supports independent corner radii and an inside stroke. |
| [Line](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/shapes/line?view=net-maui-11.0) | Draw a segment between two points | **Direct** | [`desk_line`](../include/srvros/desk_vector.h) | Draws a centered stroke between logical points. |
| [Polyline](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/shapes/polyline?view=net-maui-11.0) | Connect successive points without closing | **Direct** | [`desk_polyline`](../include/srvros/desk_vector.h) | Draws connected points with caller-provided scratch and selectable joins. |
| [Polygon](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/shapes/polygon?view=net-maui-11.0) | Draw a closed, optionally filled polygon | **Direct** | [`desk_polygon`](../include/srvros/desk_vector.h) | Fills and strokes closed points with nonzero or even-odd fill and caller-provided scratch. |
| [Ellipse](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/shapes/ellipse?view=net-maui-11.0) | Draw an ellipse or circle | **Direct** | [`desk_ellipse`](../include/srvros/desk_shapes.h) | Draws a filled or outlined ellipse with an inside stroke. |
| [Path](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/shapes/path?view=net-maui-11.0) | Render curves and compound vector geometry | **Direct** | [`desk_vector_path`](../include/srvros/desk_vector.h) | Accepts move, line, quadratic, cubic and close commands with joins and fill rules. The caller supplies bounded scratch. Coordinates are limited to -32767 through 32767. There is no declarative path parser. |

### Host services

| MAUI control | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [TitleBar](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/titlebar?view=net-maui-11.0) | Customize desktop window chrome | **Partial** | [SDL3 chrome](../adapters/sdl3/srvrui_sdl3_chrome.h) | Supports drag and resize regions, interactive exclusions and window commands. Applications lay out and draw the title and buttons. Drivers without hit testing keep native decorations. |
| [Map](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/map?view=net-maui-11.0) | Display a geographic map with annotations | **Absent** | [Build list](../CMakeLists.txt) | MAUI uses a separate Maps package. SrvrUI has no geographic projection, tile provider or pin model. |
| [WebView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/webview?view=net-maui-11.0) | Present online pages or local HTML | **Absent** | [Document API](../include/srvros/desk_document.h) | The document viewer displays structured text. It has no browser engine, DOM or web navigation. |
| [HybridWebView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/hybridwebview?view=net-maui-11.0) | Exchange messages between web content and .NET | **Absent** | [SDL adapter](../adapters/sdl3/srvrui_sdl3.h) | No HTML or JavaScript runtime or managed bridge is part of the SDL adapter. |
| [BlazorWebView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/blazorwebview?view=net-maui-11.0) | Host interactive Razor components | **Absent** | [Build list](../CMakeLists.txt) | Requires a Blazor Hybrid host and web runtime. Neither is included in the portable library. |

## Related elements and APIs

These 38 supporting items sit outside the 54 catalog entries. They include navigation objects, menu items,
legacy cells, map overlays and methods that applications often treat like controls. The map shapes below use
geographic coordinates. The shapes above use drawing coordinates.

### Navigation

| MAUI element or API | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [Window](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/window?view=net-maui-11.0) | Own the app window and its page | **Partial** | [`srvrui_sdl3`](../adapters/sdl3/srvrui_sdl3.h) | The SDL adapter borrows a window. The app creates it, runs the event loop and manages its lifetime. |
| [Shell](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/shell/?view=net-maui-11.0) | Define routes and the navigation hierarchy | **Partial** | [`desk_pages`](../include/srvros/desk_pages.h) | Page history, modal focus and tab and drawer selection are available. The app defines the hierarchy and resolves routes. |
| [FlyoutItem](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/shell/flyout?view=net-maui-11.0) | Group destinations in a Shell drawer | **Compose** | [`desk_pages_select_drawer`](../include/srvros/desk_pages.h) | Use a list for destinations and store selection by ID. The app owns grouping and routing. |
| [TabBar](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/shell/tabs?view=net-maui-11.0) | Present top-level Shell tabs | **Partial** | [`desk_tabs`](../include/srvros/desk_tabs.h) | The strip selects IDs. Shell navigation and nested stacks remain application work. |
| [Tab](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/shell/tabs?view=net-maui-11.0) | Group Shell content under a tab | **Partial** | [`desk_tab`](../include/srvros/desk_tabs.h) | Carries a label, ID and disabled state. It has no content hierarchy or route stack. |
| [ShellContent](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/shell/tabs?view=net-maui-11.0) | Associate a page with a Shell destination | **Absent** | [Router](../include/srvros/desk_ui.h) | There is no route-to-page factory or deferred page loading contract. |
| [SearchHandler](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/shell/search?view=net-maui-11.0) | Search from the Shell navigation bar | **Partial** | [`desk_palette`](../include/srvros/desk_palette.h) | The [example](../examples/workspace.c) opens a searchable command palette from the toolbar. The app supplies results and handles selection. |

### Commands

| MAUI element or API | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [ToolbarItem](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/toolbaritem?view=net-maui-11.0) | Place a command in a page toolbar | **Direct** | [`desk_toolbar`](../include/srvros/desk_toolbar.h) | Registers buttons and moves commands that do not fit into a More group. The app opens the overflow flyout. |
| [MenuItem](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/menu-bar?view=net-maui-11.0) | Represent a command in a menu | **Direct** | [`desk_menu_item`](../include/srvros/desktop_menu.h) | Stable IDs, UTF-8 labels, shortcut text and disabled or checked flags are shared across menus. The caller maps shortcuts. |
| [MenuBarItem](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/menu-bar?view=net-maui-11.0) | Group desktop menu commands | **Direct** | [`desk_menu`](../include/srvros/desk_menu.h) | Groups rows under headings and supports keyboard selection and pointer release. SrvrOS owns system menu integration. |
| [MenuFlyout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/context-menu?view=net-maui-11.0) | Open a contextual command menu | **Direct** | [`desk_flyout`](../include/srvros/desk_flyout.h) | Routes input exclusively while open. Outside clicks dismiss the menu and consume the release. |
| [MenuFlyoutItem](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/menu-bar?view=net-maui-11.0) | Invoke a command from a flyout | **Direct** | [`desk_menu_item`](../include/srvros/desktop_menu.h) | Enabled leaves return a command ID through the active router. Applications execute the command. |
| [MenuFlyoutSubItem](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/menu-bar?view=net-maui-11.0) | Nest commands in a submenu | **Direct** | [`desk_flyout_submenu`](../include/srvros/desk_flyout.h) | Map parent IDs to borrowed child rows. Keyboard and pointer navigation support four levels including the root. |
| [MenuFlyoutSeparator](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/menu-bar?view=net-maui-11.0) | Divide groups of menu commands | **Direct** | [`DESK_MENU_SEPARATOR`](../include/srvros/desktop_menu.h) | Separators divide command groups and are skipped by keyboard and pointer selection. |
| [SwipeItem](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/swipeview?view=net-maui-11.0) | Expose a command when content slides | **Direct** | [`desk_collection_view`](../include/srvros/desk_collection_view.h) | One caller-labeled trailing action returns a model ID. The owner executes the command. |
| [SwipeItemView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/swipeview?view=net-maui-11.0) | Use a custom view as a swipe action | **Absent** | [`desk_collection_view`](../include/srvros/desk_collection_view.h) | The trailing action has a label. It does not host an arbitrary custom view. |
| [SwipeItems](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/swipeview?view=net-maui-11.0) | Group commands for a swipe direction | **Partial** | [`desk_collection_view`](../include/srvros/desk_collection_view.h) | One trailing action is supported. Groups of directional commands are not. |

### Composition

| MAUI element or API | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [ContentPresenter](https://learn.microsoft.com/en-us/dotnet/api/microsoft.maui.controls.contentpresenter?view=net-maui-11.0) | Place child content inside a template | **Partial** | [`desk_panel`](../include/srvros/desk_layout.h) | The content slot can host a caller-configured widget or nested layout. There is no control-template runtime. |
| [FormattedString](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/label?view=net-maui-11.0) | Combine styled inline text runs | **Direct** | [`desk_runs_draw`](../include/srvros/desk_content.h) | Draw borrowed UTF-8 runs with independent fonts and colors. Wrapping uses glyph boundaries and explicit newlines. |
| [Span](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/label?view=net-maui-11.0) | Style a portion of a label | **Direct** | [`desk_text_run`](../include/srvros/desk_content.h) | Choose the font and color of a text segment. Per-run gestures and text decoration are not provided. |
| [RadioButtonGroup](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/radiobutton?view=net-maui-11.0) | Coordinate a group's selected value | **Direct** | [`desk_radio_group`](../include/srvros/desk_choices.h) | Keeps a selected index over borrowed checks. Programmatic selection can also clear the group. |
| [LinearItemsLayout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/collectionview/layout?view=net-maui-11.0) | Lay out collection items along an axis | **Partial** | [`desk_collection`](../include/srvros/desk_collection.h) | A single column produces a vertical list of fixed-height rows. Horizontal scrolling is not provided. |
| [GridItemsLayout](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/collectionview/layout?view=net-maui-11.0) | Arrange collection items in multiple tracks | **Direct** | [`desk_collection`](../include/srvros/desk_collection.h) | Fixed-height rows contain a caller-selected number of columns. Full-width headers support groups. The caller draws each tile. |

### Legacy cells

| MAUI element or API | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [TextCell](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/listview?view=net-maui-11.0) | Present a title with optional detail | **Direct** | [`desk_list_item`](../src/list.c) | Detail appears only when the row area exceeds 380 logical pixels. MAUI deprecates this cell. |
| [ImageCell](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/listview?view=net-maui-11.0) | Present an image alongside text | **Partial** | [`desk_list_item`](../src/list.c) | Rows show a built-in file or folder marker. Custom image sources are missing. Deprecated in MAUI. |
| [EntryCell](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/listview?view=net-maui-11.0) | Embed an editable field in a row | **Compose** | [`desk_edit + desk_label_draw`](../include/srvros/desk_edit.h) | Arrange a field with its caption. The owner manages row focus and data updates. Deprecated in MAUI. |
| [SwitchCell](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/listview?view=net-maui-11.0) | Embed an on/off control in a row | **Compose** | [Grouped switches example](../examples/collections.c) | Arrange labeled switches in grouped sections and manage their state in the application. Deprecated in MAUI. |
| [ViewCell](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/listview?view=net-maui-11.0) | Host arbitrary content in a legacy row | **Partial** | [`desk_collection`](../include/srvros/desk_collection.h) | A caller draws each visible tile and resets recycled slot state. It is not an arbitrary embedded interactive widget host. Deprecated in MAUI. |
| [TableRoot](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/tableview?view=net-maui-11.0) | Group sections in a legacy TableView | **Compose** | [Grouped switches example](../examples/collections.c) | The application composes sections and controls. There is no legacy section tree. |
| [TableSection](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/tableview?view=net-maui-11.0) | Group related cells under a heading | **Compose** | [Grouped switches example](../examples/collections.c) | The application places section headings and controls and supplies their semantics. |

### Dialogs

| MAUI element or API | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [DisplayAlertAsync](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/pop-ups?view=net-maui-11.0) | Show a message and optional confirmation | **Direct** | [`desk_dialog`](../include/srvros/desk_dialog.h) | Supports up to three choices. The [example](../examples/workspace.c) uses a modal router for confirmation and restores focus on dismissal. |
| [DisplayActionSheetAsync](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/pop-ups?view=net-maui-11.0) | Choose among a list of actions | **Partial** | [`desk_palette_choose`](../include/srvros/desk_palette.h) | Returns a selection from a list. The app assigns cancel and destructive behavior. |
| [DisplayPromptAsync](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/pop-ups?view=net-maui-11.0) | Request a line of user input | **Direct** | [`desk_prompt`](../include/srvros/desk_prompt.h) | Supplies a bounded editor and accept or cancel actions. The caller handles the result and clipboard. |
| [FilePicker](https://learn.microsoft.com/en-us/dotnet/maui/platform-integration/storage/file-picker?view=net-maui-11.0) | Choose a file using a platform service | **Partial** | [SDL3 picker](../adapters/sdl3/srvrui_sdl3_picker.h), [portable panel](../include/srvros/desk_file_picker.h) | The asynchronous native adapter selects a single BMP when a provider is available. The portable panel accepts owner-supplied listings. General filters, multiple selection and permission handling remain application work. |

### Map elements

| MAUI element or API | Primary job | Fit | SrvrUI evidence | Behavior and limits |
|---|---|---|---|---|
| [Pin](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/map?view=net-maui-11.0) | Mark a geographic point | **Absent** | [Build list](../CMakeLists.txt) | There is no map annotation layer or geographic coordinate system. |
| [Circle](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/map?view=net-maui-11.0) | Draw a geographic radius | **Absent** | [Canvas](../include/srvros/desk_render.h) | The canvas has no distance-to-map projection or map overlay layer. |
| [Polygon](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/map?view=net-maui-11.0) | Outline a geographic area | **Absent** | [Bitmap](../include/srvros/desk_bitmap.h) | A map polygon uses locations. A screen-space bitmap outline cannot project geography. |
| [Polyline](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/map?view=net-maui-11.0) | Trace a route using geographic points | **Absent** | [Bitmap](../include/srvros/desk_bitmap.h) | A raster line helper alone lacks geographic projection and map overlays. |

## SrvrUI specialties

A comparison that starts with MAUI names can hide these reusable SrvrUI features.
The entries below describe available building blocks, including composites and models.

| SrvrUI API | Primary job | What the library provides |
|---|---|---|
| [`desk_table`](../include/srvros/desk_table.h) | Display sortable data in aligned columns | Up to 8 columns and 256 rows. The control signals sort requests and preserves selection by ID. MAUI TableView instead groups settings cells. |
| [`desk_palette`](../include/srvros/desk_palette.h) | Find commands and choose results | Token filtering, stable IDs and selection-only mode are packaged together. In MAUI combine a search field and collection. |
| [`desk_color_panel`](../include/srvros/desk_color_panel.h) | Edit an RGB color | Three sliders, twelve swatches, preview and a hex value form one panel. The app applies or copies the result. |
| [`desk_paint`](../include/srvros/desk_paint.h) | Draw and edit an image | Pen, line, box and pan tools work over a caller-owned bitmap. One gesture can be undone as a unit. |
| [`desk_bitmap`](../include/srvros/desk_bitmap.h) | Track raster edits with rollback | Owns no storage. The caller supplies working pixels and 2–8 history frames. MAUI drawing surfaces do not supply this edit history. |
| [`desk_terminal_view`](../include/srvros/desk_terminal_view.h) | Present a terminal screen | Provides scrollback, selection, copy and key encoding. The application handles the process and terminal transport. |
| [`desk_document`](../include/srvros/desk_document.h) | Read structured text with navigation | Renders up to 64 blocks, including headings, notes and code, with wrapping, scrolling and jumps by ID. |
| [`desk_properties`](../include/srvros/desk_properties.h) | Inspect a read-only property sheet | Displays up to 16 label/value pairs. It stacks narrow layouts, wraps fields and exports text. |
| [`desk_calendar`](../include/srvros/desk_calendar.h) | Embed a month grid | The app can display the calendar persistently and set today and the first weekday. A MAUI DatePicker opens a picker. |
| [`desk_notice`](../include/srvros/desk_notice.h) | Present a status card | Heading, message, tone and reserved accessory space form a card. Lifetime and dismissal belong to the app. |
| [`desk_file_picker`](../include/srvros/desk_file_picker.h) | Embed open, save and folder selection | The reusable panel requests browsing and reports the selected path. Applications provide the filesystem operations. |
| [`desk_searchbar`](../include/srvros/desk_searchbar.h) | Offer document find and replace | The optional replacement row requests replace or replace-all. The app applies changes through its document model. |

## Scope and sources

- **Microsoft baseline.** The [support policy](https://dotnet.microsoft.com/en-us/platform/support/policy/maui) lists MAUI 11.0.20. The inventory uses the MAUI 11 version of the [catalog](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/?view=net-maui-11.0), cross-checked against [11.0 release notes](https://learn.microsoft.com/en-us/dotnet/maui/whats-new/dotnet-11?view=net-maui-11.0) and [Controls.Core package documentation](https://www.nuget.org/packages/Microsoft.Maui.Controls.Core/11.0.20). Catalog entries include optional Microsoft packages such as Maps and Blazor Hybrid.
- **Legacy entries.** Microsoft marks [Frame](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/frame?view=net-maui-11.0) obsolete and recommends Border. [ListView and its five cell types](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/listview?view=net-maui-11.0) and [TableView](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/tableview?view=net-maui-11.0) are deprecated. Microsoft recommends CollectionView. They remain visible here for migration work.
- **SrvrUI boundary.** Ratings use the [standalone CMake targets and installed headers](../CMakeLists.txt). The package includes the [menu bar](../include/srvros/desk_menu.h) and [popup](../include/srvros/desk_popup.h). Battery, directory listing, file-search interfaces and desktop command transport remain specific to SrvrOS. The [file picker](../include/srvros/desk_file_picker.h) is portable because its owner supplies listings and performs I/O.
- **Method.** This is a source and API comparison. It excludes Community Toolkit and vendor controls, platform-specific native widgets, abstract base types, handlers and nonvisual infrastructure. The supplemental list is selective. No application was ported or benchmarked to assign the ratings.
