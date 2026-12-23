#include <srvros/desk_carousel.h>
#include <assert.h>
#include <string.h>
static void page(struct desk_canvas *c,struct desk_rect r,size_t index,void *ctx){(void)ctx;desk_fill(c,r,(uint32_t)(index+1));}
static void press(struct desk_carousel *c){desk_carousel_event(c,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.pressed=1,.down=1,.x=30,.y=10});}
static void drag(struct desk_carousel *c){desk_carousel_event(c,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.down=1,.x=15,.y=10});}
int main(void){
 struct desk_carousel c;desk_carousel_init(&c);desk_carousel_configure(&c,(struct desk_rect){4,4,40,30},1,3);c.page=page;
 desk_carousel_event(&c,(struct desk_widget_event){.type=DESK_WIDGET_FOCUS_IN});assert(c.focused);
 press(&c);drag(&c);assert(c.dragging);
 assert(desk_carousel_event(&c,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=15,.y=10})&DESK_WIDGET_CHANGED);assert(c.position==1);
 press(&c);desk_carousel_event(&c,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.down=1,.x=31,.y=22});assert(!c.dragging&&!c.pending);
 press(&c);drag(&c);desk_carousel_key(&c,&(struct srv_key_event){.usage=SRV_KEY_ESCAPE,.flags=SRV_KEY_DOWN_EVENT});assert(!c.dragging&&c.position==1&&c.focused);
 press(&c);drag(&c);desk_carousel_event(&c,(struct desk_widget_event){.type=DESK_WIDGET_FOCUS_OUT});assert(!c.focused&&!c.dragging&&c.position==1);
 desk_carousel_event(&c,(struct desk_widget_event){.type=DESK_WIDGET_FOCUS_IN});
 press(&c);drag(&c);
 for(unsigned scale=1;scale<=2;scale++){
  uint32_t full[96*68], tiled[96*68];memset(full,0,sizeof(full));memset(tiled,0,sizeof(tiled));
  struct desk_canvas a,b;assert(!desk_canvas_init_scaled(&a,full,48,34,96,scale));assert(!desk_canvas_init_scaled(&b,tiled,48,34,96,scale));
  struct desk_theme theme={0};theme.accent=42;theme.muted=9;desk_carousel_draw(&a,&c,&theme);
  for(int y=0;y<34;y+=7)for(int x=0;x<48;x+=9){desk_clip(&b,(struct desk_rect){x,y,9,7});desk_carousel_draw(&b,&c,&theme);}
  assert(!memcmp(full,tiled,sizeof(full)));assert(full[4*scale*96+4*scale]==42);
  for(unsigned y=0;y<34*scale;y++)for(unsigned x=48*scale;x<96;x++)assert(full[y*96+x]==0);
 }
 return 0;
}
