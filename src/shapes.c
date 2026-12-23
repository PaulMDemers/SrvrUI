#include <srvros/desk_shapes.h>
#include <stddef.h>

/* All geometry here is physical, with sample positions at pixel centers. */
static int oval(int64_t x, int64_t y, int64_t w, int64_t h) {
    int64_t dx = 2*x + 1 - w, dy = 2*y + 1 - h;
    int64_t nx, ny;
    if (w <= 0 || h <= 0 || dx < -w || dx > w || dy < -h || dy > h) return 0;
    nx = dx * 32768 / w; ny = dy * 32768 / h;
    return nx*nx + ny*ny <= (int64_t)32768*32768;
}
static int inside(int kind, int64_t x, int64_t y, int64_t w, int64_t h, const int64_t r[4]) {
    int i; int64_t cx, cy, rad;
    if (x < 0 || y < 0 || x >= w || y >= h) return 0;
    if (kind == 0) return 1;
    if (kind == 2) return oval(x,y,w,h);
    i = y < h/2 ? (x < w/2 ? 0 : 1) : (x < w/2 ? 3 : 2);
    rad = r[i];
    if (!rad) return 1;
    cx = (i == 0 || i == 3) ? 0 : w-2*rad;
    cy = (i == 0 || i == 1) ? 0 : h-2*rad;
    if (x >= cx && x < cx+2*rad && y >= cy && y < cy+2*rad) {
        int corner_x = (i == 0 || i == 3) ? x < rad : x >= w-rad;
        int corner_y = (i == 0 || i == 1) ? y < rad : y >= h-rad;
        if (corner_x && corner_y) return oval(x-cx,y-cy,2*rad,2*rad);
    }
    return 1;
}
static int draw(struct desk_canvas *c, struct desk_rect rect, struct desk_radii radii,
                struct desk_paint_style style, int kind) {
    int64_t r[4], inner[4], w, h, sw, ox, oy, limit;
    int32_t vals[4] = {radii.top_left,radii.top_right,radii.bottom_right,radii.bottom_left};
    struct desk_rect area; int s, i, x, y;
    if (!c || !c->pixels || (c->scale != 0 && c->scale != 1 && c->scale != 2) ||
        c->width <= 0 || c->height <= 0 || style.width < 0) return -1;
    s = c->scale == 2 ? 2 : 1;
    if (c->width > 8192/s || c->height > 8192/s || c->stride < c->width*s || c->stride > 8192) return -1;
    for (i=0;i<4;i++) if (vals[i] < 0) return -1;
    if (rect.w <= 0 || rect.h <= 0 || (!style.filled && !style.width)) return 0;
    w=(int64_t)rect.w*s; h=(int64_t)rect.h*s; sw=(int64_t)style.width*s;
    ox=(int64_t)rect.x*s; oy=(int64_t)rect.y*s;
    limit=(w<h?w:h)/2;
    for (i=0;i<4;i++) { r[i]=(int64_t)vals[i]*s; if (r[i]>limit) r[i]=limit; inner[i]=r[i]>sw?r[i]-sw:0; }
    area=desk_intersect(desk_intersect(rect,c->clip),(struct desk_rect){0,0,c->width,c->height});
    for (y=area.y*s;y<(area.y+area.h)*s;y++) for (x=area.x*s;x<(area.x+area.w)*s;x++) {
        int64_t px=(int64_t)x-ox, py=(int64_t)y-oy;
        int in, border;
        in=inside(kind,px,py,w,h,r); if (!in) continue;
        border=sw && !inside(kind,px-sw,py-sw,w-2*sw,h-2*sw,inner);
        if (border || style.filled) {
            c->pixels[(size_t)y*(size_t)c->stride+(size_t)x]=(border?style.stroke:style.fill)&0xffffff;
            c->pixel_writes++;
        }
    }
    return 0;
}
int desk_rectangle(struct desk_canvas *c, struct desk_rect r, struct desk_paint_style s) { return draw(c,r,(struct desk_radii){0},s,0); }
int desk_round_rectangle(struct desk_canvas *c, struct desk_rect r, struct desk_radii radii, struct desk_paint_style s) { return draw(c,r,radii,s,1); }
int desk_ellipse(struct desk_canvas *c, struct desk_rect r, struct desk_paint_style s) { return draw(c,r,(struct desk_radii){0},s,2); }
