#include <srvros/desk_adaptive.h>
#include <assert.h>
#include <string.h>
int main(void) {
    struct desk_rect f[3]={{9,9,9,9},{9,9,9,9},{9,9,9,9}}, saved[3];
    assert(desk_two_pane_layout((struct desk_rect){20,183,860,368},700,12,30,f)==0);
    assert(f[0].w==424 && f[1].x==456 && f[1].w==424);
    assert(desk_two_pane_layout((struct desk_rect){20,183,380,212},700,12,30,f)==0);
    assert(f[0].h==91 && f[1].y==304 && f[1].h==91);
    struct desk_action_item a[3]={{20,30,1},{20,30,1},{20,30,0}};
    assert(desk_action_rows((struct desk_rect){0,0,55,25},5,5,10,DESK_START,a,3,f,3)==0);
    assert(f[0].w==25 && f[1].w==25 && f[2].y==15 && f[2].w==30);
    memcpy(saved,f,sizeof f);
    assert(desk_action_rows((struct desk_rect){0,0,55,24},5,5,10,DESK_START,a,3,f,3)==DESK_LAYOUT_NO_SPACE);
    assert(memcmp(saved,f,sizeof f)==0);
    struct desk_rect o={0};
    assert(desk_overlay_layout((struct desk_rect){10,20,100,80},(struct desk_overlay_value){1,2},(struct desk_overlay_value){3,0},(struct desk_overlay_value){1,2},(struct desk_overlay_value){10,0},&o)==0);
    assert(o.x==60 && o.y==23 && o.w==50 && o.h==10);
    assert(desk_two_pane_layout((struct desk_rect){0,0,700,40},700,10,20,f)==0);
    assert(f[0].w==345 && f[1].x==355);
    struct desk_action_item z[2]={{10,10,0},{10,10,0}};
    assert(desk_action_rows((struct desk_rect){0,0,50,10},4,0,10,DESK_CENTER,z,2,f,3)==0);
    assert(f[0].x==13 && f[1].x==27);
    assert(desk_action_rows((struct desk_rect){0,0,50,10},4,0,10,DESK_END,z,2,f,3)==0);
    assert(f[0].x==26 && f[1].x==40);
    assert(desk_action_rows((struct desk_rect){0,0,50,10},4,0,10,DESK_STRETCH,z,2,f,3)==0);
    assert(f[0].w==23 && f[1].w==23);
    z[0].grow=1; z[1].grow=2;
    assert(desk_action_rows((struct desk_rect){0,0,54,10},4,0,10,DESK_START,z,2,f,3)==0);
    assert(f[0].w==20 && f[1].w==30);
    z[0].preferred=30; z[1].preferred=30; z[0].grow=z[1].grow=0;
    assert(desk_action_rows((struct desk_rect){0,0,44,10},4,0,10,DESK_START,z,2,f,3)==0);
    assert(f[0].w==20 && f[1].w==20);
    memcpy(saved,f,sizeof f);
    assert(desk_action_rows((struct desk_rect){INT32_MAX,0,1,10},0,0,10,DESK_START,z,2,f,3)==DESK_LAYOUT_INVALID);
    assert(memcmp(saved,f,sizeof f)==0);
    struct desk_rect old=o;
    assert(desk_overlay_layout((struct desk_rect){0,0,1,1},(struct desk_overlay_value){0,0},(struct desk_overlay_value){0,0},(struct desk_overlay_value){-1,2},(struct desk_overlay_value){1,0},&o)==DESK_LAYOUT_INVALID);
    assert(memcmp(&old,&o,sizeof o)==0);
    assert(desk_overlay_layout((struct desk_rect){INT32_MAX,0,0,1},(struct desk_overlay_value){1,0},(struct desk_overlay_value){0,0},(struct desk_overlay_value){0,0},(struct desk_overlay_value){1,0},&o)==DESK_LAYOUT_INVALID);
    assert(memcmp(&old,&o,sizeof o)==0);
    return 0;
}
