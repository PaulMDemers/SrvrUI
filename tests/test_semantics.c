#include <srvros/desk_semantics.h>
#include <srvros/desk_content.h>
#include <srvros/desk_picker_field.h>
#include <assert.h>
#include <string.h>
int main(void) {
    struct desk_semantics s, previous;
    struct desk_check check={0};
    struct desk_slider slider={0};
    struct desk_list list={0};
    struct desk_list_item items[1]={{"Choice",0,0,0}};
    struct desk_control c={1,DESK_CONTROL_CHECK,&check,"Mode"};
    check.checked=1; check.radio=1; check.button.enabled=1; check.button.focused=1;
    assert(desk_semantics_query(&c,&s));
    assert(s.role==DESK_SEM_RADIO && s.value==1 && s.focused && s.actions==DESK_SEM_ACTIVATE);
    assert(!strcmp(s.name,"Mode"));
    check.button.enabled=0; assert(desk_semantics_query(&c,&s) && !s.actions);
    slider.enabled=1; slider.minimum=-5; slider.maximum=10; slider.value=3;
    c.kind=DESK_CONTROL_SLIDER; c.state=&slider;
    assert(desk_semantics_query(&c,&s) && s.value==3 && s.minimum==-5 && s.maximum==10);
    list.enabled=1; list.items=items; list.count=1; list.selected=0;
    c.kind=DESK_CONTROL_LIST; c.state=&list;
    assert(desk_semantics_query(&c,&s) && !strcmp(s.text,"Choice"));
    previous=s; c.kind=DESK_CONTROL_TABLE;
    assert(!desk_semantics_query(&c,&s) && !memcmp(&s,&previous,sizeof s));
    assert(desk_semantics_indicator("Loading",&s) && s.role==DESK_SEM_INDICATOR && !s.actions);
    {
        struct desk_button button={0};
        struct desk_image_button image={0};
        struct desk_switch sw={0};
        struct desk_stepper stepper={0};
        struct desk_picker_field picker={0};
        struct desk_calendar calendar={0};
        struct desk_text_buffer text={0};
        struct desk_edit edit={0};
        button.enabled=1; c.kind=DESK_CONTROL_BUTTON; c.state=&button;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_BUTTON && s.actions==DESK_SEM_ACTIVATE);
        image.button.enabled=1; image.button.focused=1;
        c.kind=DESK_CONTROL_IMAGE_BUTTON; c.state=&image;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_BUTTON && s.focused);
        check.radio=0; check.button.enabled=1; c.kind=DESK_CONTROL_CHECK; c.state=&check;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_CHECK);
        sw.check.button.enabled=1; sw.check.checked=1; c.kind=DESK_CONTROL_SWITCH; c.state=&sw;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_SWITCH && s.value==1);
        stepper.enabled=1; stepper.value=4; stepper.minimum=1; stepper.maximum=8;
        c.kind=DESK_CONTROL_STEPPER; c.state=&stepper;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_STEPPER && s.value==4 && s.maximum==8);
        text.data="hello"; edit.text=&text; edit.enabled=1; c.kind=DESK_CONTROL_EDIT; c.state=&edit;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_EDIT && !strcmp(s.text,"hello"));
        picker.button.enabled=1; picker.display="value"; c.kind=DESK_CONTROL_PICKER_FIELD; c.state=&picker;
        picker.kind=DESK_PICKER_ITEM;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_PICKER && !strcmp(s.text,"value"));
        picker.kind=DESK_PICKER_DATE;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_DATE_PICKER);
        picker.kind=DESK_PICKER_TIME;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_TIME_PICKER);
        calendar.enabled=1; calendar.focused=1; calendar.selected.year=2026;
        calendar.selected.month=12; calendar.selected.day=22;
        c.kind=DESK_CONTROL_CALENDAR; c.state=&calendar;
        assert(desk_semantics_query(&c,&s) && s.role==DESK_SEM_CALENDAR && s.focused &&
               s.date.year==2026 && s.date.month==12 && s.date.day==22 && s.actions==DESK_SEM_SELECT);
    }
    return 0;
}
