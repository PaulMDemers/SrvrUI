#ifndef SRVROS_DESK_VECTOR_H
#define SRVROS_DESK_VECTOR_H
#include <srvros/desk_shapes.h>

struct desk_point { int32_t x,y; };
enum desk_join { DESK_JOIN_MITER, DESK_JOIN_BEVEL, DESK_JOIN_ROUND };
enum desk_fill_rule { DESK_NONZERO, DESK_EVEN_ODD };
struct desk_vector_style {
    struct desk_paint_style paint;
    enum desk_join join;
    enum desk_fill_rule rule;
};
enum desk_vector_op { DESK_MOVE_TO, DESK_LINE_TO, DESK_QUAD_TO, DESK_CUBIC_TO, DESK_CLOSE };
struct desk_vector_command {
    enum desk_vector_op op;
    struct desk_point end, control1, control2;
};
/* Scratch is borrowed for one call. Provide one slot per flattened point.
 * The renderer never retains pointers. A negative result leaves pixels intact.
 * Coordinates are logical integers in [-32767,32767], width is 0..4096.
 * Paths use centered strokes with butt caps and a miter limit of four radii.
 * Fill implicitly closes open contours. After CLOSE start with another MOVE. */
struct desk_vector_slot { int32_t x,y,crossing,winding; unsigned flags; };
struct desk_vector_scratch { struct desk_vector_slot *slots; size_t capacity; };
enum desk_vector_result { DESK_VECTOR_OK=0, DESK_VECTOR_INVALID=-1, DESK_VECTOR_FULL=-2 };

int desk_vector_path(struct desk_canvas *,const struct desk_vector_command *,size_t,
                     struct desk_vector_style,struct desk_vector_scratch);
int desk_line(struct desk_canvas *,struct desk_point,struct desk_point,uint32_t stroke,int32_t width);
int desk_polyline(struct desk_canvas *,const struct desk_point *,size_t,
                  struct desk_vector_style,struct desk_vector_scratch);
int desk_polygon(struct desk_canvas *,const struct desk_point *,size_t,
                 struct desk_vector_style,struct desk_vector_scratch);
#endif
