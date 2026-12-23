#include <srvros/desk_collection.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>

struct model { int reverse, removed, binds, peak; };
static int get(void *p,int32_t row,int32_t col,struct desk_collection_item *it) {
    struct model *m=p; if(col) return 0;
    if(row%101==0) { it->id=(uint64_t)row; it->header=1; return 1; }
    it->id=(uint64_t)(m->reverse?10002-row:row); it->header=0;
    return it->id!=(uint64_t)m->removed;
}
static void bind(void *p,int32_t n,const struct desk_collection_slot *s) {
    struct model *m=p; m->binds++; if(s->valid && n+1>m->peak)m->peak=n+1;
}
static void draw(void *p,struct desk_canvas *c,const struct desk_collection_slot *s,int selected,int focused) {
    (void)p; desk_fill(c,s->frame,s->item.header?0x123456:selected?0xabcdef:focused?0x789abc:0x345678);
}
static void exercise(void) {
    struct desk_collection c; struct desk_collection_slot slots[12]; uint64_t selection[4]; struct model m={0};
    desk_collection_init(&c,slots,12,selection,4,get,bind,&m);
    assert(!desk_collection_configure(&c,(struct desk_rect){0,0,100,95},10002,1,20,1));
    assert(c.used==5 && m.peak<=12); assert(slots[0].item.header);
    assert(desk_collection_hit(&c,10,21)==1); uint64_t gen=slots[1].generation;
    assert(desk_collection_select(&c,1,0)&DESK_WIDGET_CHANGED);
    assert(desk_collection_select(&c,2,1)&DESK_WIDGET_CHANGED);
    assert(desk_collection_selected(&c,1)&&desk_collection_selected(&c,2));
    assert(desk_collection_scroll(&c,100000)); assert(slots[1].generation!=gen);
    assert(desk_collection_scroll(&c,INT32_MAX)); assert(c.offset==10002*20-95); assert(m.peak<=12);
    m.reverse=1; assert(!desk_collection_refresh(&c)); assert(c.focus_id==2);
    m.removed=2; assert(!desk_collection_refresh(&c)); assert(c.has_focus && c.focus_id!=2);
    struct srv_key_event key={.flags=SRV_KEY_DOWN_EVENT,.usage=SRV_KEY_HOME};
    assert(desk_collection_key(&c,&key)); assert(c.offset==0); assert(c.focus_id==10001);
    key.usage=SRV_KEY_END; assert(desk_collection_key(&c,&key)); assert(c.offset==10002*20-95); assert(c.focus_id==1);
    assert(!desk_collection_configure(&c,(struct desk_rect){0,0,100,95},0,1,20,1)); assert(c.used==0);
}
/* Track client-owned per-slot interaction state across every rebind. */
struct traversal { int count, peak, resets, gets; int armed[8]; };
static int traversal_get(void *p,int32_t row,int32_t col,struct desk_collection_item *it) {
    struct traversal *m=p;
    m->gets++;
    if(col || row<0 || row>=m->count)return 0;
    it->id=(uint64_t)row+1; it->header=0; return 1;
}
static void traversal_bind(void *p,int32_t n,const struct desk_collection_slot *slot) {
    struct traversal *m=p;
    if(m->armed[n])m->resets++;
    m->armed[n]=0;
    if(slot->valid && n+1>m->peak)m->peak=n+1;
}
static void traversal(void) {
    int counts[]={100,10000,100000}, peak=-1;
    for(unsigned run=0;run<sizeof counts/sizeof counts[0];run++) {
        struct traversal m={0}; m.count=counts[run];
        struct desk_collection c; struct desk_collection_slot slots[8]; uint64_t selection[1];
        desk_collection_init(&c,slots,8,selection,1,traversal_get,traversal_bind,&m);
        assert(!desk_collection_configure(&c,(struct desk_rect){0,0,100,70},m.count,1,20,1));
        for(int32_t row=0;row<m.count;row++) {
            int slot=desk_collection_hit(&c,1,1);
            assert(slot>=0 && c.slots[slot].item.id==(uint64_t)row+1);
            uint64_t generation=c.slots[slot].generation;
            m.armed[slot]=1;
            if(row+1<m.count && c.offset+20<=m.count*20-c.frame.h) {
                assert(desk_collection_scroll(&c,20));
                assert(!m.armed[slot]); assert(c.slots[slot].generation!=generation);
            } else if(row+1<m.count) {
                /* At the end, inspect each remaining row at its actual position. */
                m.armed[slot]=0;
                int32_t next=row+1;
                for(;next<m.count;next++) {
                    int y=next*20-c.offset+1;
                    slot=desk_collection_hit(&c,1,y);
                    assert(slot>=0 && c.slots[slot].item.id==(uint64_t)next+1);
                }
                break;
            }
        }
        assert(m.resets>0 && m.peak<=8);
        if(peak<0)peak=m.peak; else assert(m.peak==peak);
        printf("collection records=%d peak live views=%d pool=8\n",m.count,m.peak);
    }
}
static void bounded_lookup(void) {
    struct traversal m={0}; m.count=10000;
    struct desk_collection c; struct desk_collection_slot slots[8]; uint64_t selection[2];
    desk_collection_init(&c,slots,8,selection,2,traversal_get,traversal_bind,&m);
    assert(!desk_collection_configure(&c,(struct desk_rect){0,0,100,70},m.count,1,20,1));
    assert(desk_collection_scroll(&c,199800));
    int index=desk_collection_hit(&c,5,5); assert(index>=0);
    uint64_t id=c.slots[index].item.id;
    m.gets=0;
    assert(desk_collection_select(&c,id,0));
    struct srv_key_event key={.flags=SRV_KEY_DOWN_EVENT,.usage=SRV_KEY_DOWN};
    assert(desk_collection_key(&c,&key));
    assert(c.focus_id==id+1 && m.gets<20);
}
struct changing { uint64_t ids[4]; int count; };
static int changing_get(void *p,int32_t row,int32_t col,struct desk_collection_item *it) {
    struct changing *m=p; if(col || row<0 || row>=m->count)return 0;
    it->id=m->ids[row]; it->header=0; return 1;
}
static void model_changes(void) {
    struct changing m={{10,20,30,40},4}; struct desk_collection c;
    struct desk_collection_slot slots[8]; uint64_t selected[4];
    desk_collection_init(&c,slots,8,selected,4,changing_get,0,&m);
    assert(!desk_collection_configure(&c,(struct desk_rect){0,0,60,40},4,1,20,1));
    assert(desk_collection_select(&c,20,0)); assert(desk_collection_select(&c,30,1));
    m.ids[0]=40; m.ids[1]=30; m.ids[2]=20; m.ids[3]=10;
    assert(!desk_collection_refresh(&c)); assert(c.focus_id==30);
    assert(desk_collection_selected(&c,20) && desk_collection_selected(&c,30));
    m.ids[0]=40; m.ids[1]=20; m.ids[2]=10; m.count=3;
    assert(!desk_collection_configure(&c,c.frame,3,1,20,1));
    assert(c.focus_id==40 && desk_collection_selected(&c,30)); /* filtered selection remains */
    m.ids[3]=30; m.count=4;
    assert(!desk_collection_configure(&c,c.frame,4,1,20,1));
    assert(desk_collection_focus(&c,30)); assert(desk_collection_selected(&c,30));
    m.count=3; assert(!desk_collection_configure(&c,c.frame,3,1,20,1));
    assert(desk_collection_forget(&c,30)); assert(!desk_collection_forget(&c,30));
    assert(!desk_collection_selected(&c,30) && desk_collection_selected(&c,20));
    assert(c.has_focus && c.focus_id==40);
    assert(c.offset==0);
    assert(desk_collection_configure(&c,(struct desk_rect){0,INT32_MAX-40,60,40},3,1,20,1)<0);
}
static int grid_get(void *p,int32_t row,int32_t col,struct desk_collection_item *it) {
    (void)p;
    if(row==1) { if(col)return 0; it->header=1; it->id=500; return 1; }
    if(row==3 && col>0)return 0;
    it->header=0; it->id=(uint64_t)(row*3+col+1); return 1;
}
static void grid(void) {
    struct desk_collection c; struct desk_collection_slot slots[24]; uint64_t selection[4];
    desk_collection_init(&c,slots,24,selection,4,grid_get,0,0);
    assert(!desk_collection_configure(&c,(struct desk_rect){0,0,90,35},4,3,20,1));
    struct srv_key_event key={.flags=SRV_KEY_DOWN_EVENT,.usage=SRV_KEY_END};
    assert(desk_collection_key(&c,&key)); assert(c.focus_id==10);
    key.usage=SRV_KEY_HOME; c.has_focus=0; assert(desk_collection_key(&c,&key)); assert(c.focus_id==1);
    assert(desk_collection_focus(&c,3)); key.usage=SRV_KEY_DOWN;
    assert(desk_collection_key(&c,&key)); assert(c.focus_id==9);
    assert(desk_collection_key(&c,&key)); assert(c.focus_id==10);
    assert(desk_collection_select(&c,10,0)); assert(desk_collection_forget(&c,10)); assert(!desk_collection_selected(&c,10));
    c.has_focus=0; key.usage=SRV_KEY_F1; assert(!desk_collection_key(&c,&key)); assert(!c.has_focus);
}
static void rendering(void) {
    enum { W=80,H=60,STRIDE=163 }; static uint32_t a[STRIDE*H*2],b[STRIDE*H*2];
    for(unsigned scale=1;scale<=2;scale++) {
        for(unsigned i=0;i<STRIDE*H*2;i++)a[i]=b[i]=0xdeadbeef;
        struct desk_canvas ca,cb; assert(!desk_canvas_init_scaled(&ca,a,W,H,STRIDE,scale)); assert(!desk_canvas_init_scaled(&cb,b,W,H,STRIDE,scale));
        struct desk_collection c; struct desk_collection_slot slots[8]; uint64_t selection[2]; struct model m={0};
        desk_collection_init(&c,slots,8,selection,2,get,bind,&m);
        assert(!desk_collection_configure(&c,(struct desk_rect){5,5,60,45},10002,1,15,1));
        desk_collection_draw(&ca,&c,draw,0);
        for(int y=0;y<H;y+=10)for(int x=0;x<W;x+=10) { desk_clip(&cb,(struct desk_rect){x,y,10,10}); desk_collection_draw(&cb,&c,draw,0); }
        assert(!memcmp(a,b,sizeof a));
    }
}
int main(void) { exercise(); traversal(); bounded_lookup(); model_changes(); grid(); rendering(); return 0; }
