#include <srvros/desk_semantics.h>
#include <srvros/desk_picker_field.h>
#include <srvros/desk_content.h>
#include <string.h>

int desk_semantics_indicator(const char *name,struct desk_semantics *out) {
    struct desk_semantics s;
    if (!out) return 0;
    memset(&s,0,sizeof s);
    s.role=DESK_SEM_INDICATOR;
    s.name=name;
    s.enabled=1;
    *out=s;
    return 1;
}

int desk_semantics_query(const struct desk_control *c,struct desk_semantics *out) {
    struct desk_semantics s;
    const struct desk_button *b=0;
    if (!c || !c->state || !out) return 0;
    memset(&s,0,sizeof s);
    s.name=c->label;
    switch(c->kind) {
    case DESK_CONTROL_BUTTON:
        s.role=DESK_SEM_BUTTON;
        b=c->state;
        s.actions=DESK_SEM_ACTIVATE;
        break;
    case DESK_CONTROL_IMAGE_BUTTON:
        s.role=DESK_SEM_BUTTON;
        b=&((const struct desk_image_button *)c->state)->button;
        s.actions=DESK_SEM_ACTIVATE;
        break;
    case DESK_CONTROL_PICKER_FIELD: {
        const struct desk_picker_field *p=c->state;
        switch (p->kind) {
        case DESK_PICKER_ITEM: s.role=DESK_SEM_PICKER; break;
        case DESK_PICKER_DATE: s.role=DESK_SEM_DATE_PICKER; break;
        case DESK_PICKER_TIME: s.role=DESK_SEM_TIME_PICKER; break;
        default: return 0;
        }
        b=&p->button;
        s.text=p->display;
        s.actions=DESK_SEM_ACTIVATE;
        break;
    }
    case DESK_CONTROL_CHECK: {
        const struct desk_check *p=c->state;
        s.role=p->radio?DESK_SEM_RADIO:DESK_SEM_CHECK;
        b=&p->button;
        s.value=!!p->checked;
        s.maximum=1;
        s.actions=DESK_SEM_ACTIVATE;
        break;
    }
    case DESK_CONTROL_SWITCH: {
        const struct desk_check *p=&((const struct desk_switch *)c->state)->check;
        s.role=DESK_SEM_SWITCH;
        b=&p->button;
        s.value=!!p->checked;
        s.maximum=1;
        s.actions=DESK_SEM_ACTIVATE;
        break;
    }
    case DESK_CONTROL_STEPPER: {
        const struct desk_stepper *p=c->state;
        s.role=DESK_SEM_STEPPER;
        s.enabled=p->enabled; s.focused=p->focused;
        s.value=p->value; s.minimum=p->minimum; s.maximum=p->maximum;
        s.actions=DESK_SEM_CHANGE;
        break;
    }
    case DESK_CONTROL_SLIDER: {
        const struct desk_slider *p=c->state;
        s.role=DESK_SEM_SLIDER;
        s.enabled=p->enabled; s.focused=p->focused;
        s.value=p->value; s.minimum=p->minimum; s.maximum=p->maximum;
        s.actions=DESK_SEM_CHANGE;
        break;
    }
    case DESK_CONTROL_EDIT: {
        const struct desk_edit *p=c->state;
        s.role=DESK_SEM_EDIT;
        s.enabled=p->enabled; s.focused=p->focused;
        s.text=p->text?p->text->data:0;
        s.actions=DESK_SEM_CHANGE;
        break;
    }
    case DESK_CONTROL_LIST: {
        const struct desk_list *p=c->state;
        s.role=DESK_SEM_LIST;
        s.enabled=p->enabled; s.focused=p->focused;
        s.value=p->selected; s.minimum=-1; s.maximum=p->count-1;
        if(p->items && p->selected>=0 && p->selected<p->count)
            s.text=p->items[p->selected].label;
        s.actions=DESK_SEM_SELECT;
        break;
    }
    case DESK_CONTROL_CALENDAR: {
        const struct desk_calendar *p=c->state;
        s.role=DESK_SEM_CALENDAR;
        s.enabled=p->enabled; s.focused=p->focused;
        s.date=p->selected;
        s.actions=DESK_SEM_SELECT;
        break;
    }
    default: return 0;
    }
    if(b) { s.enabled=b->enabled; s.focused=b->focused; }
    s.enabled=!!s.enabled;
    s.focused=!!s.focused;
    if(!s.enabled) s.actions=0;
    *out=s;
    return 1;
}
