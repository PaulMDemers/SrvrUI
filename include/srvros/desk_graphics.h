#ifndef SRVROS_DESK_GRAPHICS_H
#define SRVROS_DESK_GRAPHICS_H
#include <srvros/desk_render.h>
/* Callback and context are borrowed; drawing uses canvas coordinates. */
typedef void (*desk_graphics_draw_fn)(struct desk_canvas *, struct desk_rect, void *);
struct desk_graphics { struct desk_rect frame; desk_graphics_draw_fn draw; void *context; };
/* Initialize with a zeroed structure before first configuration. Returns 1 on
 * success, 0 on invalid input. The caller damages both old and new frames
 * when changing the frame, callback or context. */
int desk_graphics_configure(struct desk_graphics *, struct desk_rect, desk_graphics_draw_fn, void *);
/* Clip local damage to the frame and map to canvas coordinates. Invalid or
 * empty input returns a zero rectangle. The caller accumulates the result. */
struct desk_rect desk_graphics_invalidate(const struct desk_graphics *, struct desk_rect local);
int desk_graphics_map_point(const struct desk_graphics *, int32_t x, int32_t y, int32_t *local_x, int32_t *local_y);
void desk_graphics_draw(struct desk_canvas *, const struct desk_graphics *);
#endif
