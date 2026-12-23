#ifndef SRVROS_DESK_CAROUSEL_H
#define SRVROS_DESK_CAROUSEL_H
#include <srvros/desk_widgets.h>
#include <srvros/key_event.h>
#include <stddef.h>
/* Page callback and context are borrowed. Pages snap after a horizontal drag.
 * Left and Right navigate, Home and End select the ends, and Escape cancels
 * an in-progress gesture. The owner retains page data and handles redraws. */
typedef void (*desk_carousel_page_fn)(struct desk_canvas *, struct desk_rect, size_t, void *);
struct desk_carousel {
    struct desk_rect frame;
    size_t count, position;
    int enabled, focused, pending, dragging, start_x, start_y, offset;
    desk_carousel_page_fn page; void *context;
};
void desk_carousel_init(struct desk_carousel *c);
void desk_carousel_configure(struct desk_carousel *c, struct desk_rect frame, int enabled, size_t count);
unsigned desk_carousel_set(struct desk_carousel *c, size_t position);
unsigned desk_carousel_event(struct desk_carousel *c, struct desk_widget_event event);
unsigned desk_carousel_key(struct desk_carousel *c, const struct srv_key_event *key);
void desk_carousel_draw(struct desk_canvas *canvas, const struct desk_carousel *c, const struct desk_theme *theme);
#endif
