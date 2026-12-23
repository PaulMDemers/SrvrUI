#include <srvros/desk_content.h>
#include <assert.h>
#include <string.h>
enum { W=103,H=83,STRIDE=W*2+7,ROWS=H*2 };
static uint32_t full[STRIDE*ROWS+2],tiled[STRIDE*ROWS+2];
static const uint32_t pixels[]={0xffff0000,0x8000ff00,0xdeadbeef,0xff0000ff,0x00000000,0xdeadbeef};
static void scene(struct desk_canvas *c,const struct desk_theme *t) {
    struct desk_image_button b={0};
    desk_image_button_configure(&b,(struct desk_rect){-2,3,35,30},1);
    assert(!desk_image_button_set(&b,pixels,2,2,3));
    desk_image_button_draw(c,&b,t);
    const struct desk_text_run runs[]={{"A long ",&desk_font_16,0x113355},{"mixed text\nnext",&desk_font_20,0xcc3311}};
    assert(desk_runs_height(runs,2,50)>desk_font_20.line_height);
    desk_runs_draw(c,(struct desk_rect){38,2,50,79},runs,2);
}
static void run_cases(void) {
    const struct desk_text_run runs[] = {
        {"A", &desk_font_16, 0xff0000},
        {"ignored", NULL, 0},
        {"B", &desk_font_20, 0x0000ff},
        {"\nC", &desk_font_16, 0x00ff00}
    };
    int width = desk_text_width(&desk_font_16, "A") + desk_text_width(&desk_font_20, "B");
    assert(desk_runs_height(runs, 4, width) == desk_font_20.line_height + desk_font_16.line_height);
    assert(desk_runs_height(runs, 4, width - 1) == desk_font_20.line_height + 2 * desk_font_16.line_height);
    uint32_t actual[100 * 80] = {0}, expected[100 * 80] = {0};
    struct desk_canvas a, e;
    assert(!desk_canvas_init(&a, actual, 100, 80, 100));
    assert(!desk_canvas_init(&e, expected, 100, 80, 100));
    desk_runs_draw(&a, (struct desk_rect){0, 0, 100, 80}, runs, 4);
    desk_text(&e, &desk_font_16, 0, 0, "A", 0xff0000);
    desk_text(&e, &desk_font_20, desk_text_width(&desk_font_16, "A"), 0, "B", 0x0000ff);
    desk_text(&e, &desk_font_16, 0, desk_font_20.line_height, "C", 0x00ff00);
    assert(!memcmp(actual, expected, sizeof(actual)));
}
int main(void) {
    run_cases();
    struct desk_image_button b={0};
    assert(!desk_image_button_set(&b,pixels,2,2,3));
    assert(desk_image_button_set(&b,pixels,2,2,1)==-1 && b.pixels==pixels && b.stride==3);
    for(unsigned scale=1;scale<=2;scale++) for(unsigned style=0;style<3;style++) {
        int stride=W*scale+7,rows=H*scale;size_t count=(size_t)stride*rows+2;
        for(size_t i=0;i<count;i++) full[i]=tiled[i]=0x91abcdef;
        struct desk_canvas a,b;struct desk_theme theme;
        assert(!desk_theme_configure_style(&theme,style,1,2,16));
        assert(!desk_canvas_init_scaled(&a,full+1,W,H,stride,scale));
        assert(!desk_canvas_init_scaled(&b,tiled+1,W,H,stride,scale));
        scene(&a,&theme);
        for(int y=0;y<H;y+=7) for(int x=0;x<W;x+=11) { desk_clip(&b,(struct desk_rect){x,y,11,7});scene(&b,&theme); }
        assert(!memcmp(full,tiled,count*sizeof(*full)));
        for(int y=0;y<rows;y++) for(int x=W*(int)scale;x<stride;x++) assert(full[1+y*stride+x]==0x91abcdef);
    }
    return 0;
}
