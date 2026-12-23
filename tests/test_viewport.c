#include <srvros/desk_ui.h>
#include <assert.h>
#include <string.h>

static struct desk_action pointer(struct desk_ui *ui,int x,int y,int down,int pressed) {
    return desk_ui_pointer(ui,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=x,.y=y,.down=down,.pressed=pressed},0);
}
static void button_place(struct desk_viewport *v,struct desk_button *b,struct desk_rect r) {
    desk_button_configure(b,desk_viewport_place(v,r),1);
}
static void input(void) {
    struct desk_viewport v={0}; struct desk_ui ui; struct desk_button a={0},b={0};
    assert(!desk_viewport_configure(&v,(struct desk_rect){10,10,100,70},90,200,10));
    desk_ui_init(&ui); desk_ui_set_viewport(&ui,&v);
    button_place(&v,&a,(struct desk_rect){0,50,70,30});
    button_place(&v,&b,(struct desk_rect){0,150,70,20});
    assert(!desk_ui_add(&ui,1,DESK_CONTROL_BUTTON,&a,"A"));
    assert(!desk_ui_add(&ui,2,DESK_CONTROL_BUTTON,&b,"B"));
    assert(pointer(&ui,20,75,1,1).id==1);
    assert(!(pointer(&ui,20,85,0,0).flags&DESK_WIDGET_ACTIVATED));
    assert(!pointer(&ui,20,85,1,1).id);
    pointer(&ui,20,65,1,1); assert(desk_ui_captured(&ui));
    pointer(&ui,200,200,1,0); assert(desk_ui_captured(&ui));
    assert(!(pointer(&ui,200,200,0,0).flags&DESK_WIDGET_ACTIVATED));
    pointer(&ui,20,65,1,1);
    desk_ui_pointer(&ui,(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0);
    assert(!desk_ui_captured(&ui));
    assert(desk_ui_focus(&ui,1)&DESK_UI_SCROLLED);
    button_place(&v,&a,(struct desk_rect){0,50,70,30});
    button_place(&v,&b,(struct desk_rect){0,150,70,20});
    struct srv_key_event tab={.usage=SRV_KEY_TAB,.flags=SRV_KEY_DOWN_EVENT};
    assert(desk_ui_key(&ui,&tab).flags&DESK_UI_SCROLLED);
    assert(v.vertical.offset>0);
    button_place(&v,&a,(struct desk_rect){0,50,70,30});
    button_place(&v,&b,(struct desk_rect){0,150,70,20});
    assert(b.frame.y+b.frame.h<=v.clip.y+v.clip.h);
}
static void wheel_and_bar(void) {
    struct desk_viewport v={0}; struct desk_ui ui; struct desk_list l;
    struct desk_list_item items[10]; memset(items,0,sizeof items);
    for(int i=0;i<10;i++) { items[i].label="Row"; items[i].id=(uint64_t)i+1; }
    assert(!desk_viewport_configure(&v,(struct desk_rect){0,0,100,80},100,300,10));
    desk_list_init(&l); assert(!desk_list_set_items(&l,items,10));
    desk_list_configure(&l,desk_viewport_place(&v,(struct desk_rect){0,0,80,60}),1);
    desk_ui_init(&ui); desk_ui_set_viewport(&ui,&v); assert(!desk_ui_add(&ui,1,DESK_CONTROL_LIST,&l,0));
    desk_scrollbar_set(&l.scroll,desk_scrollbar_limit(&l.scroll)-5);
    struct desk_action a=desk_ui_scroll(&ui,10,10,0,20);
    assert(a.id==1 && (a.flags&DESK_UI_SCROLLED)); assert(v.vertical.offset==15);
    assert(l.scroll.offset==desk_scrollbar_limit(&l.scroll));
    desk_list_configure(&l,desk_viewport_place(&v,(struct desk_rect){0,0,80,60}),1);
    struct desk_scrollbar_geometry g=desk_scrollbar_geometry(&v.vertical);
    int x=g.thumb.x+g.thumb.w/2,y=g.thumb.y+g.thumb.h/2;
    pointer(&ui,x,y,1,1); assert(desk_ui_captured(&ui));
    assert(pointer(&ui,x,y+20,1,0).flags&DESK_UI_SCROLLED); assert(v.vertical.offset>15);
    desk_ui_pointer(&ui,(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0);
    assert(!desk_ui_captured(&ui) && !v.vertical.dragging);
}
static void configure_bars(void) {
    struct desk_viewport v={0}, before;
    assert(!desk_viewport_configure(&v,(struct desk_rect){0,0,100,80},95,100,10));
    assert(v.clip.w==90 && v.clip.h==70);
    assert(v.horizontal.track.h==10 && v.vertical.track.w==10);
    assert(desk_viewport_scroll(&v,1000,1000)&DESK_UI_SCROLLED);
    assert(v.horizontal.offset==5 && v.vertical.offset==30);
    assert(!desk_viewport_configure(&v,(struct desk_rect){0,0,100,80},92,85,10));
    assert(v.horizontal.offset==2 && v.vertical.offset==15);
    before=v;
    assert(desk_viewport_configure(&v,(struct desk_rect){0,0,100,80},200,200,100)<0);
    assert(!memcmp(&v,&before,sizeof v));
    assert(!desk_viewport_configure(&v,(struct desk_rect){0,0,100,80},80,60,10));
    assert(v.horizontal.offset==0 && v.vertical.offset==0);
    assert(v.clip.w==100 && v.clip.h==80);
}
static void forms(void) {
    struct desk_ui ui; struct desk_switch sw={0}; struct desk_stepper st;
    desk_ui_init(&ui); desk_switch_configure(&sw,(struct desk_rect){0,0,60,20},1,0);
    desk_stepper_init(&st); assert(!desk_stepper_range(&st,0,10,1));
    desk_stepper_configure(&st,(struct desk_rect){0,30,60,20},1);
    assert(!desk_ui_add(&ui,1,DESK_CONTROL_SWITCH,&sw,"Switch"));
    assert(!desk_ui_add(&ui,2,DESK_CONTROL_STEPPER,&st,0));
    struct srv_key_event key={.flags=SRV_KEY_DOWN_EVENT,.usage=SRV_KEY_SPACE};
    desk_ui_focus(&ui,1); desk_ui_key(&ui,&key); assert(sw.check.checked);
    desk_ui_focus(&ui,2); key.usage=SRV_KEY_RIGHT; desk_ui_key(&ui,&key); assert(st.value==1);
}
static void drawing(void) {
    enum {W=120,H=100,S=247}; static uint32_t full[S*H*2+2],tiles[S*H*2+2];
    struct desk_viewport v={0}; struct desk_ui ui; struct desk_button b={0};
    assert(!desk_viewport_configure(&v,(struct desk_rect){10,10,80,60},80,140,10));
    button_place(&v,&b,(struct desk_rect){0,40,90,40});
    desk_ui_init(&ui); desk_ui_set_viewport(&ui,&v); assert(!desk_ui_add(&ui,1,DESK_CONTROL_BUTTON,&b,"Test"));
    for(unsigned style=0;style<3;style++) for(unsigned scale=1;scale<=2;scale++) {
        struct desk_theme theme;
        assert(!desk_theme_configure_style(&theme,style,0,0,16));
        for(size_t i=0;i<sizeof full/sizeof *full;i++) full[i]=tiles[i]=0x12345678;
        struct desk_canvas c; assert(!desk_canvas_init_scaled(&c,full+1,W,H,S,scale));
        struct desk_rect ancestor={5,5,70,65}; desk_clip(&c,ancestor);
        desk_ui_draw(&c,&ui,&theme); assert(!memcmp(&c.clip,&ancestor,sizeof ancestor));
        assert(!desk_canvas_init_scaled(&c,tiles+1,W,H,S,scale));
        for(int y=0;y<H;y+=7) for(int x=0;x<W;x+=11) {
            struct desk_rect clip=desk_intersect(ancestor,(struct desk_rect){x,y,11,7});
            desk_clip(&c,clip); desk_ui_draw(&c,&ui,&theme); assert(!memcmp(&c.clip,&clip,sizeof clip));
        }
        assert(!memcmp(full,tiles,sizeof full));
        assert(full[0]==0x12345678 && full[S*H*scale+1]==0x12345678);
        for(int y=0;y<H*(int)scale;y++) for(int x=W*(int)scale;x<S;x++) assert(full[1+y*S+x]==0x12345678);
    }
}
int main(void) { input(); wheel_and_bar(); configure_bars(); forms(); drawing(); return 0; }
