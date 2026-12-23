#ifndef SRVROS_DESK_SHAPES_H
#define SRVROS_DESK_SHAPES_H
#include <srvros/desk_render.h>
struct desk_paint_style { uint32_t fill, stroke; int32_t width; int filled; };
struct desk_radii { int32_t top_left, top_right, bottom_right, bottom_left; };
/* Colors are packed RGB (the high byte is ignored). A nonzero filled flag
 * paints the interior; a positive width paints an inside stroke in logical
 * pixels. Zero width disables the stroke. Negative width or radii and invalid
 * canvases are rejected with a negative result. Nonpositive rectangle sizes
 * are successful no-ops. Each radius is clamped to half the shorter side. */
int desk_rectangle(struct desk_canvas *, struct desk_rect, struct desk_paint_style);
int desk_round_rectangle(struct desk_canvas *, struct desk_rect, struct desk_radii, struct desk_paint_style);
int desk_ellipse(struct desk_canvas *, struct desk_rect, struct desk_paint_style);
#endif
