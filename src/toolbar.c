#include <srvros/desk_toolbar.h>
#include <srvros/desk_text.h>
#include <limits.h>
#include <stdint.h>

static int valid_text(const char *text,size_t capacity) {
    size_t n=0;
    while(n<capacity && text[n]) {
        unsigned c=(unsigned char)text[n];
        if(c<32 || c==127) return 0;
        n++;
    }
    return n<capacity && desk_text_utf8_valid(text,n);
}
int desk_toolbar_init(struct desk_toolbar *t,struct desk_ui *ui,
    const struct desk_menu_item *items,unsigned count,unsigned more_id) {
    if(!t || !ui || (count && !items) || count>DESK_TOOLBAR_ITEMS || !more_id ||
       ui->count>DESK_UI_MAX_CONTROLS || count+1>DESK_UI_MAX_CONTROLS-ui->count) return -1;
    for(unsigned i=0;i<count;i++) {
        const struct desk_menu_item *item=&items[i];
        if(!item->id || item->id==more_id ||
           (item->flags & ~(DESK_MENU_DISABLED|DESK_MENU_CHECKED)) || !item->label[0] ||
           !valid_text(item->label,sizeof item->label) ||
           !valid_text(item->shortcut,sizeof item->shortcut)) return -1;
        for(unsigned j=0;j<i;j++) if(item->id==items[j].id) return -1;
    }
    for(unsigned j=0;j<ui->count;j++) {
        if(ui->controls[j].id==more_id || ui->controls[j].state==&t->more) return -1;
        for(unsigned i=0;i<count;i++)
            if(ui->controls[j].id==items[i].id || ui->controls[j].state==&t->buttons[i]) return -1;
    }
    *t=(struct desk_toolbar){0};
    t->items=items;
    t->count=count;
    for(unsigned i=0;i<count;i++) {
        desk_button_centered(&t->buttons[i],1);
        desk_ui_add(ui,items[i].id,DESK_CONTROL_BUTTON,&t->buttons[i],items[i].label);
    }
    desk_button_centered(&t->more,1);
    desk_ui_add(ui,more_id,DESK_CONTROL_BUTTON,&t->more,"More");
    return 0;
}
int desk_toolbar_layout(struct desk_toolbar *t,struct desk_rect r,const struct desk_font *font,int gap) {
    int widths[DESK_TOOLBAR_ITEMS],more;
    int64_t total=0,x;
    unsigned visible;
    if(!t || !font || gap<0 || r.w<0 || r.h<=0 ||
       (int64_t)r.x+r.w>INT32_MAX || (int64_t)r.y+r.h>INT32_MAX) return -1;
    more=desk_text_width(font,"More");
    if(more<0 || more>INT_MAX-24) return -1;
    more+=24;
    for(unsigned i=0;i<t->count;i++) {
        int w=desk_text_width(font,t->items[i].label);
        if(w<0 || w>INT_MAX-24) return -1;
        widths[i]=w+24;
        total+=(int64_t)widths[i]+(i?gap:0);
    }
    visible=t->count;
    if(total>r.w) {
        if(more>r.w) return -1;
        total=0;
        visible=0;
        while(visible<t->count && total+(int64_t)widths[visible]+gap+more<=r.w) {
            total+=(int64_t)widths[visible]+gap;
            visible++;
        }
    }
    x=r.x;
    for(unsigned i=0;i<t->count;i++) {
        struct desk_rect b={0};
        if(i<visible) {
            b=(struct desk_rect){(int32_t)x,r.y,widths[i],r.h};
            x+=(int64_t)widths[i]+gap;
        }
        desk_button_configure(&t->buttons[i],b,i<visible && !(t->items[i].flags&DESK_MENU_DISABLED));
    }
    desk_button_configure(&t->more,visible<t->count?(struct desk_rect){(int32_t)x,r.y,more,r.h}:(struct desk_rect){0},visible<t->count);
    t->visible=visible;
    t->overflow_count=t->count-visible;
    t->overflow=t->overflow_count?t->items+visible:0;
    return 0;
}
