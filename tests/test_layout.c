#include <srvros/desk_layout.h>
#include <assert.h>
#include <string.h>

static void expect(struct desk_rect r, int x, int y, int w, int h) {
    assert(r.x==x && r.y==y && r.w==w && r.h==h);
}

static void stacks(void) {
    struct desk_rect out[4];
    struct desk_stack row={DESK_HORIZONTAL,2,3};
    struct desk_layout_item items[]={
        {.minimum=10,.cross_preferred=8,.align=DESK_CENTER},
        {.collapsed=1,.minimum=1000},
        {.minimum=5,.preferred=15,.weight=1,.align=DESK_END,.cross_minimum=6},
        {.minimum=5,.preferred=25,.weight=2,.align=DESK_START,.cross_preferred=50}
    };
    /* 40 pixels remain after padding, gaps and minima. Preferences use
     * 30, then the 10 extra pixels split 3:7. */
    assert(!desk_stack_layout((struct desk_rect){-3,1,70,23},row,items,4,out,4));
    expect(out[0],-1,8,10,8);
    expect(out[1],0,0,0,0);
    expect(out[2],12,16,18,6);
    expect(out[3],33,3,32,19);

    /* Only 11 pixels are available toward the requested increases of 10:20. */
    assert(!desk_stack_layout((struct desk_rect){0,0,41,14},row,items,4,out,4));
    expect(out[2],15,6,8,6);
    expect(out[3],26,2,13,10);

    struct desk_layout_item halves[]={{.weight=1},{.weight=1}};
    struct desk_stack column={DESK_VERTICAL,0,1};
    struct desk_rect nested[2];
    assert(!desk_stack_layout(out[3],column,halves,2,nested,2));
    expect(nested[0],26,2,13,4);
    expect(nested[1],26,7,13,5);
    row=(struct desk_stack){0};
    assert(!desk_stack_layout((struct desk_rect){0},row,NULL,0,NULL,0));
    assert(!desk_stack_layout((struct desk_rect){0},row,halves,2,out,2));
    expect(out[0],0,0,0,0);
    expect(out[1],0,0,0,0);
    assert(!desk_stack_layout((struct desk_rect){0,0,INT32_MAX,10},row,
        (struct desk_layout_item[]){{.weight=INT32_MAX},{.weight=INT32_MAX}},2,out,2));
    expect(out[1],INT32_MAX/2,0,INT32_MAX/2+1,10);

    /* A column with no fill weights leaves unused space after its children. */
    struct desk_layout_item fixed[]={
        {.minimum=13,.cross_preferred=9,.align=DESK_END},
        {.minimum=10,.collapsed=1}
    };
    assert(!desk_stack_layout((struct desk_rect){1,-2,19,24},column,fixed,2,out,2));
    expect(out[0],11,-2,9,13);
    expect(out[1],0,0,0,0);
}

static void reject(void) {
    struct desk_rect r={0,0,40,20}, out[3], before[3];
    memset(out,0x5a,sizeof(out));
    memcpy(before,out,sizeof(out));
    struct desk_stack row={DESK_HORIZONTAL,1,2};
    struct desk_layout_item items[3]={{.minimum=10},{.collapsed=1},{.minimum=27}};
    assert(desk_stack_layout(r,row,items,3,out,3)==DESK_LAYOUT_NO_SPACE);
    items[2]=(struct desk_layout_item){.cross_minimum=19};
    assert(desk_stack_layout(r,row,items,3,out,3)==DESK_LAYOUT_NO_SPACE);
    items[2]=(struct desk_layout_item){.weight=-1};
    assert(desk_stack_layout(r,row,items,3,out,3)==DESK_LAYOUT_INVALID);
    items[2]=(struct desk_layout_item){0};
    assert(desk_stack_layout(r,row,items,3,out,2)==DESK_LAYOUT_INVALID);
    assert(desk_stack_layout(r,row,NULL,3,out,3)==DESK_LAYOUT_INVALID);
    assert(desk_stack_layout(r,row,items,3,NULL,3)==DESK_LAYOUT_INVALID);
    assert(desk_stack_layout((struct desk_rect){INT32_MAX,0,1,1},row,items,3,out,3)==DESK_LAYOUT_INVALID);
    items[2].align=(enum desk_align)99;
    assert(desk_stack_layout(r,row,items,3,out,3)==DESK_LAYOUT_INVALID);
    items[2].align=DESK_STRETCH;
    row.padding=INT32_MAX;
    assert(desk_stack_layout(r,row,items,3,out,3)==DESK_LAYOUT_NO_SPACE);
    row.padding=0;
    for (int i=0;i<3;i++) items[i]=(struct desk_layout_item){.weight=INT32_MAX};
    assert(desk_stack_layout(r,row,items,3,out,3)==DESK_LAYOUT_INVALID);
    assert(!memcmp(out,before,sizeof(out)));
}

