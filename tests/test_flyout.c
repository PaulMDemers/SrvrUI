#include <srvros/desk_flyout.h>
#include <assert.h>
#include <string.h>
static const struct desk_menu_item root[]={{.id=1,.label="Parent"},{.id=9,.label="Other"}};
static const struct desk_menu_item one[]={{.id=2,.label="Nested"},{.id=8,.flags=DESK_MENU_DISABLED,.label="Disabled"}};
static const struct desk_menu_item two[]={{.id=3,.label="Deep"}};
static const struct desk_menu_item three[]={{.id=4,.label="Leaf"}};
static const struct desk_flyout_submenu subs[]={{1,one,2},{2,two,1},{3,three,1}};
static struct desk_menu_result key(struct desk_flyout *f,unsigned usage) {
    struct srv_key_event k={.usage=usage,.flags=SRV_KEY_DOWN_EVENT};return desk_flyout_key(f,&k);
}
enum { W=420,H=140,STRIDE=W*2+7 };
static uint32_t full[STRIDE*H*2+2], tiled[STRIDE*H*2+2];
static void render_checks(struct desk_flyout *f) {
    for(unsigned scale=1;scale<=2;scale++) for(unsigned style=0;style<3;style++) {
        struct desk_theme theme;struct desk_canvas a,b;
        int stride=W*scale+7, rows=H*scale;
        size_t size=(size_t)stride*rows+2;
        for(size_t i=0;i<size;i++) full[i]=tiled[i]=0x12345678;
        assert(!desk_theme_configure_style(&theme,style,1,2,16));
        assert(!desk_canvas_init_scaled(&a,full+1,W,H,stride,scale));
        assert(!desk_canvas_init_scaled(&b,tiled+1,W,H,stride,scale));
        desk_flyout_draw(&a,f,&theme);
        for(int y=0;y<H;y+=9) for(int x=0;x<W;x+=13) {
            desk_clip(&b,(struct desk_rect){x,y,13,9});
            struct desk_rect before=b.clip;desk_flyout_draw(&b,f,&theme);
            assert(!memcmp(&before,&b.clip,sizeof(before)));
        }
        assert(!memcmp(full,tiled,size*sizeof(*full)));
        assert(full[0]==0x12345678 && full[size-1]==0x12345678);
        for(int y=0;y<rows;y++) for(int x=W*(int)scale;x<stride;x++)
            assert(full[1+y*stride+x]==0x12345678);
    }
}
int main(void) {
    struct desk_flyout f;desk_flyout_init(&f);
    assert(!desk_flyout_open(&f,root,2,subs,3,0,0,(struct desk_rect){0,0,800,300},&desk_font_16,1));
    key(&f,SRV_KEY_RIGHT);assert(f.depth==2);
    key(&f,SRV_KEY_ENTER);assert(f.depth==3);
    key(&f,SRV_KEY_RIGHT);assert(f.depth==4);
    key(&f,SRV_KEY_ESCAPE);assert(f.depth==3);
    key(&f,SRV_KEY_LEFT);assert(f.depth==2);
    key(&f,SRV_KEY_DOWN);assert(f.levels[1].selected==0);
    key(&f,SRV_KEY_ENTER);key(&f,SRV_KEY_ENTER);
    assert(key(&f,SRV_KEY_ENTER).action==4 && !desk_flyout_active(&f));
    assert(!desk_flyout_open(&f,root,2,subs,3,0,0,(struct desk_rect){0,0,800,300},&desk_font_16,0));
    struct desk_rect row=desk_popup_row(&f.levels[0],0);
    struct desk_widget_event e={.type=DESK_WIDGET_POINTER,.x=row.x+2,.y=row.y+2,.pressed=1,.down=1};
    assert(desk_flyout_pointer(&f,e).consumed);e.pressed=0;e.down=0;
    assert(!desk_flyout_pointer(&f,e).action && f.depth==2);
    e.x=799;e.y=299;e.pressed=e.down=1;assert(desk_flyout_pointer(&f,e).consumed);
    assert(desk_flyout_active(&f));e.pressed=e.down=0;assert(desk_flyout_pointer(&f,e).consumed);assert(!desk_flyout_active(&f));
    /* A release outside must disarm the original row, with no activation. */
    assert(!desk_flyout_open(&f,root,2,subs,3,0,0,(struct desk_rect){0,0,W,H},&desk_font_16,0));
    row=desk_popup_row(&f.levels[0],0);
    e=(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=row.x+1,.y=row.y+1,.pressed=1,.down=1};
    desk_flyout_pointer(&f,e);e.pressed=0;e.down=0;e.x=W-1;e.y=H-1;
    assert(!desk_flyout_pointer(&f,e).action && !f.levels[0].armed);
    assert(desk_flyout_active(&f));
    /* Long menus scroll at edges, including a captured scrollbar drag. */
    struct desk_menu_item many[16];memset(many,0,sizeof(many));
    for(unsigned i=0;i<16;i++) { many[i].id=100+i;strcpy(many[i].label,"Row"); }
    assert(!desk_flyout_open(&f,many,16,0,0,0,0,(struct desk_rect){0,0,W,H},&desk_font_16,1));
    assert(desk_flyout_scroll(&f,10000).redraw);
    assert(f.levels[0].scroll.offset==desk_scrollbar_limit(&f.levels[0].scroll));
    desk_flyout_scroll(&f,-10000);assert(f.levels[0].scroll.offset==0);
    struct desk_rect track=f.levels[0].scroll.track;
    e=(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=track.x+2,.y=track.y+2,.pressed=1,.down=1};
    desk_flyout_pointer(&f,e);assert(f.levels[0].scroll_capture);
    e.pressed=0;e.x=W-1;e.y=H-1;desk_flyout_pointer(&f,e);
    e.down=0;desk_flyout_pointer(&f,e);assert(!f.levels[0].scroll_capture && !f.levels[0].scroll.dragging);
    assert(!desk_flyout_open(&f,root,2,subs,3,0,0,(struct desk_rect){0,0,W,H},&desk_font_16,1));
    struct srv_key_event modified={.usage=SRV_KEY_ENTER,.flags=SRV_KEY_DOWN_EVENT|SRV_KEY_REPEAT};
    assert(!desk_flyout_key(&f,&modified).action && f.depth==1);
    modified.flags=SRV_KEY_DOWN_EVENT;modified.modifiers=SRV_KEY_CTRL;
    assert(!desk_flyout_key(&f,&modified).action && f.depth==1);
    key(&f,SRV_KEY_RIGHT);render_checks(&f);
    struct desk_menu_item cycle_item[]={{.id=1,.label="Cycle"}};
    struct desk_flyout_submenu cycle[]={{1,cycle_item,1}};
    assert(desk_flyout_open(&f,root,2,cycle,1,0,0,(struct desk_rect){0,0,W,H},&desk_font_16,0)<0);
    struct desk_menu_item fourth[]={{.id=5,.label="Too deep"}};
    struct desk_flyout_submenu deep[]={{1,one,2},{2,two,1},{3,three,1},{4,fourth,1}};
    assert(desk_flyout_open(&f,root,2,deep,4,0,0,(struct desk_rect){0,0,W,H},&desk_font_16,0)<0);
    return 0;
}
