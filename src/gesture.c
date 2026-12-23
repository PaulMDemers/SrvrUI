#include <srvros/desk_gesture.h>
#include <limits.h>
#include <string.h>

enum gesture_mode { GESTURE_PENDING, GESTURE_HORIZONTAL, GESTURE_VERTICAL };
enum { GESTURE_DIRECTION_SLOP = 8 };

static int32_t clamp64(int64_t value) {
    if (value > INT32_MAX) return INT32_MAX;
    if (value < INT32_MIN) return INT32_MIN;
    return (int32_t)value;
}

static struct desk_gesture_result result(struct desk_gesture *g, unsigned flags) {
    struct desk_gesture_result r = { flags, g->item_id, 0, g->offset };
    return r;
}

void desk_gesture_init(struct desk_gesture *g) {
    memset(g, 0, sizeof(*g));
}

struct desk_gesture_result desk_gesture_begin(struct desk_gesture *g, uint64_t id,
                                              int32_t x, int32_t y, int at_top) {
    if (g->active) {
        g->offset = g->revealed ? -DESK_GESTURE_REVEAL_EXTENT : 0;
        g->pull = 0;
    }
    g->active = 1;
    g->mode = GESTURE_PENDING;
    g->item_id = id;
    g->start_x = x;
    g->start_y = y;
    g->last_y = y;
    g->at_top = at_top;
    g->pull = 0;
    if (g->revealed && g->revealed_id != id) {
        g->revealed = 0;
        g->offset = 0;
    }
    g->base_offset = g->revealed ? g->offset : 0;
    return result(g, 0);
}

struct desk_gesture_result desk_gesture_move(struct desk_gesture *g, int32_t x, int32_t y) {
    struct desk_gesture_result r;
    int64_t dx, dy, abs_x, abs_y;
    if (!g->active) return result(g, 0);
    dx = (int64_t)x - g->start_x;
    dy = (int64_t)y - g->start_y;
    abs_x = dx < 0 ? -dx : dx;
    abs_y = dy < 0 ? -dy : dy;
    if (g->mode == GESTURE_PENDING &&
        (abs_x > GESTURE_DIRECTION_SLOP || abs_y > GESTURE_DIRECTION_SLOP))
        g->mode = abs_x > abs_y ? GESTURE_HORIZONTAL : GESTURE_VERTICAL;
    r = result(g, g->mode != GESTURE_PENDING ? DESK_GESTURE_CAPTURE : 0);
    if (g->mode == GESTURE_HORIZONTAL) {
        int64_t offset = (int64_t)g->base_offset + dx;
        if (offset > 0) offset = 0;
        if (offset < -DESK_GESTURE_REVEAL_EXTENT) offset = -DESK_GESTURE_REVEAL_EXTENT;
        g->offset = (int32_t)offset;
        r.offset = g->offset;
        r.flags |= DESK_GESTURE_CHANGED;
    } else if (g->mode == GESTURE_VERTICAL) {
        if (g->revealed || g->offset) {
            g->revealed = 0;
            g->offset = 0;
            r.offset = 0;
            r.flags |= DESK_GESTURE_CHANGED;
        }
        if (g->at_top) {
            int64_t previous = g->last_y, current = y;
            if (previous > g->start_y) previous = g->start_y;
            if (current > g->start_y) current = g->start_y;
            r.scroll_delta = clamp64(previous - current);
            g->pull = (dy > 0 && !g->busy) ? clamp64(dy) : 0;
            r.flags |= DESK_GESTURE_CHANGED;
        } else {
            r.scroll_delta = clamp64((int64_t)g->last_y - y);
        }
        if (r.scroll_delta) r.flags |= DESK_GESTURE_SCROLL;
    }
    g->last_y = y;
    return r;
}

struct desk_gesture_result desk_gesture_end(struct desk_gesture *g, int32_t x, int32_t y) {
    struct desk_gesture_result r = desk_gesture_move(g, x, y);
    if (!g->active) return r;
    if (g->mode == GESTURE_PENDING) {
        r.flags |= DESK_GESTURE_TAP;
    } else if (g->mode == GESTURE_HORIZONTAL) {
        g->revealed = g->offset <= -DESK_GESTURE_REVEAL_EXTENT / 2;
        g->offset = g->revealed ? -DESK_GESTURE_REVEAL_EXTENT : 0;
        g->revealed_id = g->item_id;
        r.offset = g->offset;
        r.flags |= DESK_GESTURE_REVEAL | DESK_GESTURE_CHANGED;
    } else if (g->pull >= DESK_GESTURE_REFRESH_THRESHOLD && !g->busy) {
        g->busy = 1;
        r.flags |= DESK_GESTURE_REFRESH;
    }
    g->active = 0;
    g->mode = GESTURE_PENDING;
    g->pull = 0;
    r.flags &= ~DESK_GESTURE_CAPTURE;
    return r;
}

struct desk_gesture_result desk_gesture_cancel(struct desk_gesture *g) {
    struct desk_gesture_result r = result(g, (g->active || g->revealed || g->offset)
                                               ? DESK_GESTURE_CHANGED : 0);
    g->active = 0;
    g->mode = GESTURE_PENDING;
    g->revealed = 0;
    g->offset = 0;
    g->pull = 0;
    r.offset = 0;
    return r;
}

struct desk_gesture_result desk_gesture_key_reveal(struct desk_gesture *g, uint64_t id) {
    g->active = 0;
    g->mode = GESTURE_PENDING;
    g->pull = 0;
    g->base_offset = 0;
    g->item_id = id;
    g->revealed = !(g->revealed && g->revealed_id == id);
    g->revealed_id = id;
    g->offset = g->revealed ? -DESK_GESTURE_REVEAL_EXTENT : 0;
    return result(g, DESK_GESTURE_REVEAL | DESK_GESTURE_CHANGED);
}

struct desk_gesture_result desk_gesture_key_refresh(struct desk_gesture *g) {
    struct desk_gesture_result r = desk_gesture_cancel(g);
    if (!g->busy) {
        g->busy = 1;
        r.flags |= DESK_GESTURE_REFRESH;
    }
    return r;
}

void desk_gesture_refresh_complete(struct desk_gesture *g) {
    g->busy = 0;
}
