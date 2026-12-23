/* Generated recording catalog. Only visible cells have presentation state.
 * The model owns selections, review flags and the refresh lifecycle. */
#include "collections.h"
#include <stdio.h>

enum { LIBRARY=1, RECORD };
enum { TRACKS=1, OPEN, SORT, FILTER, FORMAT, PREVIEW, BACK, OPTION };
static const char *const option_names[]={"Favorite","Reviewed","Include in export"};
static const char *const scenes[]={"Rain on glass","Forest trail","Harbor bells","Evening train",
    "Shoreline","City lights","Wind in reeds","Morning birds","Creek bed","Distant thunder"};
static const char *scene(unsigned id) { return scenes[(id-1)%10]; }
static void duration(char *out,size_t size,unsigned id) {
    unsigned seconds=24+id*43%360;
    snprintf(out,size,"%u:%02u",seconds/60,seconds%60);
}
/* Each group contains a heading and 100 recordings in the chosen order. */
static int item(void *ctx,int row,int col,struct desk_collection_item *out) {
    const struct collections *s=ctx;
    int columns=s->grid?2:1;
    if(s->filtered) {
        int n=row*columns+col;
        if(n>=s->view.collection.selection_count) return 0;
        *out=(struct desk_collection_item){s->subset[n],0};
    } else {
        int span=100/columns+1, group=row/span, within=row%span;
        if(!within) {
            *out=(struct desk_collection_item){(uint64_t)(s->reverse?100-group:group+1),1};
            return col==0;
        }
        int n=group*100+(within-1)*columns+col;
        *out=(struct desk_collection_item){(uint64_t)(s->reverse?RECORDINGS-n:n+1),0};
    }
    return 1;
}
static void bind_slot(void *ctx,int index,const struct desk_collection_slot *slot) {
    struct collections *s=ctx;
    if(slot->valid && index>=s->peak) s->peak=index+1;
}
static void waveform(struct desk_canvas *c,struct desk_rect r,unsigned seed,uint32_t color) {
    for(int x=0;x+3<=r.w;x+=5) {
        seed=seed*1664525u+1013904223u;
        int h=3+(int)((seed>>16)%(unsigned)(r.h-2));
        desk_fill(c,(struct desk_rect){r.x+x,r.y+(r.h-h)/2,3,h},color);
    }
}
static void draw_item(void *ctx,struct desk_canvas *c,const struct desk_collection_slot *slot,
                      int selected,int focused) {
    struct collections *s=ctx;
    const struct desk_theme *t=s->theme;
    struct desk_rect r=slot->frame;
    unsigned id=(unsigned)slot->item.id;
    char text[64];
    if(slot->item.header) {
        desk_fill(c,r,t->surface);
        snprintf(text,sizeof text,"Session %02u",id);
        desk_text(c,t->heading,r.x+14,r.y+(r.h-t->heading->line_height)/2,text,t->text);
        desk_text(c,t->body,r.x+r.w-156,r.y+(r.h-20)/2,"100 recordings",t->muted);
        return;
    }
    desk_fill(c,r,focused?t->accent:t->track);
    desk_fill(c,desk_widget_inset(r,1),selected?t->selected:desk_theme_field(t));
    int x=r.x+12,y=r.y+(r.h-16)/2;
    desk_fill(c,(struct desk_rect){x,y,16,16},selected?t->accent:t->border);
    if(selected) desk_checkmark_draw(c,x+2,y+4,desk_theme_field(t));
    else desk_fill(c,(struct desk_rect){x+1,y+1,14,14},desk_theme_field(t));
    x+=28;
    if(r.w>=340) {
        waveform(c,(struct desk_rect){x,r.y+(r.h-30)/2,54,30},id,t->accent);
        x+=68;
    }
    int right=r.x+r.w-(r.w>=320?72:8);
    desk_label_ellipsis(c,(struct desk_rect){x,r.y+6,right-x,22},t->body,scene(id),t->text);
    snprintf(text,sizeof text,"#%05u%s",id,(s->settings[id-1]&1)?"   Favorite":"");
    desk_label_ellipsis(c,(struct desk_rect){x,r.y+29,right-x,20},t->body,text,t->muted);
    if(r.w>=320) {
        duration(text,sizeof text,id);
        desk_text(c,t->body,right+12,y-2,text,t->muted);
    }
}
static void page(struct desk_canvas *c,struct desk_rect r,size_t position,void *ctx) {
    const struct collections *s=ctx;
    const struct desk_theme *t=s->theme;
    char text[80],time[12];
    duration(time,sizeof time,s->record);
    desk_fill(c,r,desk_theme_field(t));
    if(!position) {
        snprintf(text,sizeof text,"%s   /   %s",scene(s->record),time);
        waveform(c,(struct desk_rect){r.x+18,r.y+52,r.w-36,r.h-72},s->record,t->accent);
    } else if(position==1) {
        snprintf(text,sizeof text,"Recording details");
        snprintf(time,sizeof time,"#%05u",s->record);
        desk_text(c,t->body,r.x+18,r.y+55,time,t->muted);
        desk_text(c,t->body,r.x+18,r.y+84,"Stereo   /   48 kHz   /   24 bit",t->text);
    } else {
        snprintf(text,sizeof text,"Session %02u",(s->record-1)/100+1);
        desk_text(c,t->body,r.x+18,r.y+55,"Field recordings",t->muted);
        desk_text(c,t->body,r.x+18,r.y+84,"100 tracks in this session",t->text);
    }
    desk_label_ellipsis(c,(struct desk_rect){r.x+18,r.y+12,r.w-36,30},t->heading,text,t->text);
}
static void option(size_t i,struct desk_rect r,void *ctx) {
    struct collections *s=ctx;
    if(i==2) r.y+=40;
    desk_switch_configure(&s->options[i],r,1,
        s->record && (s->settings[s->record-1]&(1u<<i)));
}
int collections_init(struct collections *s,struct desk_ui *ui,const struct desk_theme *t) {
    *s=(struct collections){.theme=t};
    if(!desk_pages_init(&s->pages,LIBRARY,ui)) return -1;
    desk_collection_init(&s->view.collection,s->pool,VIEW_POOL,s->selection,PICKS,item,bind_slot,s);
    s->view.draw=draw_item;
    s->view.multiple=s->view.refresh_enabled=1;
    s->view.action_label="Open";
    if(desk_ui_add(ui,TRACKS,DESK_CONTROL_COLLECTION,&s->view,"Recordings")) return -1;
    for(int i=0;i<4;i++) {
        desk_button_centered(&s->tools[i],1);
        if(desk_ui_add(ui,OPEN+i,DESK_CONTROL_BUTTON,&s->tools[i],"")) return -1;
    }
    desk_ui_init(&s->detail);
    desk_carousel_init(&s->carousel);
    s->carousel.page=page;
    s->carousel.context=s;
    desk_button_centered(&s->back,1);
    if(desk_ui_add(&s->detail,PREVIEW,DESK_CONTROL_CAROUSEL,&s->carousel,"Track details") ||
       desk_ui_add(&s->detail,BACK,DESK_CONTROL_BUTTON,&s->back,"Back")) return -1;
    for(int i=0;i<3;i++)
        if(desk_ui_add(&s->detail,OPTION+i,DESK_CONTROL_SWITCH,&s->options[i],option_names[i])) return -1;
    return 0;
}
static int arrange_detail(struct collections *s) {
    struct desk_rect r=s->content;
    desk_button_configure(&s->back,(struct desk_rect){r.x,14,80,34},1);
    desk_carousel_configure(&s->carousel,(struct desk_rect){r.x,74,r.w,154},1,3);
    struct desk_layout_item scratch[3];
    struct desk_rect frames[3];
    int result=desk_repeat_stack((struct desk_rect){r.x+14,268,r.w-28,116},
        (struct desk_stack){DESK_VERTICAL,0,4},(struct desk_layout_item){.weight=1},
        3,scratch,frames,3,option,s);
    desk_ui_layout_changed(&s->detail);
    return result;
}
static int arrange_library(struct collections *s,int reveal) {
    struct desk_ui *ui=s->pages.pages[0].ui;
    struct desk_collection *c=&s->view.collection;
    struct desk_rect r=s->content;
    int cols=s->grid?2:1;
    int rows=100*(100/cols+1);
    if(s->filtered) {
        rows=(c->selection_count+cols-1)/cols;
        for(int i=0;i<c->selection_count;i++) {
            uint64_t id=c->selection[i];
            int j=i;
            while(j>0 && (s->reverse?s->subset[j-1]<id:s->subset[j-1]>id)) {
                s->subset[j]=s->subset[j-1];
                j--;
            }
            s->subset[j]=id;
        }
    }
    if(desk_collection_view_configure(&s->view,r,rows,cols,56,1)) return -1;
    if(!c->has_focus && rows) desk_collection_key(c,&(struct srv_key_event){
        .flags=SRV_KEY_DOWN_EVENT,.usage=SRV_KEY_HOME});
    if(reveal && c->has_focus) desk_collection_focus(c,c->focus_id);
    const char *labels[]={"Open",s->reverse?"Oldest":"Newest",s->filtered?"Show all":"Selected",
                          s->grid?"List":"Grid"};
    int widths[]={78,94,100,68};
    int x=r.x;
    for(int i=0;i<4;i++) {
        ui->controls[i+1].label=labels[i];
        desk_button_configure(&s->tools[i],(struct desk_rect){x,74,widths[i],34},i || c->has_focus);
        x+=widths[i]+8;
    }
    desk_ui_layout_changed(ui);
    return 0;
}
int collections_layout(struct collections *s,int w,int h) {
    int margin=w>900?(w-860)/2:16;
    s->bounds=(struct desk_rect){0,0,w,h};
    int rows=(h-202)/56;
    if(rows>20) rows=20;
    s->content=(struct desk_rect){margin,122,w-2*margin,rows*56+2};
    if(arrange_library(s,0)) return -1;
    return arrange_detail(s);
}
void collections_finish_refresh(struct collections *s,int cancel) {
    if(!s->view.gesture.busy) return;
    if(!cancel) {
        s->updates++;
        desk_collection_refresh(&s->view.collection);
    }
    desk_gesture_refresh_complete(&s->view.gesture);
}
int collections_action(struct collections *s,struct desk_action a,int escape) {
    struct desk_collection *c=&s->view.collection;
    int activate=(a.flags&DESK_WIDGET_ACTIVATED)!=0;
    if(s->pages.count==2) {
        if((a.flags&DESK_WIDGET_CHANGED) && a.id>=OPTION && a.id<OPTION+3)
            s->settings[s->record-1]^=(unsigned char)(1u<<(a.id-OPTION));
        if(escape || (activate && a.id==BACK)) desk_pages_back(&s->pages);
        return 0;
    }
    if(a.flags&DESK_COLLECTION_REFRESH) s->requests++;
    if(escape) collections_finish_refresh(s,1);
    if((a.flags&DESK_WIDGET_CHANGED) && s->filtered) return arrange_library(s,1);
    if(!activate && !(a.flags&DESK_COLLECTION_ACTION)) return 0;
    if(a.id==TRACKS || a.id==OPEN) {
        if(a.id==OPEN && !c->has_focus) return 0;
        s->record=(unsigned)(a.id==OPEN?c->focus_id:s->view.action_id);
        if(!desk_pages_push(&s->pages,RECORD,&s->detail)) return -1;
        desk_carousel_set(&s->carousel,0);
        desk_ui_focus(&s->detail,PREVIEW);
        return arrange_detail(s);
    }
    if(a.id==SORT) s->reverse=!s->reverse;
    if(a.id==FORMAT) s->grid=!s->grid;
    if(a.id==FILTER) s->filtered=!s->filtered;
    return arrange_library(s,1);
}
void collections_draw(struct collections *s,struct desk_canvas *c) {
    const struct desk_theme *t=s->theme;
    struct desk_rect r=s->content;
    char text[100];
    desk_fill(c,s->bounds,t->surface);
    desk_theme_gradient(c,(struct desk_rect){0,0,s->bounds.w,60},t->chrome_top,t->chrome_bottom);
    if(s->pages.count==2) {
        snprintf(text,sizeof text,"Recording #%05u",s->record);
        desk_text(c,t->heading,r.x+98,18,text,t->text);
        desk_text(c,t->heading,r.x,238,"Review",t->text);
        desk_text(c,t->heading,r.x,354,"Delivery",t->text);
        desk_label_ellipsis(c,(struct desk_rect){r.x,445,r.w,24},t->body,
            "Swipe or use arrow keys for details. Esc goes back.",t->muted);
        desk_ui_draw(c,&s->detail,t);
        return;
    }
    const struct desk_collection *list=&s->view.collection;
    desk_text(c,t->heading,r.x,18,"Sound library",t->text);
    snprintf(text,sizeof text,"%d selected",list->selection_count);
    desk_text(c,t->body,r.x+r.w-120,20,text,t->text);
    if(r.w>=620) desk_text(c,t->body,r.x+388,81,s->filtered?"Selected recordings":"10,000 recordings",t->muted);
    desk_ui_draw(c,s->pages.pages[0].ui,t);
    if(!list->used) {
        desk_text(c,t->heading,r.x+20,r.y+30,"No recordings selected",t->text);
        desk_text(c,t->body,r.x+20,r.y+72,"Choose Show all to return to the library.",t->muted);
    }
    int y=r.y+r.h+12;
    snprintf(text,sizeof text,"%d live views   /   %d peak   /   %d slots",list->used,s->peak,VIEW_POOL);
    desk_text(c,t->body,r.x,y,text,t->muted);
    if(s->updates && r.w>=520) {
        snprintf(text,sizeof text,"Refreshed %u",s->updates);
        desk_text(c,t->body,r.x+r.w-134,y,text,t->muted);
    }
    desk_label_ellipsis(c,(struct desk_rect){r.x,y+28,r.w,24},t->body,
        list->selection_count==PICKS?"64 selected. Clear a selection to add another.":
        r.w<680?"Swipe left to open. Pull down to refresh.":
        "Space to select   /   Swipe left or Shift+F10 for Open   /   Pull down or F5 to refresh",t->muted);
}
