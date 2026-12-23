#include <srvros/desk_vector.h>
#include <assert.h>
#include <limits.h>
#include <string.h>

#define STRIDE 70
#define HEIGHT 64
#define BG 0x5a5a5a5au
#define FG 0x123456u
#define ST 0xabcdefu
static struct desk_vector_slot slots[2048];
static struct desk_vector_scratch scratch={slots,2048};
static struct desk_vector_style fill(enum desk_fill_rule rule) {
    struct desk_vector_style s={{FG,ST,0,1},DESK_JOIN_MITER,rule}; return s;
}
static uint32_t pixel(uint32_t *p,int scale,int x,int y) { return p[1+(y*scale)*STRIDE+x*scale]; }
static const struct desk_vector_command nested[]={
    {DESK_MOVE_TO,{2,2},{0,0},{0,0}}, {DESK_LINE_TO,{28,2},{0,0},{0,0}},
    {DESK_LINE_TO,{28,28},{0,0},{0,0}}, {DESK_LINE_TO,{2,28},{0,0},{0,0}},
    {DESK_CLOSE,{0,0},{0,0},{0,0}},
    {DESK_MOVE_TO,{9,9},{0,0},{0,0}}, {DESK_LINE_TO,{21,9},{0,0},{0,0}},
    {DESK_LINE_TO,{21,21},{0,0},{0,0}}, {DESK_LINE_TO,{9,21},{0,0},{0,0}},
    {DESK_CLOSE,{0,0},{0,0},{0,0}}
};
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static void rules(void) {
    uint32_t p[2+STRIDE*HEIGHT]; struct desk_canvas c; int scale, rule;
    for(scale=1;scale<=2;scale++) for(rule=0;rule<=1;rule++) {
        memset(p,0x5a,sizeof p);
        assert(!desk_canvas_init_scaled(&c,p+1,32,32,STRIDE,scale));
        assert(!desk_vector_path(&c,nested,COUNT(nested),fill((enum desk_fill_rule)rule),scratch));
        assert(pixel(p,scale,5,5)==FG);
        assert(pixel(p,scale,15,15)==(rule==DESK_EVEN_ODD?BG:FG));
        assert(pixel(p,scale,30,30)==BG);
    }
}
static void scene(struct desk_canvas *c) {
    const struct desk_point poly[]={{1,1},{15,2},{13,14},{2,12}};
    const struct desk_point line[]={{3,25},{12,15},{19,26},{27,16}};
    const struct desk_vector_command curve[]={
        {DESK_MOVE_TO,{2,20},{0,0},{0,0}},
        {DESK_QUAD_TO,{16,20},{8,4},{0,0}},
        {DESK_CUBIC_TO,{29,20},{19,29},{25,5}},
        {DESK_LINE_TO,{29,29},{0,0},{0,0}}, {DESK_CLOSE,{0,0},{0,0},{0,0}}
    };
    struct desk_vector_style s=fill(DESK_NONZERO); int join;
    assert(!desk_polygon(c,poly,COUNT(poly),s,scratch));
    s.paint.width=2; s.paint.filled=0;
    for(join=0;join<3;join++) { s.join=(enum desk_join)join; assert(!desk_polyline(c,line,COUNT(line),s,scratch)); }
    assert(!desk_vector_path(c,curve,COUNT(curve),s,scratch));
    assert(!desk_line(c,(struct desk_point){0,31},(struct desk_point){31,0},ST,1));
}
static void intersecting(void) {
    uint32_t p[2+STRIDE*HEIGHT]; struct desk_canvas c; int rule;
    const struct desk_vector_command path[]={
        {DESK_MOVE_TO,{2,2},{0,0},{0,0}}, {DESK_LINE_TO,{18,2},{0,0},{0,0}},
        {DESK_LINE_TO,{18,18},{0,0},{0,0}}, {DESK_LINE_TO,{2,18},{0,0},{0,0}}, {DESK_CLOSE,{0,0},{0,0},{0,0}},
        {DESK_MOVE_TO,{10,10},{0,0},{0,0}}, {DESK_LINE_TO,{26,10},{0,0},{0,0}},
        {DESK_LINE_TO,{26,26},{0,0},{0,0}}, {DESK_LINE_TO,{10,26},{0,0},{0,0}}, {DESK_CLOSE,{0,0},{0,0},{0,0}}
    };
    for(rule=0;rule<=1;rule++) {
        memset(p,0x5a,sizeof p); assert(!desk_canvas_init(&c,p+1,32,32,STRIDE));
        assert(!desk_vector_path(&c,path,COUNT(path),fill((enum desk_fill_rule)rule),scratch));
        assert(pixel(p,1,5,5)==FG && pixel(p,1,23,23)==FG);
        assert(pixel(p,1,14,14)==(rule==DESK_EVEN_ODD?BG:FG));
    }
}
static void tiled(void) {
    uint32_t a[2+STRIDE*HEIGHT],b[2+STRIDE*HEIGHT]; struct desk_canvas ca,cb; int scale,x,y;
    for(scale=1;scale<=2;scale++) {
        memset(a,0x5a,sizeof a); memcpy(b,a,sizeof a);
        assert(!desk_canvas_init_scaled(&ca,a+1,32,32,STRIDE,scale));
        assert(!desk_canvas_init_scaled(&cb,b+1,32,32,STRIDE,scale));
        scene(&ca);
        for(y=0;y<32;y+=8) for(x=0;x<32;x+=8) { desk_clip(&cb,(struct desk_rect){x,y,8,8}); scene(&cb); }
        assert(!memcmp(a,b,sizeof a)); assert(ca.pixel_writes==cb.pixel_writes);
        assert(a[0]==BG && a[1+STRIDE*HEIGHT]==BG);
        for(y=0;y<32*scale;y++) for(x=32*scale;x<STRIDE;x++) assert(a[1+y*STRIDE+x]==BG);
    }
}
static void joins_and_curve_failure(void) {
    uint32_t p[2+STRIDE*HEIGHT], before[2+STRIDE*HEIGHT];
    struct desk_canvas c; int scale, join;
    const struct desk_point points[]={{10,20},{10,10},{20,10}};
    const struct desk_vector_command curve[]={
        {DESK_MOVE_TO,{2,20},{0,0},{0,0}},
        {DESK_CUBIC_TO,{28,20},{2,1},{28,1}}
    };
    struct desk_vector_scratch small={slots,2};
    for(scale=1;scale<=2;scale++) {
        for(join=0;join<3;join++) {
            struct desk_vector_style s={{0,ST,8,0},(enum desk_join)join,DESK_NONZERO};
            memset(p,0x5a,sizeof p);
            assert(!desk_canvas_init_scaled(&c,p+1,32,32,STRIDE,scale));
            assert(!desk_polyline(&c,points,COUNT(points),s,scratch));
            assert(pixel(p,scale,6,6)==(join==DESK_JOIN_MITER?ST:BG));
            assert(pixel(p,scale,7,7)==(join==DESK_JOIN_BEVEL?BG:ST));
            assert(pixel(p,scale,10,10)==ST);
        }
        memset(p,0x5a,sizeof p); memcpy(before,p,sizeof p);
        assert(!desk_canvas_init_scaled(&c,p+1,32,32,STRIDE,scale));
        assert(desk_vector_path(&c,curve,COUNT(curve),fill(DESK_NONZERO),small)==DESK_VECTOR_FULL);
        assert(!memcmp(p,before,sizeof p) && c.pixel_writes==0);
    }
}
static void failures(void) {
    uint32_t p[2+STRIDE*HEIGHT],before[2+STRIDE*HEIGHT]; struct desk_canvas c;
    struct desk_vector_scratch small={slots,1}; struct desk_vector_style s=fill(DESK_NONZERO);
    struct desk_point repeated[]={{5,5},{5,5},{5,5}};
    struct desk_point collinear[]={{2,2},{4,4},{6,6}};
    struct desk_vector_command bad[]={ {DESK_MOVE_TO,{0,0},{0,0},{0,0}}, {DESK_CLOSE,{0,0},{0,0},{0,0}}, {DESK_LINE_TO,{2,2},{0,0},{0,0}} };
    memset(p,0x5a,sizeof p); memcpy(before,p,sizeof p); assert(!desk_canvas_init(&c,p+1,32,32,STRIDE));
    assert(desk_vector_path(&c,nested,COUNT(nested),s,small)==DESK_VECTOR_FULL);
    assert(!memcmp(p,before,sizeof p) && c.pixel_writes==0);
    assert(desk_vector_path(&c,bad,COUNT(bad),s,scratch)==DESK_VECTOR_INVALID);
    assert(desk_line(&c,(struct desk_point){INT_MAX,0},(struct desk_point){0,0},ST,1)==DESK_VECTOR_INVALID);
    s.paint.width=4097; assert(desk_polygon(&c,repeated,COUNT(repeated),s,scratch)==DESK_VECTOR_INVALID);
    s=fill(DESK_NONZERO); assert(!desk_polygon(&c,repeated,COUNT(repeated),s,scratch));
    assert(!desk_polyline(&c,collinear,COUNT(collinear),s,scratch));
    assert(!desk_line(&c,(struct desk_point){4,4},(struct desk_point){4,4},ST,2));
    assert(!memcmp(p,before,sizeof p) && c.pixel_writes==0);
}
int main(void) { rules(); intersecting(); tiled(); joins_and_curve_failure(); failures(); return 0; }
