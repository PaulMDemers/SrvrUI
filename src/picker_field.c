#include <srvros/desk_picker_field.h>
#include <stdio.h>

enum { VALUE=1, MINUTES, CANCEL, ACCEPT };

int desk_time_of_day_valid(struct desk_time_of_day t) {
    return t.hour<24 && t.minute<60;
}

unsigned desk_picker_field_event(struct desk_picker_field *f,struct desk_widget_event e) {
    unsigned flags=desk_button_event(&f->button,e);
    if (flags&DESK_WIDGET_ACTIVATED)
        return (flags&~DESK_WIDGET_ACTIVATED)|DESK_PICKER_OPEN|DESK_WIDGET_REDRAW;
    return flags;
}

void desk_picker_field_draw(struct desk_canvas *c,const struct desk_picker_field *f,
                            const struct desk_theme *t) {
    struct desk_rect r=f->button.frame;
    desk_button_draw(c,&f->button,"",t);
    if (r.w<36 || r.h<16) return;
    uint32_t color=f->button.enabled?t->text:t->muted;
    int h=t->body->line_height;
    if (h>r.h) h=r.h;
    desk_label_draw(c,(struct desk_rect){r.x+10,r.y+(r.h-h)/2,r.w-34,h},t->body,
                    f->display?f->display:"",color);
    for (int i=0;i<5;i++)
        desk_fill(c,(struct desk_rect){r.x+r.w-19+i,r.y+r.h/2-2+i,9-2*i,1},color);
}

static int fits(struct desk_rect b) {
    return b.x>=0 && b.y>=0 && b.w>=316 && b.h>=336 &&
           (int64_t)b.x+b.w<=16384 && (int64_t)b.y+b.h<=16384;
}

int desk_picker_popup_layout(struct desk_picker_popup *p,struct desk_rect b) {
    if (!p || !p->field || !fits(b)) return -1;
    int w=b.w>416?400:b.w-16;
    int h=b.h>396?380:b.h-16;
    if (p->field->kind==DESK_PICKER_TIME) h=210;
    if (p->field->kind==DESK_PICKER_ITEM) {
        /* Include both list borders. Larger collections scroll in the capped body. */
        int natural=114+2+p->draft.choices.list.scroll.content;
        if (natural<h) h=natural;
    }
    struct desk_rect r={b.x+(b.w-w)/2,b.y+(b.h-h)/2,w,h};
    p->frame=r;
    struct desk_rect body={r.x+16,r.y+48,w-32,h-114};
    switch (p->field->kind) {
    case DESK_PICKER_ITEM:
        desk_list_configure(&p->draft.choices.list,body,1);
        break;
    case DESK_PICKER_DATE:
        desk_calendar_configure(&p->draft.calendar,body,1,0);
        break;
    case DESK_PICKER_TIME:
        for (int i=0;i<2;i++) {
            struct desk_rect step={body.x+i*(body.w+16)/2,body.y+48,(body.w-16)/2,36};
            desk_stepper_configure(&p->draft.clock[i],step,1);
        }
        break;
    }
    desk_button_configure(&p->cancel,(struct desk_rect){r.x+w-226,r.y+h-50,100,34},1);
    desk_button_configure(&p->accept,(struct desk_rect){r.x+w-116,r.y+h-50,100,34},1);
    desk_ui_layout_changed(&p->ui);
    return 0;
}

