#include <srvros/desk_popup.h>
#include <assert.h>
#include <string.h>

static struct desk_menu_item items[] = {
    {.flags=DESK_MENU_HEADING,.label="File"},
    {.id=1,.label="Open"},
    {.flags=DESK_MENU_SEPARATOR},
    {.id=2,.flags=DESK_MENU_DISABLED,.label="Disabled"},
    {.id=3,.label="Close"}
};
static struct desk_menu_result key(struct desk_menu *m,unsigned usage) {
    struct srv_key_event k={.usage=usage,.flags=SRV_KEY_DOWN_EVENT};
    return desk_menu_key(m,&k);
}
enum { W=240,H=150, STRIDE=W*2+7, ROWS=H*2 };
static uint32_t full[STRIDE*ROWS+2], tiled[STRIDE*ROWS+2];
static void draw(struct desk_canvas *c,struct desk_menu *m,struct desk_popup *p,unsigned style) {
    struct desk_theme t; assert(!desk_theme_configure_style(&t,style,1,2,16));
    desk_menu_bar_draw(c,m,&t); desk_menu_popup_draw(c,m,&t); desk_popup_draw(c,p,&t);
}
static void rendering(struct desk_menu *m,struct desk_popup *p) {
    for(unsigned d=1;d<=2;d++) for(unsigned style=0;style<3;style++) {
        int stride=W*d+7, rows=H*d; size_t count=(size_t)stride*rows+2;
        for(size_t i=0;i<count;i++) full[i]=tiled[i]=0x91abcdef;
        struct desk_canvas a,b;
        assert(!desk_canvas_init_scaled(&a,full+1,W,H,stride,d));
        assert(!desk_canvas_init_scaled(&b,tiled+1,W,H,stride,d));
        draw(&a,m,p,style);
        for(int y=0;y<H;y+=7) for(int x=0;x<W;x+=11) {
            desk_clip(&b,(struct desk_rect){x,y,11,7}); draw(&b,m,p,style);
        }
        assert(!memcmp(full,tiled,count*sizeof(*full)));
        assert(full[0]==0x91abcdef && full[count-1]==0x91abcdef);
        for(int y=0;y<rows;y++) for(int x=W*d;x<stride;x++)
            assert(full[1+y*stride+x]==0x91abcdef);
    }
}
static struct desk_menu_result popup_key(struct desk_popup *p,unsigned usage) {
    struct srv_key_event k={.usage=usage,.flags=SRV_KEY_DOWN_EVENT};
    return desk_popup_key(p,&k);
}
static void popup_tests(struct desk_menu *m) {
    struct desk_popup p; struct desk_menu_item bad[4];
    desk_popup_init(&p);
    memcpy(bad,items+1,sizeof bad); bad[3].id=bad[0].id;
    assert(desk_popup_open(&p,bad,4,0,0,(struct desk_rect){0,0,W,H},&desk_font_16,1)<0);
    assert(!desk_popup_open(&p,items+1,4,20,30,(struct desk_rect){0,0,W,80},&desk_font_16,1));
    assert(p.selected==0);
    popup_key(&p,SRV_KEY_DOWN); assert(p.selected==3 && p.scroll.offset>0);
    assert(popup_key(&p,SRV_KEY_ENTER).action==3 && !desk_popup_active(&p));
    assert(!desk_popup_open(&p,items+1,4,20,30,(struct desk_rect){0,0,W,80},&desk_font_16,1));
    assert(popup_key(&p,SRV_KEY_ESCAPE).consumed && !desk_popup_active(&p));
    assert(!desk_popup_open(&p,items+1,4,20,30,(struct desk_rect){0,0,W,80},&desk_font_16,0));
    assert(desk_popup_scroll(&p,100).consumed && p.scroll.offset>0);
    assert(desk_popup_pointer(&p,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=239,.y=140,.pressed=1,.down=1}).consumed);
    assert(desk_popup_active(&p) && !p.opened);
    assert(desk_popup_pointer(&p,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=239,.y=140}).consumed);
    assert(!desk_popup_active(&p));
    assert(!desk_popup_open(&p,items+1,4,20,30,(struct desk_rect){0,0,W,80},&desk_font_16,1));
    key(m,SRV_KEY_F10); key(m,SRV_KEY_END);
    rendering(m,&p);
}
int main(void) {
    struct desk_menu m;
    struct desk_menu_item changed[5];
    desk_menu_init(&m);
    assert(desk_menu_valid(items,5));
    memcpy(changed,items,sizeof items); changed[4].id=1;
    assert(!desk_menu_valid(changed,5));
    assert(!desk_menu_configure(&m,items,5,(struct desk_rect){0,0,240,24},
        (struct desk_rect){0,0,240,90},&desk_font_16));
    assert(key(&m,SRV_KEY_F10).consumed && m.selected==1);
    key(&m,SRV_KEY_DOWN); assert(m.selected==4 && m.scroll>0);
    assert(key(&m,SRV_KEY_ENTER).action==3 && m.open<0);
    key(&m,SRV_KEY_F10); assert(key(&m,SRV_KEY_ESCAPE).consumed && m.open<0);
    key(&m,SRV_KEY_F10);
    memcpy(changed,items,sizeof items); changed[1].id=7;
    assert(!desk_menu_replace(&m,changed,5)); assert(m.open==0 && m.selected<0);
    assert(desk_menu_pointer(&m,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=239,.y=2,.pressed=1,.down=1}).consumed);
    assert(m.open<0);
    popup_tests(&m);
    return 0;
}