enum { W=140,H=80,STRIDE=2*W+5,WORDS=STRIDE*2*H+2 };
static uint32_t full[WORDS], tiled[WORDS];

static void scene(struct desk_canvas *c, const struct desk_theme *theme) {
    struct desk_rect old=c->clip;
    struct desk_panel a,b;
    assert(!desk_panel_configure(&a,(struct desk_rect){3,2,83,70},theme->body->line_height,2,1));
    assert(!desk_panel_configure(&b,(struct desk_rect){91,5,45,55},20,0,0));
    expect(a.caption,6,5,77,theme->body->line_height);
    expect(b.content,91,25,45,35);
    assert(desk_panel_configure(&b,a.frame,INT32_MAX,1,1)==DESK_LAYOUT_NO_SPACE);
    assert(desk_panel_configure(&b,a.frame,0,INT32_MAX,1)==DESK_LAYOUT_NO_SPACE);
    assert(desk_panel_configure(&b,a.frame,-1,0,1)==DESK_LAYOUT_INVALID);
    expect(b.content,91,25,45,35);
    desk_panel_draw(c,&a,"Long panel heading",theme);
    desk_panel_draw(c,&b,"List",theme);
    expect(c->clip,old.x,old.y,old.w,old.h);
    struct desk_rect saved=desk_panel_clip(c,&a);
    struct desk_rect visible=desk_intersect(old,a.content);
    expect(c->clip,visible.x,visible.y,visible.w,visible.h);
    desk_fill(c,a.frame,0x123456);
    desk_clip(c,saved);
    saved=desk_panel_clip(c,&b);
    desk_fill(c,b.frame,0x654321);
    desk_clip(c,saved);
    expect(c->clip,old.x,old.y,old.w,old.h);
}

static void panels(unsigned scale, unsigned style) {
    struct desk_theme theme;
    assert(!desk_theme_configure_style(&theme,style,0,1,16));
    memset(full,0xa5,sizeof(full));
    memset(tiled,0xa5,sizeof(tiled));
    struct desk_canvas c;
    assert(!desk_canvas_init_scaled(&c,full+1,W,H,STRIDE,scale));
    scene(&c,&theme);
    assert(full[1+scale*(40*STRIDE+12)]==0x123456);
    assert(full[1+scale*(40*STRIDE+97)]==0x654321);
    assert(full[1+scale*(40*STRIDE+3)]!=0x123456);
    assert(full[1+scale*(40*STRIDE+3)]!=0xa5a5a5a5u);
    assert(!desk_canvas_init_scaled(&c,tiled+1,W,H,STRIDE,scale));
    for (int y=0;y<H;y+=13) for (int x=0;x<W;x+=17) {
        desk_clip(&c,(struct desk_rect){x,y,17,13});
        scene(&c,&theme);
    }
    assert(!memcmp(full,tiled,sizeof(full)));
    assert(full[0]==0xa5a5a5a5u && full[1+H*scale*STRIDE]==0xa5a5a5a5u);
    for (unsigned y=0;y<H*scale;y++)
        for (unsigned x=W*scale;x<STRIDE;x++)
            assert(full[1+y*STRIDE+x]==0xa5a5a5a5u);
}

int main(void) {
    stacks();
    reject();
    for (unsigned style=0;style<3;style++)
        for (unsigned scale=1;scale<=2;scale++) panels(scale,style);
    return 0;
}
