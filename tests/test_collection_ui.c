#include <srvros/desk_ui.h>
#include <srvros/desk_collection_view.h>
#include <srvros/desk_carousel.h>
#include <assert.h>
#include <string.h>

struct model { uint64_t base; };
static int get(void *ctx,int32_t row,int32_t column,struct desk_collection_item *item) {
    struct model *m=ctx; if(column) return 0; item->id=m->base+(uint64_t)row; item->header=0; return 1;
}
static void draw(void *ctx,struct desk_canvas *c,const struct desk_collection_slot *slot,int selected,int focused) {
    (void)ctx; desk_fill(c,slot->frame,selected?0xabcdef:focused?0x778899:0x334455);
}
static void page(struct desk_canvas *c,struct desk_rect r,size_t n,void *ctx) { (void)ctx; desk_fill(c,r,(uint32_t)(0x123400+n)); }
static struct desk_action pointer(struct desk_ui *ui,int x,int y,int down,int pressed) {
    struct desk_widget_event e={.type=DESK_WIDGET_POINTER,.x=x,.y=y,.down=down,.pressed=pressed};
    return desk_ui_pointer(ui,e,0);
}
static struct desk_action key(struct desk_ui *ui,unsigned usage,unsigned modifiers) {
    struct srv_key_event k={.usage=usage,.modifiers=modifiers,.flags=SRV_KEY_DOWN_EVENT}; return desk_ui_key(ui,&k);
}
struct fixture { struct desk_ui ui; struct desk_collection_view view; struct desk_collection_slot slots[16]; uint64_t selected[4]; struct model model; };
static void setup(struct fixture *f) {
    memset(f,0,sizeof(*f)); f->model.base=100;
    desk_collection_init(&f->view.collection,f->slots,16,f->selected,4,get,0,&f->model);
    f->view.draw=draw; f->view.action_label="Action"; f->view.refresh_enabled=1;
    assert(!desk_collection_view_configure(&f->view,(struct desk_rect){0,0,200,120},100,1,30,1));
    desk_ui_init(&f->ui); assert(!desk_ui_add(&f->ui,1,DESK_CONTROL_COLLECTION,&f->view,"Collection")); desk_ui_layout_changed(&f->ui);
}
static void interaction(void) {
    struct fixture f; struct desk_action a; setup(&f);
    pointer(&f.ui,150,15,1,1); assert(!desk_ui_captured(&f.ui));
    pointer(&f.ui,70,15,1,0); assert(desk_ui_captured(&f.ui));
    desk_ui_pointer(&f.ui,(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0);
    a=pointer(&f.ui,70,15,0,0); assert(!(a.flags & (DESK_WIDGET_ACTIVATED|DESK_COLLECTION_ACTION))); assert(!f.view.gesture.revealed);
    pointer(&f.ui,100,15,1,1); f.model.base=1000; assert(!desk_collection_refresh(&f.view.collection));
    a=pointer(&f.ui,100,15,0,0); assert(!(a.flags & (DESK_WIDGET_ACTIVATED|DESK_COLLECTION_ACTION))); assert(f.view.collection.selection_count==0);
    pointer(&f.ui,150,15,1,1); pointer(&f.ui,60,15,1,0); pointer(&f.ui,60,15,0,0);
    assert(f.view.gesture.revealed); pointer(&f.ui,160,15,1,1); a=pointer(&f.ui,160,15,0,0);
    assert((a.flags & DESK_COLLECTION_ACTION) && f.view.action_id==1000);
    a=pointer(&f.ui,160,15,0,0); assert(!(a.flags & DESK_COLLECTION_ACTION));
    pointer(&f.ui,40,15,1,1); pointer(&f.ui,40,15,0,0);
    key(&f.ui,SRV_KEY_F10,SRV_KEY_SHIFT); a=key(&f.ui,SRV_KEY_ENTER,0); assert((a.flags & DESK_COLLECTION_ACTION) && f.view.action_id==1000);
    desk_gesture_cancel(&f.view.gesture);
    pointer(&f.ui,40,15,1,1); pointer(&f.ui,40,90,1,0); a=pointer(&f.ui,40,90,0,0); assert(a.flags & DESK_COLLECTION_REFRESH);
    a=key(&f.ui,SRV_KEY_F5,0); assert(!(a.flags & DESK_COLLECTION_REFRESH));
    desk_gesture_refresh_complete(&f.view.gesture); a=key(&f.ui,SRV_KEY_F5,0); assert(a.flags & DESK_COLLECTION_REFRESH);
    desk_gesture_refresh_complete(&f.view.gesture);
    pointer(&f.ui,40,90,1,1); pointer(&f.ui,40,40,1,0); assert(f.view.collection.offset>0);
    desk_ui_window_focus(&f.ui,0); assert(!desk_ui_captured(&f.ui));
    desk_ui_window_focus(&f.ui,1); a=pointer(&f.ui,40,40,0,0); assert(!(a.flags & (DESK_WIDGET_ACTIVATED|DESK_COLLECTION_ACTION)));
}
static void carousel(void) {
    struct desk_ui ui; struct desk_carousel c; desk_carousel_init(&c); desk_carousel_configure(&c,(struct desk_rect){0,0,200,100},1,3); c.page=page;
    desk_ui_init(&ui); assert(!desk_ui_add(&ui,2,DESK_CONTROL_CAROUSEL,&c,"Pages")); desk_ui_layout_changed(&ui);
    pointer(&ui,150,20,1,1); assert(!desk_ui_captured(&ui)); pointer(&ui,80,20,1,0); assert(desk_ui_captured(&ui));
    desk_ui_pointer(&ui,(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0); pointer(&ui,80,20,0,0); assert(c.position==0);
    pointer(&ui,150,20,1,1); pointer(&ui,80,20,1,0); pointer(&ui,80,20,0,0); assert(c.position==1);
    pointer(&ui,150,20,1,1); pointer(&ui,80,20,1,0); desk_ui_window_focus(&ui,0); assert(!desk_ui_captured(&ui)); desk_ui_window_focus(&ui,1); pointer(&ui,80,20,0,0); assert(c.position==1);
}
static void rendering(void) {
    enum { W=220,H=150,STRIDE=443 }; static uint32_t full[STRIDE*H*2],tiled[STRIDE*H*2]; struct fixture f; setup(&f);
    pointer(&f.ui,150,15,1,1); pointer(&f.ui,60,15,1,0); pointer(&f.ui,60,15,0,0);
    for(unsigned scale=1;scale<=2;scale++) {
        for(unsigned i=0;i<STRIDE*H*2;i++) full[i]=tiled[i]=0xdeadbeef;
        struct desk_canvas a,b; assert(!desk_canvas_init_scaled(&a,full,W,H,STRIDE,scale)); assert(!desk_canvas_init_scaled(&b,tiled,W,H,STRIDE,scale));
        desk_ui_draw(&a,&f.ui,&desk_theme_silver);
        for(int y=0;y<H;y+=10) for(int x=0;x<W;x+=10) { desk_clip(&b,(struct desk_rect){x,y,10,10}); desk_ui_draw(&b,&f.ui,&desk_theme_silver); }
        assert(!memcmp(full,tiled,sizeof full));
    }
}
int main(void) { interaction(); carousel(); rendering(); return 0; }
