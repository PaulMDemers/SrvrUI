#include <srvros/desk_graphics.h>
#include <assert.h>
#include <string.h>
#include <limits.h>

static void paint(struct desk_canvas *c, struct desk_rect frame, void *context) {
    (void)context;
    desk_fill(c, (struct desk_rect){frame.x - 2, frame.y - 2, frame.w + 4, frame.h + 4}, 0x123456);
    desk_fill(c, (struct desk_rect){frame.x + 2, frame.y + 1, 3, 4}, 0xabcdef);
}
static void density(unsigned scale) {
    uint32_t full[32 * 20], tiled[32 * 20];
    struct desk_canvas a, b;
    for (size_t i = 0; i < 32 * 20; i++) full[i] = tiled[i] = 0xdeadbeef;
    assert(desk_canvas_init_scaled(&a, full, 12, 10, 32, scale) == 0);
    assert(desk_canvas_init_scaled(&b, tiled, 12, 10, 32, scale) == 0);
    struct desk_graphics v = {0};
    assert(desk_graphics_configure(&v, (struct desk_rect){2, 2, 7, 6}, paint, NULL));
    desk_graphics_draw(&a, &v);
    for (int y = 0; y < 10; y += 2) for (int x = 0; x < 12; x += 3) {
        struct desk_rect clip = {x, y, 3, 2};
        desk_clip(&b, clip); struct desk_rect saved = b.clip;
        desk_graphics_draw(&b, &v);
        assert(!memcmp(&saved, &b.clip, sizeof saved));
    }
    assert(!memcmp(full, tiled, sizeof full));
    /* Check all backing pixels, including padding and unused rows, against
     * the expected scene independently of the tiled comparison. */
    for (unsigned y = 0; y < 20; y++) for (unsigned x = 0; x < 32; x++) {
        uint32_t expected = 0xdeadbeef;
        if (x >= 2 * scale && x < 9 * scale && y >= 2 * scale && y < 8 * scale)
            expected = 0x123456;
        if (x >= 4 * scale && x < 7 * scale && y >= 3 * scale && y < 7 * scale)
            expected = 0xabcdef;
        assert(full[y * 32 + x] == expected);
    }
}
int main(void) {
    density(1); density(2);
    struct desk_graphics v = {0}; struct desk_damage d;
    desk_damage_init(&d, 100, 100);
    assert(desk_graphics_configure(&v, (struct desk_rect){10, 20, 30, 40}, paint, NULL));
    desk_damage_add(&d, v.frame);
    assert(d.count && d.rects[0].x == 10 && d.rects[0].y == 20);
    desk_damage_init(&d, 100, 100);
    desk_damage_add(&d, desk_graphics_invalidate(&v, (struct desk_rect){-2, 3, 5, 4}));
    assert(d.count == 1 && d.rects[0].x == 10 && d.rects[0].y == 23 && d.rects[0].w == 3 && d.rects[0].h == 4);
    int32_t x = -1, y = -1;
    assert(desk_graphics_map_point(&v, 39, 59, &x, &y) && x == 29 && y == 39);
    assert(!desk_graphics_map_point(&v, 40, 59, &x, &y));
    assert(!desk_graphics_map_point(&v, 10, 20, NULL, &y));
    assert(!desk_graphics_configure(&v, (struct desk_rect){INT32_MAX, 0, 1, 1}, paint, NULL));
    assert(v.frame.x == 10);
    desk_damage_init(&d, 100, 100);
    desk_damage_add(&d, v.frame);
    assert(desk_graphics_configure(&v, (struct desk_rect){70, 70, 10, 10}, paint, NULL));
    desk_damage_add(&d, v.frame);
    assert(d.count == 2 && d.rects[0].x == 10 && d.rects[0].y == 20 &&
           d.rects[1].x == 70 && d.rects[1].y == 70);
    desk_graphics_draw(NULL, &v);
    struct desk_rect empty = desk_graphics_invalidate(NULL, (struct desk_rect){0});
    assert(empty.x == 0 && empty.y == 0 && empty.w == 0 && empty.h == 0);
    return 0;
}
