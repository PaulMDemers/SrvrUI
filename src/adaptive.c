#include <srvros/desk_adaptive.h>

static int valid(struct desk_rect r) {
    return r.w>=0 && r.h>=0 && (int64_t)r.x+r.w<=INT32_MAX && (int64_t)r.y+r.h<=INT32_MAX;
}
int desk_two_pane_layout(struct desk_rect b, int32_t breakpoint, int32_t hg, int32_t vg, struct desk_rect f[2]) {
    if (breakpoint<0 || hg<0 || vg<0 || !f) return DESK_LAYOUT_INVALID;
    int horizontal=b.w>=breakpoint;
    struct desk_stack s={horizontal?DESK_HORIZONTAL:DESK_VERTICAL,0,horizontal?hg:vg};
    struct desk_layout_item items[2]={{0,0,1,0,0,DESK_STRETCH,0},{0,0,1,0,0,DESK_STRETCH,0}};
    return desk_stack_layout(b,s,items,2,f,2);
}
static int rows(struct desk_rect b,int32_t gap,int32_t rg,int32_t rh,enum desk_align align,
                const struct desk_action_item *it,size_t n,struct desk_rect *out,int write) {
    size_t first=0; int64_t y=b.y;
    while (first<n) {
        size_t end=first; int64_t minimum=0, preferred=0, weights=0;
        while (end<n) {
            int64_t cost=(int64_t)it[end].minimum+(end>first?gap:0);
            if (minimum+cost>b.w) break;
            minimum+=cost; preferred+=(int64_t)it[end].preferred+(end>first?gap:0);
            weights+=it[end].grow;
            if (preferred>UINT32_MAX || weights>UINT32_MAX) return DESK_LAYOUT_INVALID;
            end++;
        }
        if (end==first || y+rh>(int64_t)b.y+b.h) return DESK_LAYOUT_NO_SPACE;
        int64_t avail=b.w-minimum, want=preferred-minimum;
        int64_t add=avail<want?avail:want, extra=avail-add;
        int equal=(align==DESK_STRETCH && !weights);
        int64_t occupied=minimum+add+((weights || equal)?extra:0), x=b.x;
        if (align==DESK_CENTER) x+=(b.w-occupied)/2;
        if (align==DESK_END) x+=b.w-occupied;
        int64_t p=0,g=0,used=0;
        for (size_t i=first;i<end;i++) {
            if (i>first) x+=gap;
            p+=it[i].preferred-it[i].minimum; g+=it[i].grow;
            int64_t cumulative=(want?add*p/want:0)+(weights?extra*g/weights:(equal?extra*(int64_t)(i-first+1)/(int64_t)(end-first):0));
            int32_t width=(int32_t)(it[i].minimum+cumulative-used); used=cumulative;
            if (write) out[i]=(struct desk_rect){(int32_t)x,(int32_t)y,width,rh};
            x+=width;
        }
        first=end; y+=(int64_t)rh+(first<n?rg:0);
    }
    return DESK_LAYOUT_OK;
}
int desk_action_rows(struct desk_rect b,int32_t gap,int32_t rg,int32_t rh,enum desk_align align,
                     const struct desk_action_item *it,size_t n,struct desk_rect *out,size_t cap) {
    if (!valid(b)||gap<0||rg<0||rh<0||align<DESK_STRETCH||align>DESK_END||n>UINT32_MAX||n>cap||(n&&(!it||!out))) return DESK_LAYOUT_INVALID;
    for (size_t i=0;i<n;i++) if (it[i].minimum<0||it[i].preferred<it[i].minimum||it[i].grow<0) return DESK_LAYOUT_INVALID;
    int result=rows(b,gap,rg,rh,align,it,n,out,0);
    if (result==DESK_LAYOUT_OK) rows(b,gap,rg,rh,align,it,n,out,1);
    return result;
}
static int64_t value(struct desk_overlay_value v,int32_t size) {
    return v.denominator ? (int64_t)v.numerator*size/v.denominator : v.numerator;
}
int desk_overlay_layout(struct desk_rect b,struct desk_overlay_value x,struct desk_overlay_value y,
                        struct desk_overlay_value w,struct desk_overlay_value h,struct desk_rect *out) {
    if (!out||!valid(b)||x.denominator<0||y.denominator<0||w.denominator<0||h.denominator<0||w.numerator<0||h.numerator<0) return DESK_LAYOUT_INVALID;
    int64_t xx=(int64_t)b.x+value(x,b.w), yy=(int64_t)b.y+value(y,b.h);
    int64_t ww=value(w,b.w), hh=value(h,b.h);
    if (xx<INT32_MIN||yy<INT32_MIN||xx>INT32_MAX||yy>INT32_MAX||ww<0||hh<0||ww>INT32_MAX||hh>INT32_MAX||xx+ww>INT32_MAX||yy+hh>INT32_MAX) return DESK_LAYOUT_INVALID;
    *out=(struct desk_rect){(int32_t)xx,(int32_t)yy,(int32_t)ww,(int32_t)hh};
    return DESK_LAYOUT_OK;
}
