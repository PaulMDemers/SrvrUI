#include <srvros/desk_content.h>
#include <srvros/image_limits.h>

void desk_image_button_configure(struct desk_image_button *v, struct desk_rect r, int enabled) {
    desk_button_configure(&v->button, r, enabled);
}
int desk_image_button_set(struct desk_image_button *v, const uint32_t *p,
                          uint32_t w, uint32_t h, uint32_t stride) {
    if ((!p && (w || h || stride)) || (p && (!w || !h || stride < w)) ||
        w > SRV_IMAGE_MAX_DIMENSION || h > SRV_IMAGE_MAX_DIMENSION ||
        (uint64_t)w * h > SRV_IMAGE_MAX_PIXELS ||
        (h && (uint64_t)(h - 1) * stride + w > SIZE_MAX / sizeof(uint32_t))) return -1;
    v->pixels = p; v->width = w; v->height = h; v->stride = stride;
    return 0;
}
void desk_image_button_draw(struct desk_canvas *c, const struct desk_image_button *v,
                            const struct desk_theme *t) {
    desk_button_draw(c, &v->button, "", t);
    struct desk_rect r = desk_widget_inset(v->button.frame, 4);
    if (!v->pixels || r.w <= 0 || r.h <= 0) return;
    int w = (int)v->width, h = (int)v->height;
    if (w > r.w) {
        h = (int)((int64_t)h * r.w / w);
        if (!h) h = 1;
        w = r.w;
    }
    if (h > r.h) {
        w = (int)((int64_t)w * r.h / h);
        if (!w) w = 1;
        h = r.h;
    }
    int x = r.x + (r.w - w) / 2, y = r.y + (r.h - h) / 2;
    struct desk_rect q = desk_canvas_physical_rect(c,
        desk_intersect(c->clip, (struct desk_rect){x, y, w, h}));
    unsigned d = desk_canvas_scale(c);
    for (int py = q.y; py < q.y + q.h; py++) {
        for (int px = q.x; px < q.x + q.w; px++) {
            size_t sy = (size_t)((py - y * (int)d) / (int)d) * v->height / h;
            size_t sx = (size_t)((px - x * (int)d) / (int)d) * v->width / w;
            uint32_t s = v->pixels[sy * v->stride + sx];
            uint32_t *dst = c->pixels + (size_t)py * c->stride + px;
            uint32_t b = *dst, a = s >> 24;
            unsigned rr = (((s >> 16) & 255) * a + ((b >> 16) & 255) * (255 - a) + 127) / 255;
            unsigned gg = (((s >> 8) & 255) * a + ((b >> 8) & 255) * (255 - a) + 127) / 255;
            unsigned bb = ((s & 255) * a + (b & 255) * (255 - a) + 127) / 255;
            *dst = (rr << 16) | (gg << 8) | bb;
        }
    }
    c->pixel_writes += (uint64_t)q.w * q.h;
}

struct cursor { size_t run; const char *p; };
static int next_glyph(const struct desk_text_run *runs, size_t count, struct cursor *cur,
                      char glyph[5], const struct desk_text_run **run) {
    while (cur->run < count) {
        *run = &runs[cur->run];
        if (!cur->p) cur->p = (*run)->text;
        if (!cur->p || !*cur->p) {
            cur->run++; cur->p = NULL;
            continue;
        }
        const char *start = cur->p;
        desk_utf8_next(&cur->p);
        size_t n = (size_t)(cur->p - start);
        if (n > 4) n = 4;
        for (size_t i = 0; i < 5; i++) glyph[i] = 0;
        for (size_t i = 0; i < n; i++) glyph[i] = start[i];
        return 1;
    }
    return 0;
}
static int runs_layout(struct desk_canvas *c, struct desk_rect frame,
                       const struct desk_text_run *runs, size_t count) {
    if (!runs || frame.w <= 0) return 0;
    struct cursor cur = {0, NULL};
    int64_t y = 0;
    while (cur.run < count) {
        struct cursor begin = cur, scan = cur;
        const struct desk_text_run *run;
        char glyph[5];
        int64_t width = 0;
        int height = 0, any = 0;
        while (next_glyph(runs, count, &scan, glyph, &run)) {
            if (!run->font || !run->font->line_height) { cur = scan; continue; }
            if (glyph[0] == '\n') {
                cur = scan; any = 1;
                if ((int)run->font->line_height > height) height = run->font->line_height;
                break;
            }
            int advance = desk_text_width(run->font, glyph);
            if (width + advance > frame.w && any) break;
            width += advance; any = 1;
            if ((int)run->font->line_height > height) height = run->font->line_height;
            cur = scan;
        }
        if (!any) break;
        if (c && y < frame.h) {
            struct cursor draw = begin;
            int64_t x = 0;
            while ((draw.run < cur.run || (draw.run == cur.run && draw.p != cur.p)) &&
                   next_glyph(runs, count, &draw, glyph, &run)) {
                if (!run->font || !run->font->line_height || glyph[0] == '\n') continue;
                if ((int64_t)frame.x + x <= INT32_MAX && (int64_t)frame.y + y <= INT32_MAX)
                    desk_text(c, run->font, (int32_t)(frame.x + x), (int32_t)(frame.y + y), glyph, run->color);
                x += desk_text_width(run->font, glyph);
            }
        }
        y += height;
        if (y > INT32_MAX) return INT32_MAX;
    }
    return (int)y;
}
int desk_runs_height(const struct desk_text_run *runs, size_t count, int width) {
    return runs_layout(NULL, (struct desk_rect){0, 0, width, 0}, runs, count);
}
void desk_runs_draw(struct desk_canvas *c, struct desk_rect frame,
                    const struct desk_text_run *runs, size_t count) {
    if (!c || frame.w <= 0 || frame.h <= 0) return;
    struct desk_rect old = c->clip;
    desk_clip(c, desk_intersect(old, frame));
    runs_layout(c, frame, runs, count);
    c->clip = old;
}
