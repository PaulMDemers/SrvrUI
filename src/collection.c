#include <srvros/desk_collection.h>
#include <limits.h>
#include <string.h>

void desk_collection_init(struct desk_collection *c, struct desk_collection_slot *slots, int32_t cap, uint64_t *selection, int32_t selection_cap, desk_collection_get_fn get, desk_collection_bind_fn bind, void *ctx) {
    if (!c) return;
    memset(c,0,sizeof *c); c->slots=slots; c->capacity=cap>0 && slots?cap:0;
    c->selection=selection; c->selection_capacity=selection_cap>0 && selection?selection_cap:0;
    c->get=get; c->bind=bind; c->context=ctx;
}
static int item_at(const struct desk_collection *c,int32_t row,int32_t col,struct desk_collection_item *item) {
    if (!c->get || row<0 || row>=c->rows || col<0 || col>=c->columns) return 0;
    if (col) { struct desk_collection_item first; if (c->get(c->context,row,0,&first) && first.header) return 0; }
    return c->get(c->context,row,col,item)!=0 && (!item->header || col==0);
}
static int find_id_full(const struct desk_collection *c,uint64_t id,int32_t *row,int32_t *col) {
    struct desk_collection_item it;
    for (int32_t r=0;r<c->rows;r++) for (int32_t k=0;k<c->columns;k++)
        if (item_at(c,r,k,&it) && !it.header && it.id==id) { if(row)*row=r; if(col)*col=k; return 1; }
    return 0;
}
static int find_id(const struct desk_collection *c,uint64_t id,int32_t *row,int32_t *col) {
    for(int32_t i=0;i<c->used;i++) {
        const struct desk_collection_slot *s=&c->slots[i];
        if(s->valid && !s->item.header && s->item.id==id) {
            if(row)*row=s->row;
            if(col)*col=s->column;
            return 1;
        }
    }
    return find_id_full(c,id,row,col);
}
static int first_item(const struct desk_collection *c,int32_t *row,int32_t *col,struct desk_collection_item *it) {
    for(int32_t r=0;r<c->rows;r++) for(int32_t k=0;k<c->columns;k++) if(item_at(c,r,k,it)&&!it->header) { *row=r; *col=k; return 1; }
    return 0;
}
static int32_t limit(const struct desk_collection *c) {
    int64_t n=(int64_t)c->rows*c->row_height-c->frame.h;
    return n>INT32_MAX?INT32_MAX:n>0?(int32_t)n:0;
}
static void bind_slots(struct desk_collection *c) {
    int32_t old=c->used, used=0;
    if (++c->generation==0) ++c->generation;
    if (c->row_height>0 && c->frame.h>0 && c->columns>0) {
        int32_t start=c->offset/c->row_height;
        for(int32_t r=start;r<c->rows;r++) {
            int64_t y=(int64_t)c->frame.y+(int64_t)r*c->row_height-c->offset;
            if(y >= (int64_t)c->frame.y+c->frame.h) break;
            for(int32_t k=0;k<c->columns;k++) {
                struct desk_collection_item it;
                if(!item_at(c,r,k,&it)) continue;
                if(used>=c->capacity) return; /* configure checks the upper bound */
                int32_t x0=(int32_t)((int64_t)c->frame.w*k/c->columns);
                int32_t x1=(int32_t)((int64_t)c->frame.w*(k+1)/c->columns);
                struct desk_collection_slot *s=&c->slots[used];
                s->item=it; s->row=r; s->column=k; s->generation=c->generation; s->valid=1;
                s->frame=(struct desk_rect){c->frame.x+(it.header?0:x0),(int32_t)y,it.header?c->frame.w:x1-x0,c->row_height};
                if(c->bind) c->bind(c->context,used,s);
                used++;
            }
        }
    }
    for(int32_t i=used;i<old;i++) { c->slots[i].valid=0; c->slots[i].generation=c->generation; if(c->bind)c->bind(c->context,i,&c->slots[i]); }
    c->used=used;
}
int desk_collection_configure(struct desk_collection *c,struct desk_rect frame,int32_t rows,int32_t columns,int32_t height,int enabled) {
    if(!c || !c->get || rows<0 || columns<1 || height<1 || frame.w<=0 || frame.h<=0 || columns>frame.w ||
       (int64_t)frame.x+frame.w>INT32_MAX || (int64_t)frame.y+frame.h>INT32_MAX ||
       (int64_t)frame.y-height<INT32_MIN ||
       (int64_t)frame.y+frame.h-1+height>INT32_MAX ||
       (int64_t)rows*height>INT32_MAX || ((int64_t)frame.h/height+2)*columns>c->capacity) return -1;
    c->frame=frame; c->rows=rows; c->columns=columns; c->row_height=height; c->enabled=!!enabled;
    if(c->offset>limit(c))c->offset=limit(c);
    return desk_collection_refresh(c);
}
int desk_collection_refresh(struct desk_collection *c) {
    int32_t r,k; struct desk_collection_item it;
    if(!c || !c->get || c->row_height<=0)return -1;
    if(c->has_focus && !find_id_full(c,c->focus_id,0,0)) {
        c->has_focus=first_item(c,&r,&k,&it);
        if(c->has_focus) {
            c->focus_id=it.id;
            int64_t top=(int64_t)r*c->row_height;
            if(top<c->offset)c->offset=(int32_t)top;
            else if(top+c->row_height>(int64_t)c->offset+c->frame.h) {
                int64_t offset=top+c->row_height-c->frame.h;
                c->offset=offset>limit(c)?limit(c):(int32_t)offset;
            }
        }
    }
    bind_slots(c); return 0;
}
unsigned desk_collection_scroll(struct desk_collection *c,int64_t delta) {
    if(!c || c->row_height<=0)return 0;
    int64_t v=delta; if(v>INT32_MAX)v=INT32_MAX; if(v<INT32_MIN)v=INT32_MIN; v+=c->offset;
    if(v<0)v=0;
    if(v>limit(c))v=limit(c);
    if(v==c->offset)return 0;
    c->offset=(int32_t)v; bind_slots(c); return DESK_WIDGET_REDRAW;
}
int desk_collection_hit(const struct desk_collection *c,int32_t x,int32_t y) {
    if(!c || !c->enabled || !desk_widget_contains(c->frame,x,y)) return -1;
    for(int32_t i=0;i<c->used;i++) if(c->slots[i].valid && desk_widget_contains(c->slots[i].frame,x,y))return i;
    return -1;
}
int desk_collection_selected(const struct desk_collection *c,uint64_t id) {
    if(!c)return 0;
    for(int32_t i=0;i<c->selection_count;i++)if(c->selection[i]==id)return 1;
    return 0;
}
unsigned desk_collection_select(struct desk_collection *c,uint64_t id,int toggle) {
    if(!c || !c->enabled || !find_id(c,id,0,0))return 0;
    int32_t i; for(i=0;i<c->selection_count;i++)if(c->selection[i]==id)break;
    if(toggle && i<c->selection_count) { for(int32_t j=i+1;j<c->selection_count;j++)c->selection[j-1]=c->selection[j]; c->selection_count--; }
    else if(toggle) { if(c->selection_count==c->selection_capacity)return 0; c->selection[c->selection_count++]=id; }
    else { if(!c->selection_capacity)return 0; c->selection[0]=id; c->selection_count=1; }
    c->focus_id=id; c->has_focus=1; return DESK_WIDGET_REDRAW|DESK_WIDGET_CHANGED;
}
int desk_collection_forget(struct desk_collection *c,uint64_t id) {
    if(!c)return 0;
    for(int32_t i=0;i<c->selection_count;i++) if(c->selection[i]==id) {
        for(int32_t j=i+1;j<c->selection_count;j++)c->selection[j-1]=c->selection[j];
        c->selection_count--; return 1;
    }
    return 0;
}
static unsigned focus_at(struct desk_collection *c,uint64_t id,int32_t row) {
    c->focus_id=id; c->has_focus=1;
    int64_t top=(int64_t)row*c->row_height, bottom=top+c->row_height;
    if(top<c->offset)desk_collection_scroll(c,top-c->offset);
    else if(bottom>(int64_t)c->offset+c->frame.h)desk_collection_scroll(c,bottom-c->offset-c->frame.h);
    return DESK_WIDGET_REDRAW;
}
unsigned desk_collection_focus(struct desk_collection *c,uint64_t id) {
    int32_t row;
    if(!c || !find_id(c,id,&row,0))return 0;
    return focus_at(c,id,row);
}
unsigned desk_collection_key(struct desk_collection *c,const struct srv_key_event *key) {
    if(!c || !key || !c->enabled || !(key->flags&SRV_KEY_DOWN_EVENT))return 0;
    switch(key->usage) {
    case SRV_KEY_LEFT: case SRV_KEY_RIGHT: case SRV_KEY_UP: case SRV_KEY_DOWN:
    case SRV_KEY_PAGEUP: case SRV_KEY_PAGEDOWN: case SRV_KEY_HOME: case SRV_KEY_END: case SRV_KEY_SPACE: break;
    default: return 0;
    }
    int32_t r=0,k=0; struct desk_collection_item it;
    int has=c->has_focus && find_id(c,c->focus_id,&r,&k);
    if(key->usage==SRV_KEY_SPACE) return has?desk_collection_select(c,c->focus_id,(key->modifiers&SRV_KEY_CTRL)!=0):0;
    if(key->usage==SRV_KEY_HOME || key->usage==SRV_KEY_END) {
        int dir=key->usage==SRV_KEY_HOME?1:-1;
        int64_t pos=dir>0?0:(int64_t)c->rows*c->columns-1;
        int64_t max=(int64_t)c->rows*c->columns;
        while(pos>=0 && pos<max) {
            r=(int32_t)(pos/c->columns); k=(int32_t)(pos%c->columns);
            if(item_at(c,r,k,&it)&&!it.header) {
                unsigned result=focus_at(c,it.id,r);
                desk_collection_scroll(c,dir>0?-(int64_t)c->offset:(int64_t)limit(c)-c->offset);
                return result;
            }
            pos+=dir;
        }
        return 0;
    }
    if(!has) {
        if(!first_item(c,&r,&k,&it))return 0;
        return focus_at(c,it.id,r);
    }
    if(key->usage==SRV_KEY_LEFT || key->usage==SRV_KEY_RIGHT) {
        int dir=key->usage==SRV_KEY_LEFT?-1:1;
        int64_t pos=(int64_t)r*c->columns+k+dir, max=(int64_t)c->rows*c->columns;
        while(pos>=0 && pos<max) {
            r=(int32_t)(pos/c->columns); k=(int32_t)(pos%c->columns);
            if(item_at(c,r,k,&it)&&!it.header)return focus_at(c,it.id,r);
            pos+=dir;
        }
        return 0;
    }
    int dir=(key->usage==SRV_KEY_UP || key->usage==SRV_KEY_PAGEUP)?-1:1;
    int32_t jump=(key->usage==SRV_KEY_PAGEUP || key->usage==SRV_KEY_PAGEDOWN)?c->frame.h/c->row_height:1;
    if(jump<1)jump=1;
    int64_t row=(int64_t)r+dir*(int64_t)jump;
    if(row<0)row=0;
    if(row>=c->rows)row=c->rows-1;
    while(row>=0 && row<c->rows) {
        /* Prefer the same column, then the nearest preceding tile. */
        for(int32_t col=k;col>=0;col--) if(item_at(c,(int32_t)row,col,&it)&&!it.header)
            return focus_at(c,it.id,(int32_t)row);
        row+=dir;
    }
    return 0;
}
void desk_collection_draw(struct desk_canvas *canvas,const struct desk_collection *c,desk_collection_draw_fn draw,void *ctx) {
    if(!canvas || !c || !draw)return;
    struct desk_rect saved=canvas->clip; desk_clip(canvas,desk_intersect(saved,c->frame));
    for(int32_t i=0;i<c->used;i++) { const struct desk_collection_slot *s=&c->slots[i];
        struct desk_rect clip=canvas->clip; desk_clip(canvas,desk_intersect(clip,s->frame));
        draw(ctx,canvas,s,!s->item.header && desk_collection_selected(c,s->item.id),!s->item.header && c->has_focus && c->focus_id==s->item.id);
        desk_clip(canvas,clip);
    }
    desk_clip(canvas,saved);
}
