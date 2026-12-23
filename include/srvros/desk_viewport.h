#ifndef SRVROS_DESK_VIEWPORT_H
#define SRVROS_DESK_VIEWPORT_H
#include <srvros/desk_widgets.h>

/* Zero-initialize. The owner keeps the unscrolled child rectangles, in pixels
 * relative to (0,0) in the content. A viewport may be borrowed by one desk_ui.
 * Configure after measuring content, then place each child. A zero bar width
 * makes the viewport wheel/keyboard only. Failure leaves the viewport intact. */
struct desk_viewport {
    struct desk_rect bounds, clip;
    struct desk_scrollbar horizontal, vertical;
};
int desk_viewport_configure(struct desk_viewport *view, struct desk_rect bounds,
                            int32_t content_width, int32_t content_height, int32_t bar_width);
/* Translate a local rectangle into canvas space without truncating the frame.
 * Invalid or unrepresentable coordinates return an empty rectangle. */
struct desk_rect desk_viewport_place(const struct desk_viewport *view, struct desk_rect local);

/* When an event or focus change reports SCROLLED, place and configure children
 * again before the next event or draw. This translation alone must not call
 * desk_ui_layout_changed, which cancels capture and reveals keyboard focus. */
#define DESK_UI_SCROLLED (1u << 15)
unsigned desk_viewport_scroll(struct desk_viewport *view, int64_t dx, int64_t dy);
/* Reveal an already placed frame. Oversize frames align to the leading edge. */
unsigned desk_viewport_reveal(struct desk_viewport *view, struct desk_rect placed);
#endif
