#include <srvros/desk_ui.h>
#include <srvros/desk_content.h>
#include <srvros/desk_picker_field.h>

static int enabled(const struct desk_control *c) {
    switch(c->kind) {
    case DESK_CONTROL_BUTTON: return ((struct desk_button *)c->state)->enabled;
    case DESK_CONTROL_EDIT: return ((struct desk_edit *)c->state)->enabled;
    case DESK_CONTROL_LIST: return ((struct desk_list *)c->state)->enabled;
    case DESK_CONTROL_CHECK: return ((struct desk_check *)c->state)->button.enabled;
    case DESK_CONTROL_TABLE: return ((struct desk_table *)c->state)->body.enabled;
    case DESK_CONTROL_CALENDAR: return ((struct desk_calendar *)c->state)->enabled;
    case DESK_CONTROL_TABS: return ((struct desk_tabs *)c->state)->enabled;
    case DESK_CONTROL_IMAGE: return ((struct desk_image *)c->state)->enabled;
    case DESK_CONTROL_DOCUMENT: return ((struct desk_document *)c->state)->enabled;
    case DESK_CONTROL_PROPERTIES: return ((struct desk_properties *)c->state)->enabled;
    case DESK_CONTROL_SLIDER: return ((struct desk_slider *)c->state)->enabled;
    case DESK_CONTROL_PAINT: return ((struct desk_paint *)c->state)->view.enabled;
    case DESK_CONTROL_SWITCH: return ((struct desk_switch *)c->state)->check.button.enabled;
    case DESK_CONTROL_STEPPER: return ((struct desk_stepper *)c->state)->enabled;
    case DESK_CONTROL_IMAGE_BUTTON: return ((struct desk_image_button *)c->state)->button.enabled;
    case DESK_CONTROL_PICKER_FIELD: return ((struct desk_picker_field *)c->state)->button.enabled;
    case DESK_CONTROL_COLLECTION: return ((struct desk_collection_view *)c->state)->collection.enabled;
    case DESK_CONTROL_CAROUSEL: return ((struct desk_carousel *)c->state)->enabled;
    }
    return 0;
}
static struct desk_rect frame(const struct desk_control *c) {
    switch(c->kind) {
    case DESK_CONTROL_BUTTON: return ((struct desk_button *)c->state)->frame;
    case DESK_CONTROL_EDIT: return ((struct desk_edit *)c->state)->frame;
    case DESK_CONTROL_LIST: return ((struct desk_list *)c->state)->frame;
    case DESK_CONTROL_CHECK: return ((struct desk_check *)c->state)->button.frame;
    case DESK_CONTROL_TABLE: return ((struct desk_table *)c->state)->frame;
    case DESK_CONTROL_CALENDAR: return ((struct desk_calendar *)c->state)->frame;
    case DESK_CONTROL_TABS: return ((struct desk_tabs *)c->state)->frame;
    case DESK_CONTROL_IMAGE: return ((struct desk_image *)c->state)->frame;
    case DESK_CONTROL_DOCUMENT: return ((struct desk_document *)c->state)->frame;
    case DESK_CONTROL_PROPERTIES: return ((struct desk_properties *)c->state)->frame;
    case DESK_CONTROL_SLIDER: return ((struct desk_slider *)c->state)->frame;
    case DESK_CONTROL_PAINT: return ((struct desk_paint *)c->state)->view.frame;
    case DESK_CONTROL_SWITCH: return ((struct desk_switch *)c->state)->check.button.frame;
    case DESK_CONTROL_STEPPER: return ((struct desk_stepper *)c->state)->frame;
    case DESK_CONTROL_IMAGE_BUTTON: return ((struct desk_image_button *)c->state)->button.frame;
    case DESK_CONTROL_PICKER_FIELD: return ((struct desk_picker_field *)c->state)->button.frame;
    case DESK_CONTROL_COLLECTION: return ((struct desk_collection_view *)c->state)->frame;
    case DESK_CONTROL_CAROUSEL: return ((struct desk_carousel *)c->state)->frame;
    }
    return (struct desk_rect){0};
}
static unsigned event(struct desk_control *c,struct desk_widget_event e,uint64_t time_us) {
    switch(c->kind) {
    case DESK_CONTROL_BUTTON: return desk_button_event(c->state,e);
    case DESK_CONTROL_EDIT: return desk_edit_event(c->state,e);
    case DESK_CONTROL_LIST: return desk_list_event(c->state,e,time_us);
    case DESK_CONTROL_CHECK: return desk_check_event(c->state,e);
    case DESK_CONTROL_TABLE: return desk_table_event(c->state,e,time_us);
    case DESK_CONTROL_CALENDAR: return desk_calendar_event(c->state,e);
    case DESK_CONTROL_TABS: return desk_tabs_event(c->state,e);
    case DESK_CONTROL_IMAGE: return desk_image_event(c->state,e);
    case DESK_CONTROL_DOCUMENT: return desk_document_event(c->state,e);
    case DESK_CONTROL_PROPERTIES: return desk_properties_event(c->state,e);
    case DESK_CONTROL_SLIDER: return desk_slider_event(c->state,e);
    case DESK_CONTROL_PAINT: return desk_paint_event(c->state,e);
    case DESK_CONTROL_SWITCH: return desk_switch_event(c->state,e);
    case DESK_CONTROL_STEPPER: return desk_stepper_event(c->state,e);
    case DESK_CONTROL_IMAGE_BUTTON: return desk_button_event(&((struct desk_image_button *)c->state)->button,e);
    case DESK_CONTROL_PICKER_FIELD: return desk_picker_field_event(c->state,e);
    case DESK_CONTROL_COLLECTION: return desk_collection_view_event(c->state,e);
    case DESK_CONTROL_CAROUSEL: return desk_carousel_event(c->state,e);
    }
    return 0;
}
void desk_ui_init(struct desk_ui *ui) { *ui=(struct desk_ui){.focus=-1,.capture=-1,.pending=-1,.active=1}; }
int desk_ui_add(struct desk_ui *ui,unsigned id,enum desk_control_kind kind,void *state,const char *label) {
    if(!id || !state || kind<DESK_CONTROL_BUTTON || kind>DESK_CONTROL_CAROUSEL || ui->count>=DESK_UI_MAX_CONTROLS) return -1;
    for(unsigned i=0;i<ui->count;i++) if(ui->controls[i].id==id || ui->controls[i].state==state) return -1;
    ui->controls[ui->count++]=(struct desk_control){id,kind,state,label?label:""};return 0;
}
static unsigned cancel(struct desk_ui *ui) {
    unsigned result=0;
    if (desk_ui_flyout_active(ui)) {
        desk_flyout_cancel(ui->flyout);
        result|=DESK_WIDGET_REDRAW;
    }
    if (ui->viewport) ui->viewport->vertical.dragging=ui->viewport->horizontal.dragging=0;
    if(ui->capture>=0) result|=event(&ui->controls[ui->capture],(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0);
    if(ui->pending>=0) result|=event(&ui->controls[ui->pending],(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0);
    ui->pending=-1;
    ui->capture=-1;return result;
}
void desk_ui_set_viewport(struct desk_ui *ui,struct desk_viewport *viewport) {
    cancel(ui);
    ui->viewport=viewport;
}
void desk_ui_set_flyout(struct desk_ui *ui,struct desk_flyout *flyout) {
    cancel(ui);
    ui->flyout=flyout;
}
int desk_ui_flyout_active(const struct desk_ui *ui) {
    return ui->flyout && desk_flyout_active(ui->flyout);
}
static struct desk_action menu_action(struct desk_menu_result m) {
    return (struct desk_action){m.action,(m.redraw?DESK_WIDGET_REDRAW:0) |
                                        (m.action?DESK_WIDGET_ACTIVATED:0)};
}
int desk_ui_captured(const struct desk_ui *ui) {
    if (desk_ui_flyout_active(ui)) {
        const struct desk_flyout *f=ui->flyout;
        for (unsigned i=0;i<f->depth;i++)
            if (f->levels[i].armed || f->levels[i].scroll_capture) return 1;
        return f->swallow_release;
    }
    return ui->capture>=0 || (ui->viewport &&
        (ui->viewport->vertical.dragging || ui->viewport->horizontal.dragging));
}
static unsigned reveal(struct desk_ui *ui) {
    return ui->viewport && ui->focus>=0 ?
        desk_viewport_reveal(ui->viewport,frame(&ui->controls[ui->focus])) : 0;
}
static unsigned focus_index(struct desk_ui *ui,int index) {
    if(index==ui->focus) return 0;
    unsigned result=cancel(ui);
    if(ui->focus>=0) result|=event(&ui->controls[ui->focus],(struct desk_widget_event){.type=DESK_WIDGET_FOCUS_OUT},0);
    ui->focus=index;
    if(index>=0 && ui->active) result|=event(&ui->controls[index],(struct desk_widget_event){.type=DESK_WIDGET_FOCUS_IN},0);
    return result;
}
unsigned desk_ui_focus(struct desk_ui *ui,unsigned id) {
    if(!id) return focus_index(ui,-1);
    for(unsigned i=0;i<ui->count;i++) if(ui->controls[i].id==id && enabled(&ui->controls[i])) {
        unsigned flags=focus_index(ui,i);
        return flags|reveal(ui);
    }
    return 0;
}
unsigned desk_ui_window_focus(struct desk_ui *ui,int active) {
    active=active!=0;if(active==ui->active) return 0;
    unsigned result=cancel(ui);ui->active=active;
    if(ui->focus>=0) result|=event(&ui->controls[ui->focus],(struct desk_widget_event){.type=active?DESK_WIDGET_FOCUS_IN:DESK_WIDGET_FOCUS_OUT},0);
    return result;
}
static unsigned step(struct desk_ui *ui,int reverse) {
    if(!ui->count) return focus_index(ui,-1);
    int index=ui->focus;
    if(index<0) index=reverse?0:-1;
    for(unsigned n=0;n<ui->count;n++) {
        index=(index+(reverse?(int)ui->count-1:1))%(int)ui->count;
        if(enabled(&ui->controls[index])) return focus_index(ui,index);
    }
    return focus_index(ui,-1);
}
unsigned desk_ui_layout_changed(struct desk_ui *ui) {
    unsigned result=cancel(ui);
    if(ui->focus<0 || !enabled(&ui->controls[ui->focus])) result|=step(ui,0);
    return result|DESK_WIDGET_REDRAW|reveal(ui);
}
static int hit(const struct desk_ui *ui,int32_t x,int32_t y) {
    for(int i=(int)ui->count-1;i>=0;i--)
        if(enabled(&ui->controls[i]) && desk_widget_contains(frame(&ui->controls[i]),x,y)) return i;
    return -1;
}
struct desk_action desk_ui_pointer(struct desk_ui *ui,struct desk_widget_event e,uint64_t time_us) {
    struct desk_action result={0};
    if(e.type==DESK_WIDGET_CANCEL) { result.flags=cancel(ui);return result; }
    if(!ui->active || e.type!=DESK_WIDGET_POINTER) return result;
    if(desk_ui_flyout_active(ui)) return menu_action(desk_flyout_pointer(ui->flyout,e));
    struct desk_viewport *v=ui->viewport;
    int outside=v && !desk_widget_contains(v->clip,e.x,e.y);
    if (e.pressed) result.flags|=cancel(ui);
    if (v && (outside || v->vertical.dragging || v->horizontal.dragging) && ui->capture<0 && ui->pending<0) {
        struct desk_scrollbar *bar=v->vertical.dragging ||
            (!v->horizontal.dragging && desk_widget_contains(v->vertical.track,e.x,e.y)) ?
            &v->vertical : &v->horizontal;
        if (desk_scrollbar_event(bar,e)&DESK_WIDGET_CHANGED)
            result.flags|=DESK_WIDGET_REDRAW|DESK_UI_SCROLLED;
        return result;
    }
    if(e.pressed) {
        int i=e.down?hit(ui,e.x,e.y):-1;
        result.flags|=focus_index(ui,i);
        if(i>=0 && (ui->controls[i].kind==DESK_CONTROL_COLLECTION ||
                    ui->controls[i].kind==DESK_CONTROL_CAROUSEL)) ui->pending=i;
        else ui->capture=i;
    }
    int target=ui->pending>=0?ui->pending:ui->capture;
    if(target>=0) {
        struct desk_control *c=&ui->controls[target];
        /* A drag may leave the clip and re-enter. Never activate a hidden
         * portion of a control on release. */
        if (outside && !e.down && desk_widget_contains(frame(c),e.x,e.y))
            e.type=DESK_WIDGET_CANCEL;
        result.id=c->id;result.flags|=event(c,e,time_us);
        if(c->kind==DESK_CONTROL_COLLECTION || c->kind==DESK_CONTROL_CAROUSEL) {
            int carousel=c->kind==DESK_CONTROL_CAROUSEL;
            const struct desk_carousel *p=c->state;
            const struct desk_collection_view *list=c->state;
            int captured=carousel?p->dragging:list->captured;
            int pending=carousel?p->pending:list->gesture.active;
            ui->capture=captured?target:-1;
            ui->pending=pending && !captured?target:-1;
        }
    }
    if(!e.down) ui->capture=ui->pending=-1;
    return result;
}
struct desk_action desk_ui_key(struct desk_ui *ui,const struct srv_key_event *key) {
    struct desk_action result={0};
    if(key->flags&SRV_KEY_CANCEL) { result.flags=cancel(ui);return result; }
    if(!ui->active) return result;
    if(desk_ui_flyout_active(ui)) return menu_action(desk_flyout_key(ui->flyout,key));
    if((key->flags&SRV_KEY_DOWN_EVENT) && key->usage==SRV_KEY_TAB &&
       !(key->modifiers&(SRV_KEY_CTRL|SRV_KEY_ALT|SRV_KEY_META))) {
        result.flags=cancel(ui);
        result.flags|=step(ui,(key->modifiers&SRV_KEY_SHIFT)!=0);
        result.flags|=reveal(ui);
        return result;
    }
    if(ui->focus<0 || !enabled(&ui->controls[ui->focus])) result.flags|=desk_ui_layout_changed(ui);
    if(ui->focus<0) return result;
    struct desk_control *c=&ui->controls[ui->focus];result.id=c->id;
    if((key->flags&SRV_KEY_DOWN_EVENT) && (ui->pending>=0 ||
       (ui->capture>=0 && (c->kind==DESK_CONTROL_CAROUSEL || c->kind==DESK_CONTROL_COLLECTION)))) {
        result.flags|=cancel(ui);
        if(key->usage==SRV_KEY_ENTER || key->usage==SRV_KEY_SPACE) return result;
    }
    switch(c->kind) {
    case DESK_CONTROL_CHECK:
    case DESK_CONTROL_IMAGE_BUTTON:
    case DESK_CONTROL_PICKER_FIELD:
    case DESK_CONTROL_BUTTON:
        if((key->flags&SRV_KEY_DOWN_EVENT) && !(key->flags&SRV_KEY_REPEAT) &&
           (key->usage==SRV_KEY_ENTER || key->usage==SRV_KEY_SPACE) &&
           !(key->modifiers&(SRV_KEY_CTRL|SRV_KEY_ALT|SRV_KEY_META)))
            result.flags|=event(c,(struct desk_widget_event){.type=DESK_WIDGET_ACTIVATE},0);
        break;
    case DESK_CONTROL_EDIT: result.flags|=desk_edit_key(c->state,key);break;
    case DESK_CONTROL_LIST: result.flags|=desk_list_key(c->state,key);break;
    case DESK_CONTROL_TABLE: result.flags|=desk_table_key(c->state,key);break;
    case DESK_CONTROL_CALENDAR: result.flags|=desk_calendar_key(c->state,key);break;
    case DESK_CONTROL_TABS: result.flags|=desk_tabs_key(c->state,key);break;
    case DESK_CONTROL_IMAGE: result.flags|=desk_image_key(c->state,key);break;
    case DESK_CONTROL_DOCUMENT: result.flags|=desk_document_key(c->state,key);break;
    case DESK_CONTROL_PROPERTIES: result.flags|=desk_properties_key(c->state,key);break;
    case DESK_CONTROL_SLIDER: result.flags|=desk_slider_key(c->state,key);break;
    case DESK_CONTROL_PAINT: result.flags|=desk_paint_key(c->state,key);break;
    case DESK_CONTROL_SWITCH: result.flags|=desk_switch_key(c->state,key);break;
    case DESK_CONTROL_STEPPER: result.flags|=desk_stepper_key(c->state,key);break;
    case DESK_CONTROL_COLLECTION: result.flags|=desk_collection_view_key(c->state,key);break;
    case DESK_CONTROL_CAROUSEL: result.flags|=desk_carousel_key(c->state,key);break;
    }
    return result;
}
/* Widget flags alone cannot tell how much wheel motion reached a limit. */
static void offsets(const struct desk_control *c,int32_t *x,int32_t *y) {
    *x=*y=0;
    switch (c->kind) {
    case DESK_CONTROL_EDIT: {
        const struct desk_edit *e=c->state;
        *x=e->scroll_x; *y=e->scroll_y; break;
    }
    case DESK_CONTROL_LIST: *y=((struct desk_list *)c->state)->scroll.offset; break;
    case DESK_CONTROL_COLLECTION: *y=((struct desk_collection_view *)c->state)->collection.offset; break;
    case DESK_CONTROL_TABLE: *y=((struct desk_table *)c->state)->body.scroll.offset; break;
    case DESK_CONTROL_DOCUMENT: *y=((struct desk_document *)c->state)->scroll.offset; break;
    case DESK_CONTROL_PROPERTIES: *y=((struct desk_properties *)c->state)->scroll.offset; break;
    case DESK_CONTROL_PAINT:
    case DESK_CONTROL_IMAGE: {
        const struct desk_image *v=c->kind==DESK_CONTROL_PAINT ?
            &((struct desk_paint *)c->state)->view : c->state;
        *x=v->offset_x; *y=v->offset_y; break;
    }
    default: break;
    }
}
struct desk_action desk_ui_scroll(struct desk_ui *ui,int32_t x,int32_t y,int32_t dx,int32_t dy) {
    struct desk_action result={0};
    if(desk_ui_flyout_active(ui))
        return ui->active?menu_action(desk_flyout_scroll(ui->flyout,dy)):result;
    struct desk_viewport *v=ui->viewport;
    if(desk_ui_captured(ui) || (v && (!ui->active || !desk_widget_contains(v->bounds,x,y)))) return result;
    if(ui->pending>=0) result.flags|=cancel(ui);
    int i=v && !desk_widget_contains(v->clip,x,y) ? -1 : hit(ui,x,y);
    if(i<0) {
        if(v) result.flags=desk_viewport_scroll(v,dx,dy);
        return result;
    }
    struct desk_control *c=&ui->controls[i];result.id=c->id;
    int32_t old_x=0,old_y=0;
    if(v) offsets(c,&old_x,&old_y);
    if(c->kind==DESK_CONTROL_EDIT) result.flags=desk_edit_scroll(c->state,dx,dy);
    if(c->kind==DESK_CONTROL_LIST) result.flags=desk_list_scroll(c->state,dy);
    if(c->kind==DESK_CONTROL_COLLECTION) result.flags|=desk_collection_view_scroll(c->state,dy);
    if(c->kind==DESK_CONTROL_TABLE) result.flags=desk_table_scroll(c->state,dy);
    if(c->kind==DESK_CONTROL_IMAGE) result.flags=desk_image_scroll(c->state,dx,dy);
    if(c->kind==DESK_CONTROL_PAINT) result.flags=desk_paint_scroll(c->state,dx,dy);
    if(c->kind==DESK_CONTROL_DOCUMENT) result.flags=desk_document_scroll(c->state,dy);
    if(c->kind==DESK_CONTROL_PROPERTIES) result.flags=desk_properties_scroll(c->state,dy);
    if(v) {
        int32_t new_x,new_y;
        offsets(c,&new_x,&new_y);
        result.flags|=desk_viewport_scroll(v,(int64_t)dx+old_x-new_x,(int64_t)dy+old_y-new_y);
    }
    return result;
}
void desk_ui_draw(struct desk_canvas *canvas,const struct desk_ui *ui,const struct desk_theme *theme) {
    const struct desk_viewport *v=ui->viewport;
    struct desk_rect saved=canvas->clip;
    if(v) desk_clip(canvas,desk_intersect(saved,v->clip));
    for(unsigned i=0;i<ui->count;i++) {
        const struct desk_control *c=&ui->controls[i];
        if(v && !desk_intersect(canvas->clip,frame(c)).w) continue;
        switch(c->kind) {
        case DESK_CONTROL_BUTTON: desk_button_draw(canvas,c->state,c->label,theme);break;
        case DESK_CONTROL_EDIT: desk_edit_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_LIST: desk_list_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_CHECK: desk_check_draw(canvas,c->state,c->label,theme);break;
        case DESK_CONTROL_TABLE: desk_table_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_CALENDAR: desk_calendar_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_TABS: desk_tabs_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_IMAGE: desk_image_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_DOCUMENT: desk_document_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_PROPERTIES: desk_properties_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_SLIDER: desk_slider_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_PAINT: desk_paint_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_SWITCH: desk_switch_draw(canvas,c->state,c->label,theme);break;
        case DESK_CONTROL_STEPPER: desk_stepper_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_IMAGE_BUTTON: desk_image_button_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_PICKER_FIELD: desk_picker_field_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_COLLECTION: desk_collection_view_draw(canvas,c->state,theme);break;
        case DESK_CONTROL_CAROUSEL: desk_carousel_draw(canvas,c->state,theme);break;
        }
    }
    if(v) {
        canvas->clip=saved;
        if(v->horizontal.track.h) desk_scrollbar_draw(canvas,&v->horizontal,theme);
        if(v->vertical.track.w) desk_scrollbar_draw(canvas,&v->vertical,theme);
    }
    if(desk_ui_flyout_active(ui)) desk_flyout_draw(canvas,ui->flyout,theme);
}
