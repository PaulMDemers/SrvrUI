#include <srvros/desk_viewport.h>

int desk_viewport_configure(struct desk_viewport *v, struct desk_rect b,
                            int32_t width, int32_t height, int32_t bar) {
    if (!v || width<0 || height<0 || bar<0 || b.w<=0 || b.h<=0 ||
        (int64_t)b.x+b.w>INT32_MAX || (int64_t)b.y+b.h>INT32_MAX) return -1;

    /* A bar can make the perpendicular one necessary. */
    int vertical=height>b.h, horizontal=width>b.w;
    if (vertical && width>b.w-bar) horizontal=1;
    if (horizontal && height>b.h-bar) vertical=1;
    struct desk_rect clip=b;
    if (vertical) clip.w-=bar;
    if (horizontal) clip.h-=bar;
    if (clip.w<=0 || clip.h<=0) return -1;
    struct desk_rect x={b.x,b.y+clip.h,clip.w,horizontal?bar:0};
    struct desk_rect y={b.x+clip.w,b.y,vertical?bar:0,clip.h};
    v->bounds=b;
    v->clip=clip;
    desk_scrollbar_configure_horizontal(&v->horizontal,x,width,clip.w);
    desk_scrollbar_configure(&v->vertical,y,height,clip.h);
    return 0;
}

struct desk_rect desk_viewport_place(const struct desk_viewport *v, struct desk_rect r) {
    int64_t x=(int64_t)v->clip.x+r.x-v->horizontal.offset;
    int64_t y=(int64_t)v->clip.y+r.y-v->vertical.offset;
    if (r.w<0 || r.h<0 || x<INT32_MIN || y<INT32_MIN ||
        x+r.w>INT32_MAX || y+r.h>INT32_MAX) return (struct desk_rect){0};
    return (struct desk_rect){(int32_t)x,(int32_t)y,r.w,r.h};
}

unsigned desk_viewport_scroll(struct desk_viewport *v, int64_t dx, int64_t dy) {
    unsigned flags=desk_scrollbar_scroll(&v->horizontal,dx);
    flags|=desk_scrollbar_scroll(&v->vertical,dy);
    return flags ? DESK_WIDGET_REDRAW|DESK_UI_SCROLLED : 0;
}

static int64_t reveal_delta(int64_t start, int32_t length, int32_t extent) {
    if (start<0 || length>extent) return start;
    return start+length>extent ? start+length-extent : 0;
}

unsigned desk_viewport_reveal(struct desk_viewport *v, struct desk_rect r) {
    if (r.w<=0 || r.h<=0) return 0;
    return desk_viewport_scroll(v,
        reveal_delta((int64_t)r.x-v->clip.x,r.w,v->clip.w),
        reveal_delta((int64_t)r.y-v->clip.y,r.h,v->clip.h));
}
