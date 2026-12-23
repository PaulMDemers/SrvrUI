#include <srvros/desk_grid.h>

static int tracks(const struct desk_grid_track *t, size_t n, int32_t *sizes) {
    if (!n || n>DESK_GRID_MAX_TRACKS || !t) return 0;
    for (size_t i=0;i<n;i++) {
        if (t[i].kind<DESK_GRID_FIXED || t[i].kind>DESK_GRID_WEIGHT || t[i].value<0 ||
            (t[i].kind==DESK_GRID_WEIGHT && !t[i].value)) return 0;
        sizes[i]=t[i].kind==DESK_GRID_FIXED ? t[i].value : 0;
    }
    return 1;
}
static int64_t extent(const int32_t *s, size_t start, size_t n, int32_t gap) {
    int64_t v=(int64_t)(n-1)*gap;
    for (size_t i=start;i<start+n;i++) v+=s[i];
    return v;
}
static int grow(const struct desk_grid_track *t, int32_t *s, size_t start, size_t n, int32_t gap, int32_t need) {
    int64_t deficit=(int64_t)need-extent(s,start,n,gap);
    if (deficit<=0) return 1;
    size_t eligible=0;
    for (size_t i=start;i<start+n;i++) if (t[i].kind==DESK_GRID_AUTO) eligible++;
    enum desk_grid_track_kind kind=DESK_GRID_AUTO;
    if (!eligible) { kind=DESK_GRID_WEIGHT; for (size_t i=start;i<start+n;i++) if (t[i].kind==kind) eligible++; }
    if (!eligible) return 1;
    int64_t prev=0; size_t seen=0;
    for (size_t i=start;i<start+n;i++) if (t[i].kind==kind) {
        int64_t next=deficit*(++seen)/eligible;
        if ((int64_t)s[i]+next-prev>INT32_MAX) return 0;
        s[i]+=(int32_t)(next-prev); prev=next;
    }
    return 1;
}
static int distribute(const struct desk_grid_track *t, int32_t *s, size_t n, int32_t gap, int32_t available) {
    int64_t used=extent(s,0,n,gap), weight=0, prefix=0, prev=0;
    if (used>INT32_MAX) return 0;
    for (size_t i=0;i<n;i++) if (t[i].kind==DESK_GRID_WEIGHT) weight+=t[i].value;
    if (weight>UINT32_MAX) return 0;
    int64_t extra=available>used ? available-used : 0;
    for (size_t i=0;i<n;i++) if (t[i].kind==DESK_GRID_WEIGHT) {
        prefix+=t[i].value;
        int64_t next=extra*prefix/weight;
        s[i]+=(int32_t)(next-prev); prev=next;
    }
    return 1;
}
int desk_grid_layout(struct desk_rect b, const struct desk_grid_track *c, size_t nc,
                     const struct desk_grid_track *r, size_t nr, int32_t cg, int32_t rg,
                     const struct desk_grid_item *items, size_t count, struct desk_rect *frames,
                     size_t capacity, int32_t *used_height) {
    int32_t cs[DESK_GRID_MAX_TRACKS], rs[DESK_GRID_MAX_TRACKS];
    if (b.w<0 || b.h<0 || (int64_t)b.x+b.w>INT32_MAX || (int64_t)b.y+b.h>INT32_MAX ||
        cg<0 || rg<0 || count>capacity || (count && (!items || !frames)) || !used_height ||
        !tracks(c,nc,cs) || !tracks(r,nr,rs)) return DESK_LAYOUT_INVALID;
    for (size_t i=0;i<count;i++) {
        const struct desk_grid_item *it=&items[i];
        if (!it->column_span || !it->row_span || it->column>=nc || it->row>=nr ||
            it->column_span>nc-it->column || it->row_span>nr-it->row ||
            it->preferred_width<0 || it->preferred_height<0 || (it->text && (!it->font || it->max_lines<=0))) return DESK_LAYOUT_INVALID;
    }
    for (size_t span=1;span<=nc;span++)
        for (size_t i=0;i<count;i++) if (items[i].column_span==span)
            if (!grow(c,cs,items[i].column,span,cg,items[i].preferred_width)) return DESK_LAYOUT_INVALID;
    if (!distribute(c,cs,nc,cg,b.w)) return DESK_LAYOUT_INVALID;
    if (extent(cs,0,nc,cg)>b.w) return DESK_LAYOUT_NO_SPACE;
    for (size_t span=1;span<=nr;span++) for (size_t i=0;i<count;i++) {
        const struct desk_grid_item *it=&items[i];
        if (it->row_span!=span) continue;
        int32_t width=(int32_t)extent(cs,it->column,it->column_span,cg);
        int32_t h=it->text ? desk_text_block_height(it->font,it->text,width,it->max_lines) : it->preferred_height;
        if (h<it->preferred_height) h=it->preferred_height;
        if (h<0 || !grow(r,rs,it->row,it->row_span,rg,h)) return DESK_LAYOUT_INVALID;
    }
    if (!distribute(r,rs,nr,rg,b.h)) return DESK_LAYOUT_INVALID;
    int64_t height=extent(rs,0,nr,rg);
    if (height>INT32_MAX || (int64_t)b.y+height>INT32_MAX) return DESK_LAYOUT_INVALID;
    for (size_t i=0;i<count;i++) {
        const struct desk_grid_item *it=&items[i];
        int64_t x=b.x,y=b.y;
        for (size_t j=0;j<it->column;j++) x+=(int64_t)cs[j]+cg;
        for (size_t j=0;j<it->row;j++) y+=(int64_t)rs[j]+rg;
        frames[i]=(struct desk_rect){(int32_t)x,(int32_t)y,
            (int32_t)extent(cs,it->column,it->column_span,cg),
            (int32_t)extent(rs,it->row,it->row_span,rg)};
    }
    *used_height=(int32_t)height;
    return DESK_LAYOUT_OK;
}
