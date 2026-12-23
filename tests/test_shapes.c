#include <srvros/desk_shapes.h>
#include <assert.h>
#include <limits.h>
#include <string.h>

static void scene(struct desk_canvas *c) {
    struct desk_paint_style p={0x123456,0xabcdef,2,1};
    assert(!desk_rectangle(c,(struct desk_rect){-2,1,9,7},p));
    assert(!desk_round_rectangle(c,(struct desk_rect){3,2,12,11},(struct desk_radii){1,4,3,2},p));
    assert(!desk_ellipse(c,(struct desk_rect){9,-3,11,15},p));
}
static void expected_pixels(int scale) {
    uint32_t p[42*32]; struct desk_canvas c;
    struct desk_paint_style style={0x123456,0xabcdef,2,1};
#define PIX(x,y) p[(y)*scale*42+(x)*scale]
    memset(p,0x5a,sizeof p);
    assert(!desk_canvas_init_scaled(&c,p,20,16,42,scale));
    assert(!desk_round_rectangle(&c,(struct desk_rect){2,2,14,12},
        (struct desk_radii){0,5,2,4},style));
    assert(PIX(2,2)==0xabcdef); /* square top-left corner */
    assert(PIX(15,2)==0x5a5a5a5a); /* large top-right radius */
    assert(PIX(8,2)==0xabcdef);
    assert(PIX(8,7)==0x123456);
    assert(PIX(0,0)==0x5a5a5a5a);
    memset(p,0x5a,sizeof p); c.pixel_writes=0;
    assert(!desk_ellipse(&c,(struct desk_rect){2,2,14,12},style));
    assert(PIX(2,2)==0x5a5a5a5a);
    assert(PIX(8,2)==0xabcdef);
    assert(PIX(8,7)==0x123456);
    assert(PIX(0,0)==0x5a5a5a5a);
#undef PIX
}
int main(void) {
    uint32_t a[2+42*32], b[2+42*32]; struct desk_canvas ca,cb; int scale,x,y;
    for (scale=1;scale<=2;scale++) {
        expected_pixels(scale);
        memset(a,0x5a,sizeof a); memcpy(b,a,sizeof a);
        assert(!desk_canvas_init_scaled(&ca,a+1,20,16,42,scale));
        assert(!desk_canvas_init_scaled(&cb,b+1,20,16,42,scale));
        scene(&ca);
        for(y=0;y<16;y+=4) for(x=0;x<20;x+=5) {
            desk_clip(&cb,(struct desk_rect){x,y,5,4}); scene(&cb);
        }
        assert(!memcmp(a,b,sizeof a)); assert(ca.pixel_writes==cb.pixel_writes);
        assert(a[0]==0x5a5a5a5a && a[1+42*32]==0x5a5a5a5a);
        for(y=0;y<16*scale;y++) for(x=20*scale;x<42;x++) assert(a[1+y*42+x]==0x5a5a5a5a);
        assert(desk_rectangle(NULL,(struct desk_rect){0,0,1,1},(struct desk_paint_style){0})<0);
        assert(desk_ellipse(&ca,(struct desk_rect){0,0,1,1},(struct desk_paint_style){0,0,-1,1})<0);
        assert(desk_round_rectangle(&ca,(struct desk_rect){0,0,1,1},(struct desk_radii){-1,0,0,0},(struct desk_paint_style){0})<0);
        desk_clip(&ca,(struct desk_rect){0,0,20,16});
        assert(!desk_ellipse(&ca,(struct desk_rect){INT_MIN,INT_MIN,INT_MAX,INT_MAX},(struct desk_paint_style){1,2,INT_MAX,1}));
        assert(!desk_rectangle(&ca,(struct desk_rect){0,0,0,5},(struct desk_paint_style){1,2,1,1}));
    }
    return 0;
}
