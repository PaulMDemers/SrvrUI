#include <srvros/desk_vector.h>
#include <stddef.h>

/* A small, self-contained poster illustration. All coordinates are logical. */
static uint32_t rgb(int r, int g, int b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}
static void polygon(struct desk_canvas *c, const struct desk_point *points,
                    size_t count, uint32_t color) {
    struct desk_vector_slot slots[64];
    struct desk_vector_scratch scratch = {slots, 64};
    struct desk_vector_style style = {{color, 0, 0, 1}, DESK_JOIN_MITER, DESK_NONZERO};
    (void)desk_polygon(c, points, count, style, scratch);
}
#define POLY(c, color, ...) do { \
    const struct desk_point points[] = { __VA_ARGS__ }; \
    polygon((c), points, sizeof points / sizeof points[0], (color)); \
} while (0)

static void tree(struct desk_canvas *c, int x, int base, int height, uint32_t color) {
    int w = height / 4;
    desk_fill(c, (struct desk_rect){x - height / 35, base - height * 4 / 5,
                                   height / 18 + 1, height * 4 / 5}, color);
    for (int i = 0; i < 4; i++) {
        int top = base - height + i * height / 6;
        int bottom = top + height * 2 / 5;
        int half = w * (i + 3) / 6;
        POLY(c, color, {x, top}, {x - half, bottom},
             {x - half / 3, bottom - height / 18}, {x, bottom + height / 20},
             {x + half / 3, bottom - height / 18}, {x + half, bottom});
    }
}

void landscape_draw(struct desk_canvas *c) {
    if (!c) return;
    /* Amber at the horizon fades to muted rose above the peaks. */
    for (int y = 0; y < 320; y++) {
        int t = y * 256 / 320;
        desk_fill(c, (struct desk_rect){0, y, 640, 1},
                  rgb(177 + 68 * t / 256, 108 + 77 * t / 256, 112 + 39 * t / 256));
    }
    /* Nested discs make a soft halo without alpha blending. */
    const uint32_t halo[] = {0xe8aa83, 0xedb888, 0xf3c68c, 0xf8d591, 0xffe9aa};
    const int radii[] = {91, 77, 65, 54, 44};
    for (int i = 0; i < 5; i++) {
        int r = radii[i];
        (void)desk_ellipse(c, (struct desk_rect){408-r, 141-r, r*2, r*2},
                           (struct desk_paint_style){halo[i], 0, 0, 1});
    }
    /* Fine horizontal cloud wisps. */
    desk_fill(c, (struct desk_rect){40, 93, 126, 2}, 0xe6a48c);
    desk_fill(c, (struct desk_rect){69, 99, 145, 1}, 0xf0bb97);
    desk_fill(c, (struct desk_rect){469, 65, 126, 2}, 0xe7a88e);
    desk_fill(c, (struct desk_rect){508, 71, 102, 1}, 0xf2c19b);
    desk_fill(c, (struct desk_rect){274, 48, 84, 1}, 0xd99888);

    /* Distant violet peaks, then the tall blue alpine range. */
    POLY(c, 0x987e89, {0,282},{42,242},{72,257},{133,189},{165,221},{202,196},
         {258,256},{310,211},{359,258},{414,220},{465,259},{529,211},{590,254},{640,229},{640,340},{0,340});
    POLY(c, 0x536f78, {0,318},{53,264},{85,277},{153,178},{192,231},{218,210},
         {258,258},{293,237},{342,289},{388,239},{426,257},{478,192},{532,260},
         {561,243},{610,284},{640,263},{640,365},{0,365});
    POLY(c, 0x385a68, {0,318},{53,264},{85,277},{153,178},{139,243},{114,260},
         {96,293},{68,286},{36,316},{0,340});
    POLY(c, 0x73939a, {153,178},{192,231},{218,210},{258,258},{239,250},{218,239},
         {204,249},{181,226},{168,230});
    POLY(c, 0xf5ddc5, {153,178},{174,207},{165,204},{160,214},{150,208},{141,222},
         {132,224},{139,205});
    POLY(c, 0xb7c9c3, {153,178},{150,208},{141,222},{132,224},{112,258},{137,245},{145,232},{154,234},{165,204});
    POLY(c, 0xe6dbce, {218,210},{239,236},{226,232},{219,239},{209,231},{199,236});
    POLY(c, 0x375867, {388,300},{426,257},{478,192},{467,244},{446,267},{432,293});
    POLY(c, 0x89a6a5, {478,192},{532,260},{516,254},{501,238},{489,244},{476,225},{467,244});
    POLY(c, 0xf3dfca, {478,192},{498,218},{488,214},{481,222},{475,215},{468,225},{460,226});
    POLY(c, 0xb6c9c3, {478,192},{475,215},{468,225},{460,226},{446,252},{466,242},{476,225});

    /* Low foothills frame the bright water. */
    POLY(c, 0x3d7477, {0,317},{68,299},{123,315},{183,300},{240,323},{293,308},
         {353,325},{404,310},{454,324},{509,307},{574,319},{640,303},{640,373},{0,373});
    for (int y = 332; y < 512; y++) {
        int t = (y - 332) * 256 / 180;
        desk_fill(c, (struct desk_rect){0, y, 640, 1}, rgb(71 - 42*t/256, 151 - 47*t/256, 147 - 37*t/256));
    }
    /* Broken sunlit ripples widen toward the viewer. */
    for (int i = 0; i < 26; i++) {
        int y = 340 + i * 5;
        int center = 408 + ((i * 23) % 37) - 18;
        int width = 16 + (i * 19) % (28 + i * 3);
        uint32_t color = i % 3 == 0 ? 0xe2c18d : (i % 3 == 1 ? 0xa8c4a6 : 0x83b7aa);
        desk_fill(c, (struct desk_rect){center - width/2, y, width, i < 10 ? 1 : 2}, color);
        if (i % 2 == 0) desk_fill(c, (struct desk_rect){center + width/2 + 9, y, 12 + i, 1}, color);
    }
    /* Foreground shore and a few overlapping pines. */
    POLY(c, 0x153f43, {0,457},{64,444},{112,454},{162,468},{215,479},{278,493},
         {363,503},{445,492},{507,475},{572,464},{640,448},{640,512},{0,512});
    tree(c, 36, 483, 177, 0x1b4b4d);
    tree(c, 96, 482, 123, 0x245a59);
    tree(c, 596, 489, 186, 0x1d4e4d);
    tree(c, 553, 490, 115, 0x245b59);
    tree(c, 8, 512, 155, 0x123a3e);
    tree(c, 630, 512, 160, 0x123a3e);
    tree(c, 144, 511, 91, 0x153f43);
    tree(c, 507, 511, 87, 0x153f43);
}
