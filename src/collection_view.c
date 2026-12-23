#include <srvros/desk_collection_view.h>
#include <limits.h>

static unsigned cancel(struct desk_collection_view *v) {
    v->captured=v->on_action=v->on_item=v->bar.dragging=0;
    return desk_gesture_cancel(&v->gesture).flags ? DESK_WIDGET_REDRAW : 0;
}
static void sync_scroll(struct desk_collection_view *v) {
    v->bar.offset=v->collection.offset;
    v->generation=v->collection.generation;
}
int desk_collection_view_configure(struct desk_collection_view *v,struct desk_rect frame,
                                   int32_t rows,int32_t columns,int32_t height,int enabled) {
    if(!v || frame.w<=18 || frame.h<=2 || (int64_t)frame.x+frame.w>INT_MAX ||
       (int64_t)frame.y+frame.h>INT_MAX) return -1;
    struct desk_rect r={frame.x+1,frame.y+1,frame.w-18,frame.h-2};
    if(desk_collection_configure(&v->collection,r,rows,columns,height,enabled)) return -1;
    cancel(v);
    v->frame=frame;
    desk_scrollbar_configure(&v->bar,(struct desk_rect){r.x+r.w,r.y,16,r.h},rows*height,r.h);
    sync_scroll(v);
    return 0;
}
unsigned desk_collection_view_scroll(struct desk_collection_view *v,int32_t delta) {
    if(!v->collection.enabled || !delta) return 0;
    unsigned flags=cancel(v);
    flags|=desk_collection_scroll(&v->collection,delta);
    sync_scroll(v);
    return flags;
}
static struct desk_rect action_frame(struct desk_rect r) {
    if(r.w>DESK_GESTURE_REVEAL_EXTENT) {
        r.x+=r.w-DESK_GESTURE_REVEAL_EXTENT;
        r.w=DESK_GESTURE_REVEAL_EXTENT;
    }
    return r;
}
static struct desk_rect refresh_frame(const struct desk_collection *c) {
    struct desk_rect r=c->frame;
    int height=c->row_height<32?32:c->row_height;
    if(height>64) height=64;
    if(r.h>height) r.h=height;
    return r;
}
static unsigned activate(struct desk_collection_view *v,uint64_t id,unsigned flag) {
    v->action_id=id;
    return cancel(v)|flag|DESK_WIDGET_REDRAW;
}
unsigned desk_collection_view_event(struct desk_collection_view *v,struct desk_widget_event e) {
    struct desk_collection *c=&v->collection;
    struct desk_gesture *g=&v->gesture;
    if(e.type==DESK_WIDGET_CANCEL) return cancel(v);
    if(e.type==DESK_WIDGET_FOCUS_OUT || e.type==DESK_WIDGET_FOCUS_IN) {
        v->focused=e.type==DESK_WIDGET_FOCUS_IN;
        if(!v->focused) cancel(v);
        else if(!c->has_focus && c->enabled && c->used) {
            for(int i=0;i<c->used;i++) if(!c->slots[i].item.header) {
                c->has_focus=1;
                c->focus_id=c->slots[i].item.id;
                break;
            }
        }
        return DESK_WIDGET_REDRAW;
    }
    if(!c->enabled || e.type!=DESK_WIDGET_POINTER) return 0;
    /* A model refresh, sort or owner-driven scroll invalidates the press.
     * Only scrolls performed below may advance a live gesture's generation. */
    unsigned flags=0;
    if(v->generation!=c->generation) {
        flags=cancel(v);
        sync_scroll(v);
    }
    if(v->bar.dragging || (e.pressed && desk_widget_contains(v->bar.track,e.x,e.y))) {
        if(e.pressed) flags|=cancel(v);
        if(desk_scrollbar_event(&v->bar,e)&DESK_WIDGET_CHANGED)
            flags|=desk_collection_scroll(c,(int64_t)v->bar.offset-c->offset);
        v->captured=v->bar.dragging;
        sync_scroll(v);
        return flags;
    }
    if(g->busy && e.pressed && desk_widget_contains(refresh_frame(c),e.x,e.y))
        return flags|cancel(v);
    int i=desk_collection_hit(c,e.x,e.y);
    const struct desk_collection_slot *s=i>=0?&c->slots[i]:0;
    int item=s && !s->item.header;
    if(e.pressed && e.down && desk_widget_contains(c->frame,e.x,e.y)) {
        if(!item || (g->revealed && g->revealed_id!=s->item.id)) flags|=cancel(v);
        v->on_item=item;
        v->on_action=item && g->revealed && desk_widget_contains(action_frame(s->frame),e.x,e.y);
        desk_gesture_begin(g,item?s->item.id:0,e.x,e.y,v->refresh_enabled && !c->offset);
        return flags|(v->on_action?DESK_WIDGET_REDRAW:0);
    }
    if(!g->active) return flags;
    struct desk_gesture_result r=e.down?desk_gesture_move(g,e.x,e.y):desk_gesture_end(g,e.x,e.y);
    v->captured=!!(r.flags&DESK_GESTURE_CAPTURE);
    if(v->captured || (r.flags&DESK_GESTURE_REVEAL)) v->on_action=0;
    if(r.flags&DESK_GESTURE_CHANGED) flags|=DESK_WIDGET_REDRAW;
    if(r.flags&DESK_GESTURE_SCROLL) {
        flags|=desk_collection_scroll(c,r.scroll_delta);
        sync_scroll(v);
    }
    if(r.flags&DESK_GESTURE_REFRESH) flags|=DESK_COLLECTION_REFRESH|DESK_WIDGET_REDRAW;
    if((r.flags&DESK_GESTURE_REVEAL) && (!v->on_item || !v->action_label)) flags|=cancel(v);
    if(r.flags&DESK_GESTURE_TAP) {
        if(item && v->on_item && s->item.id==r.item_id) {
            if(v->on_action && g->revealed && desk_widget_contains(action_frame(s->frame),e.x,e.y))
                return activate(v,r.item_id,DESK_COLLECTION_ACTION);
            if(!g->revealed) flags|=desk_collection_select(c,r.item_id,v->multiple);
        }
        flags|=cancel(v);
    }
    return flags;
}
unsigned desk_collection_view_key(struct desk_collection_view *v,const struct srv_key_event *k) {
    struct desk_collection *c=&v->collection;
    struct desk_gesture *g=&v->gesture;
    if(k->flags&SRV_KEY_CANCEL) return cancel(v);
    if(!c->enabled || !v->focused || !(k->flags&SRV_KEY_DOWN_EVENT)) return 0;
    unsigned flags=0;
    if(v->generation!=c->generation || g->active) {
        int invalidated=g->active || g->revealed;
        flags=cancel(v);
        sync_scroll(v);
        if(invalidated && (k->usage==SRV_KEY_ENTER || k->usage==SRV_KEY_SPACE)) return flags;
    }
    if(k->modifiers&(SRV_KEY_CTRL|SRV_KEY_META|SRV_KEY_ALT)) return flags;
    if(k->usage==SRV_KEY_ESCAPE) return flags|cancel(v);
    if(k->usage==SRV_KEY_ENTER || k->usage==SRV_KEY_SPACE || k->usage==SRV_KEY_F5 ||
       k->usage==SRV_KEY_F10) {
        if(k->flags&SRV_KEY_REPEAT) return flags;
        if(k->usage==SRV_KEY_F5 && v->refresh_enabled) {
            unsigned result=desk_gesture_key_refresh(g).flags;
            if(result&DESK_GESTURE_CHANGED) flags|=DESK_WIDGET_REDRAW;
            if(result&DESK_GESTURE_REFRESH) flags|=DESK_COLLECTION_REFRESH|DESK_WIDGET_REDRAW;
            return flags;
        }
        if((k->usage==SRV_KEY_ENTER || k->usage==SRV_KEY_SPACE) && g->revealed)
            return activate(v,g->revealed_id,DESK_COLLECTION_ACTION);
        if(!c->has_focus) return flags;
        if(k->usage==SRV_KEY_ENTER) return activate(v,c->focus_id,DESK_WIDGET_ACTIVATED);
        if(k->usage==SRV_KEY_SPACE) return flags|desk_collection_select(c,c->focus_id,v->multiple);
        if(k->usage==SRV_KEY_F10 && (k->modifiers&SRV_KEY_SHIFT) && v->action_label) {
            desk_collection_focus(c,c->focus_id);
            sync_scroll(v);
            desk_gesture_key_reveal(g,c->focus_id);
            return DESK_WIDGET_REDRAW;
        }
        return flags;
    }
    unsigned move=desk_collection_key(c,k);
    if(move) flags|=cancel(v);
    sync_scroll(v);
    return flags|move;
}
struct paint_context {
    const struct desk_collection_view *view;
    const struct desk_theme *theme;
};
static void paint_item(void *ctx,struct desk_canvas *canvas,const struct desk_collection_slot *slot,
                       int selected,int focused) {
    const struct paint_context *p=ctx;
    const struct desk_collection_view *v=p->view;
    const struct desk_gesture *g=&v->gesture;
    struct desk_collection_slot copy=*slot;
    int sliding=v->generation==v->collection.generation && v->action_label && !slot->item.header &&
        g->offset<0 && (g->active ? v->on_item && slot->item.id==g->item_id :
                                     g->revealed && slot->item.id==g->revealed_id);
    if(sliding) {
        struct desk_rect a=action_frame(slot->frame);
        struct desk_button button={.frame=a,.enabled=1,.centered=1,.armed=v->on_action,.inside=1};
        desk_button_draw(canvas,&button,v->action_label,p->theme);
        int dx=g->offset < -a.w ? -a.w : g->offset;
        if((int64_t)copy.frame.x+dx<INT32_MIN) return;
        copy.frame.x+=dx;
        desk_clip(canvas,desk_intersect(canvas->clip,copy.frame));
        desk_fill(canvas,copy.frame,desk_theme_field(p->theme));
    }
    if(v->draw) v->draw(v->collection.context,canvas,sliding?&copy:slot,selected,focused && v->focused);
}
void desk_collection_view_draw(struct desk_canvas *canvas,const struct desk_collection_view *v,
                               const struct desk_theme *t) {
    struct paint_context p={v,t};
    desk_theme_field_draw(canvas,v->frame,t,v->focused);
    desk_collection_draw(canvas,&v->collection,paint_item,&p);
    struct desk_scrollbar bar=v->bar;
    bar.offset=v->collection.offset;
    desk_scrollbar_draw(canvas,&bar,t);
    const struct desk_gesture *g=&v->gesture;
    if(g->busy || g->pull) {
        struct desk_rect r=refresh_frame(&v->collection);
        desk_fill(canvas,r,t->selected);
        if(r.h>t->body->line_height) {
            r.y+=(r.h-t->body->line_height)/2;
            r.h=t->body->line_height;
        }
        if(r.w>24) { r.x+=12; r.w-=24; }
        desk_label_ellipsis(canvas,r,t->body,
            g->busy?"Refreshing...":g->pull>=DESK_GESTURE_REFRESH_THRESHOLD?
                "Release to refresh":"Pull to refresh",t->text);
    }
}
