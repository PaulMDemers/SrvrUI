#include <srvros/desk_carousel.h>
#include <limits.h>
#include <string.h>

void desk_carousel_init(struct desk_carousel *c) { memset(c, 0, sizeof(*c)); }

void desk_carousel_configure(struct desk_carousel *c, struct desk_rect r, int enabled, size_t count) {
    /* Neighboring page frames can extend one width beyond either edge. */
    if (r.w < 0 || r.h < 0 || (int64_t)r.x - r.w < INT32_MIN ||
        (int64_t)r.x + 2LL*r.w > INT32_MAX || (int64_t)r.y + r.h > INT32_MAX)
        return;
    c->frame = r;
    c->count = count;
    if (!count) c->position = 0;
    else if (c->position >= count) c->position = count - 1;
    c->pending = c->dragging = c->offset = 0;
    c->enabled = enabled && count && r.w > 0 && r.h > 0;
    if (!c->enabled) c->focused = 0;
}

unsigned desk_carousel_set(struct desk_carousel *c, size_t p) {
    if (!c->count) p = 0;
    else if (p >= c->count) p = c->count - 1;
    if (p == c->position) return 0;
    c->position = p;
    return DESK_WIDGET_CHANGED | DESK_WIDGET_REDRAW;
}

unsigned desk_carousel_event(struct desk_carousel *c, struct desk_widget_event e) {
    if (e.type == DESK_WIDGET_CANCEL || e.type == DESK_WIDGET_FOCUS_OUT) {
        int redraw = c->pending || c->dragging || (e.type == DESK_WIDGET_FOCUS_OUT && c->focused);
        c->pending = c->dragging = c->offset = 0;
        if (e.type == DESK_WIDGET_FOCUS_OUT) c->focused = 0;
        return redraw ? DESK_WIDGET_REDRAW : 0;
    }
    if (!c->enabled) return 0;
    if (e.type == DESK_WIDGET_FOCUS_IN) { c->focused = 1; return DESK_WIDGET_REDRAW; }
    if (e.type != DESK_WIDGET_POINTER) return 0;
    if (e.pressed) {
        c->pending = e.down && desk_widget_contains(c->frame, e.x, e.y);
        c->dragging = c->offset = 0;
        c->start_x = e.x; c->start_y = e.y;
        return 0;
    }
    if (!c->pending && !c->dragging) return 0;
    int64_t dx = (int64_t)e.x - c->start_x, dy = (int64_t)e.y - c->start_y;
    int64_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (c->pending && (ax >= 8 || ay >= 8)) {
        c->pending = 0;
        if (ax > ay) c->dragging = 1;
        else return 0;
    }
    if (!c->dragging) { if (!e.down) c->pending = 0; return 0; }
    if (dx > c->frame.w) dx = c->frame.w;
    if (dx < -(int64_t)c->frame.w) dx = -(int64_t)c->frame.w;
    c->offset = (int)dx;
    if (!e.down) {
        unsigned result = DESK_WIDGET_REDRAW;
        c->dragging = c->offset = 0;
        if (ax >= ((int64_t)c->frame.w + 3) / 4) {
            if (dx < 0 && c->position < c->count - 1) result |= desk_carousel_set(c, c->position + 1);
            else if (dx > 0 && c->position) result |= desk_carousel_set(c, c->position - 1);
        }
        return result;
    }
    return DESK_WIDGET_REDRAW;
}

unsigned desk_carousel_key(struct desk_carousel *c, const struct srv_key_event *k) {
    if ((k->flags & SRV_KEY_CANCEL) || ((k->flags & SRV_KEY_DOWN_EVENT) && k->usage == SRV_KEY_ESCAPE))
        return desk_carousel_event(c, (struct desk_widget_event){.type=DESK_WIDGET_CANCEL});
    if (!c->enabled || !c->focused || !(k->flags & SRV_KEY_DOWN_EVENT) ||
        (k->modifiers & (SRV_KEY_CTRL | SRV_KEY_ALT | SRV_KEY_META))) return 0;
    size_t p = c->position;
    switch (k->usage) {
    case SRV_KEY_LEFT: if (p) --p; break;
    case SRV_KEY_RIGHT: if (p < c->count - 1) ++p; break;
    case SRV_KEY_HOME: p = 0; break;
    case SRV_KEY_END: p = c->count - 1; break;
    default: return 0;
    }
    unsigned redraw = c->pending || c->dragging ? DESK_WIDGET_REDRAW : 0;
    c->pending = c->dragging = c->offset = 0;
    return desk_carousel_set(c, p) | redraw;
}

static void draw_page(struct desk_canvas *canvas, struct desk_rect viewport,
                      struct desk_rect frame, size_t index, const struct desk_carousel *c) {
    desk_clip(canvas, desk_intersect(viewport, frame));
    c->page(canvas, frame, index, c->context);
}

void desk_carousel_draw(struct desk_canvas *canvas, const struct desk_carousel *c, const struct desk_theme *t) {
    if (!c->count || c->frame.w <= 0 || c->frame.h <= 0) return;
    struct desk_rect old = canvas->clip, area = c->frame;
    int indicator = area.h >= 20 ? 12 : 0;
    area.h -= indicator;
    struct desk_rect viewport = desk_intersect(old, area);
    if (c->page) {
        struct desk_rect r = area;
        r.x += c->offset;
        draw_page(canvas, viewport, r, c->position, c);
        if (c->offset < 0 && c->position < c->count - 1) {
            r.x += area.w;
            draw_page(canvas, viewport, r, c->position + 1, c);
        } else if (c->offset > 0 && c->position) {
            r.x -= area.w;
            draw_page(canvas, viewport, r, c->position - 1, c);
        }
    }
    desk_clip(canvas, desk_intersect(old, c->frame));
    if (indicator && c->frame.w >= 5) {
        size_t n = c->count < 9 ? c->count : 9;
        size_t fit = ((size_t)c->frame.w + 3) / 8;
        if (n > fit) n = fit;
        size_t start = c->position > n/2 ? c->position - n/2 : 0;
        if (start > c->count - n) start = c->count - n;
        int width = (int)n*8 - 3;
        int x = c->frame.x + (c->frame.w - width)/2;
        for (size_t i = 0; i < n; i++)
            desk_fill(canvas, (struct desk_rect){x+(int)i*8,c->frame.y+c->frame.h-8,5,5},
                      start+i == c->position ? t->accent : t->muted);
    }
    if (c->focused) {
        struct desk_rect r = c->frame;
        desk_fill(canvas, (struct desk_rect){r.x,r.y,r.w,1}, t->accent);
        desk_fill(canvas, (struct desk_rect){r.x,r.y+r.h-1,r.w,1}, t->accent);
        desk_fill(canvas, (struct desk_rect){r.x,r.y,1,r.h}, t->accent);
        desk_fill(canvas, (struct desk_rect){r.x+r.w-1,r.y,1,r.h}, t->accent);
    }
    canvas->clip = old;
}