int desk_picker_popup_open(struct desk_picker_popup *p,struct desk_picker_field *f,
                           const char *title,struct desk_rect bounds) {
    if (!p || p->field || !f || !f->button.enabled || !title || !fits(bounds)) return -1;
    desk_ui_init(&p->ui);
    int selected=-1;
    switch (f->kind) {
    case DESK_PICKER_ITEM: {
        struct desk_palette *list=&p->draft.choices;
        desk_palette_init(list);
        if (desk_palette_choose(list,title,f->items,f->count)) return -1;
        for (unsigned i=0;i<f->count;i++)
            if (f->items[i].id==f->value.item) selected=(int)i;
        if (selected<0) return -1;
        desk_ui_add(&p->ui,VALUE,DESK_CONTROL_LIST,&list->list,title);
        break;
    }
    case DESK_PICKER_DATE:
        desk_calendar_init(&p->draft.calendar);
        if (desk_calendar_select(&p->draft.calendar,f->value.date)<0) return -1;
        desk_ui_add(&p->ui,VALUE,DESK_CONTROL_CALENDAR,&p->draft.calendar,title);
        break;
    case DESK_PICKER_TIME:
        if (!desk_time_of_day_valid(f->value.time)) return -1;
        for (int i=0;i<2;i++) {
            struct desk_stepper *s=&p->draft.clock[i];
            desk_stepper_init(s);
            desk_stepper_range(s,0,i?59:23,1);
            desk_stepper_set(s,i?f->value.time.minute:f->value.time.hour);
            desk_ui_add(&p->ui,i?MINUTES:VALUE,DESK_CONTROL_STEPPER,s,i?"Minute":"Hour");
        }
        break;
    default: return -1;
    }
    p->field=f;
    p->title=title;
    desk_button_centered(&p->cancel,1);
    desk_button_centered(&p->accept,1);
    desk_ui_add(&p->ui,CANCEL,DESK_CONTROL_BUTTON,&p->cancel,"Cancel");
    desk_ui_add(&p->ui,ACCEPT,DESK_CONTROL_BUTTON,&p->accept,"Choose");
    desk_picker_popup_layout(p,bounds);
    if (selected>=0) desk_list_select(&p->draft.choices.list,selected);
    return 0;
}

unsigned desk_picker_popup_update(struct desk_picker_popup *p,struct desk_action a,int cancel) {
    if (!p || !p->field) return 0;
    struct desk_picker_field *f=p->field;
    unsigned result=DESK_WIDGET_REDRAW;
    if (!cancel && f->button.enabled) {
        if (!(a.flags&DESK_WIDGET_ACTIVATED)) return a.flags&DESK_WIDGET_REDRAW;
        if (a.id!=CANCEL) {
            if (a.id!=ACCEPT && !(a.id==VALUE && f->kind!=DESK_PICKER_TIME)) return result;
            int changed=0;
            switch (f->kind) {
            case DESK_PICKER_ITEM: {
                const struct desk_list *l=&p->draft.choices.list;
                if (l->selected<0 || l->selected>=l->count) return result;
                uint64_t id=l->items[l->selected].id;
                changed=id!=f->value.item;
                f->value.item=id;
                break;
            }
            case DESK_PICKER_DATE: {
                struct desk_date d=p->draft.calendar.selected,old=f->value.date;
                changed=d.year!=old.year || d.month!=old.month || d.day!=old.day;
                f->value.date=d;
                break;
            }
            case DESK_PICKER_TIME: {
                struct desk_time_of_day t={(unsigned)p->draft.clock[0].value,
                                           (unsigned)p->draft.clock[1].value};
                changed=t.hour!=f->value.time.hour || t.minute!=f->value.time.minute;
                f->value.time=t;
                break;
            }
            }
            result|=DESK_WIDGET_ACTIVATED;
            if (changed) result|=DESK_WIDGET_CHANGED;
        }
    }
    desk_ui_window_focus(&p->ui,0);
    p->field=NULL;
    return result;
}

void desk_picker_popup_draw(struct desk_canvas *c,const struct desk_picker_popup *p,
                            const struct desk_theme *t) {
    if (!p->field) return;
    struct desk_rect r=p->frame;
    desk_fill(c,(struct desk_rect){r.x+3,r.y+4,r.w,r.h},desk_theme_shadow(t));
    desk_theme_panel(c,r,t,0,0);
    desk_fill(c,desk_widget_inset(r,2),t->surface);
    desk_label_draw(c,(struct desk_rect){r.x+16,r.y+12,r.w-32,30},t->heading,p->title,t->text);
    if (p->field->kind==DESK_PICKER_TIME) {
        for (int i=0;i<2;i++) {
            const struct desk_stepper *step=&p->draft.clock[i];
            char label[32];
            snprintf(label,sizeof(label),"%s  %02d",i?"Minute":"Hour",step->value);
            struct desk_rect s=step->frame;
            desk_label_draw(c,(struct desk_rect){s.x,s.y-34,s.w,28},t->body,label,t->text);
        }
    }
    desk_ui_draw(c,&p->ui,t);
}
