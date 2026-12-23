#include <srvros/desk_graphics.h>
#include <limits.h>

static int valid_frame(struct desk_rect r) {
    return r.w >= 0 && r.h >= 0 && (int64_t)r.x + r.w <= INT32_MAX &&
        (int64_t)r.y + r.h <= INT32_MAX;
}
int desk_graphics_configure(struct desk_graphics *v, struct desk_rect frame,
    desk_graphics_draw_fn draw, void *context) {
    if (!v || !valid_frame(frame)) return 0;
    v->frame = frame; v->draw = draw; v->context = context;
    return 1;
}
struct desk_rect desk_graphics_invalidate(const struct desk_graphics *v, struct desk_rect local) {
    if (!v || local.w <= 0 || local.h <= 0 || !valid_frame(v->frame)) return (struct desk_rect){0};
    struct desk_rect bounds = {0, 0, v->frame.w, v->frame.h};
    local = desk_intersect(local, bounds);
    if (local.w <= 0 || local.h <= 0) return (struct desk_rect){0};
    local.x += v->frame.x; local.y += v->frame.y;
    return local;
}
int desk_graphics_map_point(const struct desk_graphics *v, int32_t x, int32_t y,
    int32_t *local_x, int32_t *local_y) {
    if (!v || !local_x || !local_y || !valid_frame(v->frame)) return 0;
    int64_t lx = (int64_t)x - v->frame.x, ly = (int64_t)y - v->frame.y;
    if (lx < 0 || ly < 0 || lx >= v->frame.w || ly >= v->frame.h) return 0;
    *local_x = (int32_t)lx; *local_y = (int32_t)ly; return 1;
}
void desk_graphics_draw(struct desk_canvas *canvas, const struct desk_graphics *v) {
    if (!canvas || !v || !v->draw || !valid_frame(v->frame)) return;
    struct desk_rect previous = canvas->clip;
    struct desk_rect clip = desk_intersect(previous, v->frame);
    if (clip.w <= 0 || clip.h <= 0) return;
    desk_clip(canvas, clip);
    v->draw(canvas, v->frame, v->context);
    canvas->clip = previous;
}
