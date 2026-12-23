#include <srvros/desk_layout.h>

static int valid_bounds(struct desk_rect r) {
    return r.w>=0 && r.h>=0 && (int64_t)r.x+r.w<=INT32_MAX && (int64_t)r.y+r.h<=INT32_MAX;
}

static int32_t increase(const struct desk_layout_item *item) {
    return item->preferred>item->minimum ? item->preferred-item->minimum : 0;
}

/* Cumulative shares avoid losing pixels to independent rounding. Both totals
 * fit uint32_t and space fits int32_t, so the product fits int64_t. */
static int32_t share(int32_t space, int64_t prefix, int64_t total) {
    return total ? (int32_t)(space*prefix/total) : 0;
}

int desk_stack_layout(struct desk_rect bounds, struct desk_stack stack,
                      const struct desk_layout_item *items, size_t count,
                      struct desk_rect *frames, size_t capacity) {
    if (!valid_bounds(bounds) || (stack.axis!=DESK_HORIZONTAL && stack.axis!=DESK_VERTICAL) ||
        stack.padding<0 || stack.gap<0 || count>capacity || (count && (!items || !frames)))
        return DESK_LAYOUT_INVALID;

    int vertical=stack.axis==DESK_VERTICAL;
    int32_t remaining=vertical ? bounds.h : bounds.w;
    int32_t cross=vertical ? bounds.w : bounds.h;
    if (stack.padding>remaining/2 || stack.padding>cross/2) return DESK_LAYOUT_NO_SPACE;
    remaining-=2*stack.padding;
    cross-=2*stack.padding;

    /* Validate and reserve all minima before touching caller output. */
    int64_t wanted=0, weights=0;
    int seen=0;
    for (size_t i=0;i<count;i++) {
        const struct desk_layout_item *item=&items[i];
        if (item->collapsed) continue;
        if (item->minimum<0 || item->preferred<0 || item->weight<0 ||
            item->cross_minimum<0 || item->cross_preferred<0 ||
            item->align<DESK_STRETCH || item->align>DESK_END)
            return DESK_LAYOUT_INVALID;
        int64_t cost=(int64_t)item->minimum+(seen ? stack.gap : 0);
        if (cost>remaining || item->cross_minimum>cross) return DESK_LAYOUT_NO_SPACE;
        remaining-=(int32_t)cost;
        wanted+=increase(item);
        weights+=item->weight;
        if (wanted>UINT32_MAX || weights>UINT32_MAX) return DESK_LAYOUT_INVALID;
        seen=1;
    }

    int32_t preferred=remaining<wanted ? remaining : (int32_t)wanted;
    int32_t along=(vertical ? bounds.y : bounds.x)+stack.padding;
    int32_t across=(vertical ? bounds.x : bounds.y)+stack.padding;
    int64_t need=0, weight=0;
    int32_t used=0;
    seen=0;
    for (size_t i=0;i<count;i++) {
        const struct desk_layout_item *item=&items[i];
        if (item->collapsed) {
            frames[i]=(struct desk_rect){0};
            continue;
        }
        if (seen) along+=stack.gap;
        seen=1;
        need+=increase(item);
        weight+=item->weight;
        int32_t cumulative=share(preferred,need,wanted)+share(remaining-preferred,weight,weights);
        int32_t length=item->minimum+(cumulative-used);
        used=cumulative;

        int32_t width=item->cross_preferred;
        if (width<item->cross_minimum) width=item->cross_minimum;
        if (item->align==DESK_STRETCH || width>cross) width=cross;
        int32_t offset=0;
        if (item->align==DESK_CENTER) offset=(cross-width)/2;
        if (item->align==DESK_END) offset=cross-width;
        frames[i]=vertical ? (struct desk_rect){across+offset,along,width,length}
                           : (struct desk_rect){along,across+offset,length,width};
        along+=length;
    }
    return DESK_LAYOUT_OK;
}

int desk_panel_configure(struct desk_panel *panel, struct desk_rect frame,
                         int32_t caption_height, int32_t inset, int bordered) {
    if (!panel || !valid_bounds(frame) || caption_height<0 || inset<0)
        return DESK_LAYOUT_INVALID;
    int64_t edge=(int64_t)inset+(bordered!=0);
    if (2*edge>frame.w || 2*edge+caption_height>frame.h) return DESK_LAYOUT_NO_SPACE;
    int32_t margin=(int32_t)edge;
    struct desk_rect caption={frame.x+margin,frame.y+margin,frame.w-2*margin,caption_height};
    struct desk_rect content={caption.x,caption.y+caption.h,caption.w,frame.h-2*margin-caption.h};
    *panel=(struct desk_panel){frame,caption,content,bordered!=0};
    return DESK_LAYOUT_OK;
}

void desk_panel_draw(struct desk_canvas *canvas, const struct desk_panel *panel,
                     const char *title, const struct desk_theme *theme) {
    if (panel->bordered) desk_theme_panel(canvas,panel->frame,theme,0,0);
    if (title) desk_label_ellipsis(canvas,panel->caption,theme->body,title,theme->text);
}

struct desk_rect desk_panel_clip(struct desk_canvas *canvas, const struct desk_panel *panel) {
    struct desk_rect previous=canvas->clip;
    desk_clip(canvas,desk_intersect(previous,panel->content));
    return previous;
}
