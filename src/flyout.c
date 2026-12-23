#include <srvros/desk_flyout.h>
#include <string.h>
void desk_flyout_init(struct desk_flyout *f) {
    memset(f,0,sizeof(*f));
}
void desk_flyout_cancel(struct desk_flyout *f) {
    f->depth=0;
    f->swallow_release=0;
}
int desk_flyout_active(const struct desk_flyout *f) {
    return f->depth || f->swallow_release;
}
static const struct desk_flyout_submenu *find_submenu(
    const struct desk_flyout_submenu *subs, unsigned n, uint32_t id) {
    for (unsigned i=0; i<n; i++) if (subs[i].parent_id==id) return subs+i;
    return 0;
}
/* Memoize subtree heights so shared branches are visited once. A gray node
 * signals a cycle. Height counts popup levels beginning at this definition. */
static int submenu_height(const struct desk_flyout_submenu *subs, unsigned n,
    unsigned index, unsigned char *state, unsigned char *height, unsigned depth) {
    if (depth>=DESK_FLYOUT_DEPTH) return -1;
    if (state[index]==1) return -1;
    if (state[index]==2) return height[index];
    state[index]=1;
    unsigned maximum=1;
    const struct desk_flyout_submenu *sub=&subs[index];
    for (unsigned i=0; i<sub->count; i++) {
        if (sub->items[i].flags & DESK_MENU_SEPARATOR) continue;
        const struct desk_flyout_submenu *next=find_submenu(subs,n,sub->items[i].id);
        if (!next) continue;
        int child_height=submenu_height(subs,n,(unsigned)(next-subs),state,height,depth+1);
        if (child_height<0 || child_height+1>=DESK_FLYOUT_DEPTH) return -1;
        if ((unsigned)child_height+1>maximum) maximum=(unsigned)child_height+1;
    }
    state[index]=2;
    height[index]=(unsigned char)maximum;
    return (int)maximum;
}
int desk_flyout_open(struct desk_flyout *f,const struct desk_menu_item *items,unsigned count,
    const struct desk_flyout_submenu *subs,unsigned n,int x,int y,struct desk_rect bounds,const struct desk_font *font,int keyboard) {
    if((n && !subs) || n>DESK_FLYOUT_SUBMENUS) return -1;
    for(unsigned i=0;i<n;i++) {
        if(!subs[i].parent_id || !subs[i].items || !subs[i].count || subs[i].count>DESK_POPUP_ITEMS) return -1;
        for(unsigned j=0;j<i;j++) if(subs[i].parent_id==subs[j].parent_id) return -1;
        struct desk_popup check;
        if(desk_popup_open(&check,subs[i].items,subs[i].count,x,y,bounds,font,0)) return -1;
    }
    if (!items || !count || count>DESK_POPUP_ITEMS) return -1;
    unsigned char state[DESK_FLYOUT_SUBMENUS]={0};
    unsigned char heights[DESK_FLYOUT_SUBMENUS]={0};
    for (unsigned i=0; i<n; i++) {
        if (submenu_height(subs,n,i,state,heights,1)<0) return -1;
    }
    struct desk_popup root;
    if(desk_popup_open(&root,items,count,x,y,bounds,font,keyboard)) return -1;
    desk_flyout_init(f);
    f->levels[0]=root;
    f->depth=1;
    f->submenus=subs;
    f->submenu_count=n;
    return 0;
}
static const struct desk_flyout_submenu *child(const struct desk_flyout *f,uint32_t id) {
    return find_submenu(f->submenus,f->submenu_count,id);
}
static int open_child(struct desk_flyout *f,unsigned level,int keyboard) {
    struct desk_popup *p=&f->levels[level];
    int s=p->selected;
    if(s<0 || (unsigned)s>=p->count || p->items[s].flags&(DESK_MENU_DISABLED|DESK_MENU_SEPARATOR)) return 0;
    const struct desk_flyout_submenu *sub=child(f,p->items[s].id);
    if(!sub) return 0;
    if(level+1>=DESK_FLYOUT_DEPTH) return 1;
    struct desk_rect row=desk_popup_row(p,(unsigned)s);
    int x=p->frame.x+p->frame.w;
    /* The popup width is unknown until laid out. Measure at the right edge, then
     * place to the left if the bounds forced it to overlap its parent. */
    struct desk_popup next;
    if(desk_popup_open(&next,sub->items,sub->count,x,row.y,p->bounds,p->font,keyboard)) return 1;
    if(next.frame.x<x && p->frame.x-p->bounds.x>=next.frame.w)
        desk_popup_open(&next,sub->items,sub->count,p->frame.x-next.frame.w,row.y,p->bounds,p->font,keyboard);
    p->armed=0;
    f->levels[level+1]=next;
    f->depth=level+2;
    return 1;
}
struct desk_menu_result desk_flyout_key(struct desk_flyout *f,
    const struct srv_key_event *key) {
    struct desk_menu_result r={.consumed=desk_flyout_active(f)};
    if (!f->depth) return r;
    unsigned top=f->depth-1;
    struct desk_popup *p=&f->levels[top];
    int down=(key->flags&SRV_KEY_DOWN_EVENT) && !(key->flags&SRV_KEY_CANCEL);
    int modified=key->modifiers&(SRV_KEY_CTRL|SRV_KEY_ALT|SRV_KEY_META);
    int activate=key->usage==SRV_KEY_ENTER || key->usage==SRV_KEY_SPACE;
    if (down && activate && p->selected>=0 && child(f,p->items[p->selected].id) &&
        ((key->flags&SRV_KEY_REPEAT) || modified)) return r;
    if (down && !modified) {
        if ((key->usage==SRV_KEY_RIGHT || activate) && !(key->flags&SRV_KEY_REPEAT) &&
            open_child(f,top,1)) {
            r.redraw=1;
            return r;
        }
        if (top && (key->usage==SRV_KEY_LEFT || key->usage==SRV_KEY_ESCAPE)) {
            f->depth--;
            r.redraw=1;
            return r;
        }
    }
    r=desk_popup_key(p,key);
    if (!p->opened) {
        f->depth=0;
        f->swallow_release=p->swallow_release;
    }
    return r;
}
struct desk_menu_result desk_flyout_pointer(struct desk_flyout *f,
    struct desk_widget_event e) {
    struct desk_menu_result r={.consumed=desk_flyout_active(f)};
    if (!r.consumed) return r;
    if (e.type==DESK_WIDGET_CANCEL || e.type==DESK_WIDGET_FOCUS_OUT) {
        desk_flyout_cancel(f);
        r.redraw=1;
        return r;
    }
    if (e.type!=DESK_WIDGET_POINTER) return r;
    if (f->swallow_release) {
        if (!e.down) f->swallow_release=0;
        return r;
    }
    int hit=-1;
    /* The press owner receives every drag and release, even outside a panel. */
    for (int i=(int)f->depth-1; i>=0; i--) {
        if (f->levels[i].armed || f->levels[i].scroll_capture) {
            hit=i;
            break;
        }
    }
    if (hit<0) {
        for (int i=(int)f->depth-1; i>=0; i--) {
            if (desk_widget_contains(f->levels[i].frame,e.x,e.y)) {
                hit=i;
                break;
            }
        }
    }
    if (hit<0) {
        if (e.pressed) {
            f->depth=0;
            f->swallow_release=e.down!=0;
            r.redraw=1;
        }
        return r;
    }
    struct desk_popup *p=&f->levels[hit];
    int previous=p->selected;
    r=desk_popup_pointer(p,e);
    if ((unsigned)hit+1<f->depth && p->selected!=previous) {
        f->depth=(unsigned)hit+1;
        r.redraw=1;
    }
    if (r.action) {
        uint32_t id=r.action;
        if (child(f,id)) {
            p->opened=1;
            p->selected=-1;
            for (unsigned i=0; i<p->count; i++) {
                if (p->items[i].id==id) {
                    p->selected=(int)i;
                    break;
                }
            }
            r.action=0;
            open_child(f,(unsigned)hit,0);
        } else {
            f->depth=0;
            f->swallow_release=p->swallow_release;
        }
    }
    return r;
}
struct desk_menu_result desk_flyout_scroll(struct desk_flyout *f,int64_t delta) {
    struct desk_menu_result r={.consumed=desk_flyout_active(f)};
    if (f->depth) return desk_popup_scroll(&f->levels[f->depth-1],delta);
    return r;
}
void desk_flyout_draw(struct desk_canvas *c,const struct desk_flyout *f,const struct desk_theme *t) {
    for(unsigned i=0;i<f->depth;i++) {
        const struct desk_popup *p=&f->levels[i];
        desk_popup_draw(c,p,t);
        for(unsigned j=0;j<p->count;j++) {
            if(!child(f,p->items[j].id) || (p->items[j].flags&DESK_MENU_SEPARATOR)) continue;
            struct desk_rect row=desk_popup_row(p,j), old=c->clip;
            if(row.w<18 || row.h<7) continue;
            desk_clip(c,desk_intersect(old,row));
            uint32_t color=p->items[j].flags&DESK_MENU_DISABLED?t->muted:t->text;
            /* desk_popup_draw ends the shortcut rectangle 12 pixels before
             * the row edge; the arrow starts 9 pixels before it. */
            int x=row.x+row.w-9, y=row.y+row.h/2;
            for(int k=0;k<4;k++) desk_fill(c,(struct desk_rect){x+k,y-3+k,1,7-2*k},color);
            c->clip=old;
        }
    }
}
